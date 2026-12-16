#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(a))
#define RCC_APB2ENR REG(0x40021018UL)
#define AFIO_MAPR REG(0x40010004UL)
#define GPIOA_CRL REG(0x40010800UL)
#define GPIOA_ODR REG(0x4001080CUL)
#define GPIOA_BSRR REG(0x40010810UL)
#define GPIOB_CRL REG(0x40010C00UL)
#define GPIOB_CRH REG(0x40010C04UL)
#define GPIOB_IDR REG(0x40010C08UL)
#define GPIOB_BSRR REG(0x40010C10UL)
#define SPI1_CR1 REG(0x40013000UL)
#define SPI1_SR REG(0x40013008UL)
#define SPI1_DR REG(0x4001300CUL)
#define SYST_CSR REG(0xE000E010UL)
#define SYST_RVR REG(0xE000E014UL)
#define SYST_CVR REG(0xE000E018UL)
#define D1      0U
#define D5      3U
#define CS      4U
#define INITN   0U
#define DONE    1U
#define D3      4U
#define CLKEN   5U
#define PROGN   6U
#define PG      7U
#define D6      8U
#define D4      10U

#define CMD_WRITE   0x01
#define CMD_START   0x02
#define CMD_STATUS  0x03
#define CMD_SPINS   0x04
#define CMD_ENERGY  0x05

#define N           64
#define H_BASE      4096
#define PIN         100
#define MAX_HIST    32

enum { ST_BOOT = 0, ST_READY, ST_BUSY, ST_ERROR };
enum { FAIL_NONE = 0, FAIL_NO_POWER_GOOD, FAIL_INITN_STUCK, FAIL_CONFIG_ERROR,
       FAIL_DONE_TIMEOUT, FAIL_STATUS_NOT_IDLE, FAIL_ANNEAL_TIMEOUT };

typedef struct {
    uint32_t magic, state, fail_reason, done_seq;
    uint32_t puzzle_lo, puzzle_hi, params, cmd_seq;
    uint32_t attempts, solved, conflicts, total_ms;
    uint32_t anneal_us, load_us;
    int32_t  e_fpga, e_sw;
    uint32_t energy_ok, grid_lo, grid_hi, spins_lo;
    uint32_t spins_hi, boot_done_ms, solves, runs;
    uint32_t scale_used, writes, heartbeat, spare;
    uint32_t hist[MAX_HIST][3];
} sdk_t;

volatile sdk_t sdk;
static volatile uint32_t g_ms;

static int8_t Jt[N][N];
static int8_t Ht[N];
static uint32_t loaded_scale;

static const uint8_t S0[4][4] = { {0, 1, 2, 3}, {2, 3, 0, 1}, {1, 0, 3, 2}, {3, 2, 1, 0} };

void SysTick_Handler(void) { g_ms++; sdk.heartbeat = g_ms; }

static void delay_ms(uint32_t ms) { uint32_t t = g_ms; while (g_ms - t < ms) { } }
static uint32_t now_us(void)
{
    uint32_t m1, v, m2;
    do { m1 = g_ms; v = SYST_CVR; m2 = g_ms; } while (m1 != m2);
    return m1 * 1000U + (7999U - v) / 8U;
}
static int pb(uint32_t p) { return (GPIOB_IDR >> p) & 1U; }

static void put(volatile uint32_t *bsrr, uint32_t pin, uint32_t on)
{
    *bsrr = on ? (1UL << pin) : (1UL << (pin + 16U));
}
static void leds(uint32_t v)
{
    put(&GPIOB_BSRR, D6, (v >> 3) & 1U);
    put(&GPIOB_BSRR, D3, (v >> 2) & 1U);
    put(&GPIOB_BSRR, D4, (v >> 1) & 1U);
    put(&GPIOA_BSRR, D5, v & 1U);
}

static void hw_init(void)
{
    RCC_APB2ENR |= (1UL << 0) | (1UL << 2) | (1UL << 3) | (1UL << 12);
    AFIO_MAPR = (AFIO_MAPR & ~(7UL << 24)) | (2UL << 24);

    GPIOA_BSRR = (1UL << (D1 + 16U)) | (1UL << (D5 + 16U)) | (1UL << CS);
    GPIOA_ODR |= (1UL << 6);
    GPIOA_CRL = (GPIOA_CRL & 0x00000FF0UL) | (0x2UL << 0) | (0x2UL << 12) | (0x2UL << 16) | (0xBUL << 20) | (0x8UL << 24) | (0x4UL << 28);
    GPIOB_BSRR = (1UL << (CLKEN + 16U)) | (1UL << PROGN) | (1UL << (D3 + 16U)) | (1UL << (D6 + 16U)) | (1UL << (D4 + 16U));
    GPIOB_CRL = (GPIOB_CRL & 0x0000FF00UL) | (0x4UL << 0) | (0x4UL << 4) | (0x2UL << 16) | (0x2UL << 20) | (0x6UL << 24) | (0x4UL << 28);
    GPIOB_CRH = (GPIOB_CRH & ~((0xFUL << 0) | (0xFUL << 8))) | (0x2UL << 0) | (0x2UL << 8);

    SPI1_CR1 = (1UL << 9) | (1UL << 8) | (1UL << 2) | (2UL << 3);
    SPI1_CR1 |= (1UL << 6);
}
static void mosi_release(void) { GPIOA_CRL = (GPIOA_CRL & ~(0xFUL << 28)) | (0x4UL << 28); }
static void mosi_take(void)    { GPIOA_CRL = (GPIOA_CRL & ~(0xFUL << 28)) | (0xBUL << 28); }

static uint8_t xfer(uint8_t o)
{
    while (!(SPI1_SR & (1UL << 1))) { }
    SPI1_DR = o;
    while (!(SPI1_SR & (1UL << 0))) { }
    return (uint8_t)SPI1_DR;
}
static void cs_low(void)  { GPIOA_BSRR = 1UL << (CS + 16U); for (volatile int i = 0; i < 4; i++) { } }
static void cs_high(void)
{
    while (SPI1_SR & (1UL << 7)) { }
    GPIOA_BSRR = 1UL << CS;
    for (volatile int i = 0; i < 4; i++) { }
}

static void cm_write(uint32_t addr, int8_t v)
{
    cs_low();
    xfer(CMD_WRITE); xfer((uint8_t)((addr >> 8) & 0x1FU)); xfer((uint8_t)addr); xfer((uint8_t)v);
    cs_high();
    sdk.writes++;
}
static void cmd_start(void) { cs_low(); xfer(CMD_START); cs_high(); }
static uint8_t cmd_status(void) { cs_low(); xfer(CMD_STATUS); uint8_t s = xfer(0); cs_high(); return s; }
static uint64_t cmd_spins(void)
{
    uint64_t s = 0;
    cs_low(); xfer(CMD_SPINS);
    for (int k = 0; k < 8; k++) s |= (uint64_t)xfer(0) << (8 * k);
    cs_high();
    return s;
}
static int32_t cmd_energy(void)
{
    uint32_t e = 0;
    cs_low(); xfer(CMD_ENERGY);
    for (int k = 0; k < 4; k++) e |= (uint32_t)xfer(0) << (8 * k);
    cs_high();
    return (int32_t)e;
}

static int sp_idx(int r, int c, int d) { return (((d - S0[r][c]) & 3) << 4) | (r << 2) | c; }
static void sp_rcd(int i, int *r, int *c, int *d)
{
    *r = (i >> 2) & 3; *c = i & 3; *d = (S0[*r][*c] + (i >> 4)) & 3;
}
static int box(int r, int c) { return ((r >> 1) << 1) | (c >> 1); }

static int shared_groups(int i, int j)
{
    int ri, ci, di, rj, cj, dj;
    sp_rcd(i, &ri, &ci, &di);
    sp_rcd(j, &rj, &cj, &dj);
    if (ri == rj && ci == cj) return 1;
    if (di != dj) return 0;
    return (ri == rj) + (ci == cj) + (box(ri, ci) == box(rj, cj));
}

static uint32_t cell_val(uint64_t puzzle, int r, int c) { return (uint32_t)(puzzle >> (4 * (4 * r + c))) & 0xFU; }

static void build_h(uint64_t puzzle, uint32_t scale)
{
    for (int i = 0; i < N; i++) Ht[i] = (int8_t)(-8 * (int)scale);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        uint32_t v = cell_val(puzzle, r, c);
        if (v < 1 || v > 4) continue;
        int d = (int)v - 1;
        for (int e = 0; e < 4; e++) if (e != d) Ht[sp_idx(r, c, e)] = -PIN;
        for (int r2 = 0; r2 < 4; r2++) for (int c2 = 0; c2 < 4; c2++) {
            if (r2 == r && c2 == c) continue;
            if (r2 == r || c2 == c || box(r2, c2) == box(r, c)) Ht[sp_idx(r2, c2, d)] = -PIN;
        }
    }
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        uint32_t v = cell_val(puzzle, r, c);
        if (v >= 1 && v <= 4) Ht[sp_idx(r, c, (int)v - 1)] = PIN;
    }
}

static void build_j(uint32_t scale)
{
    for (int i = 0; i < N; i++)
        for (int j = 0; j < N; j++)
            Jt[i][j] = (i == j) ? 0 : (int8_t)(-(int)scale * shared_groups(i, j));
}

static int32_t energy_sw(uint64_t s)
{
    int32_t acc = 0;
    for (int i = 0; i < N; i++) {
        int si = (int)((s >> i) & 1U);
        for (int j = 0; j < N; j++) {
            int8_t jij = Jt[i][j];
            if (!jij) continue;
            acc += (si == (int)((s >> j) & 1U)) ? jij : -jij;
        }
        acc += si ? 2 * Ht[i] : -2 * Ht[i];
    }
    return -acc;
}

static int on(uint64_t s, int r, int c, int d) { return (int)((s >> sp_idx(r, c, d)) & 1U); }
static int iabs(int v) { return v < 0 ? -v : v; }

static uint32_t check(uint64_t s, uint64_t puzzle, uint64_t *grid)
{
    uint32_t bad = 0;
    *grid = 0;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
        int n = 0, dig = 0;
        for (int d = 0; d < 4; d++) if (on(s, r, c, d)) { n++; dig = d + 1; }
        uint32_t v = (n == 0) ? 0U : (n == 1) ? (uint32_t)dig : 5U;
        *grid |= (uint64_t)v << (4 * (4 * r + c));
        bad += (uint32_t)iabs(n - 1);
        uint32_t clue = cell_val(puzzle, r, c);
        if (clue >= 1 && clue <= 4 && !on(s, r, c, (int)clue - 1)) bad++;
    }
    for (int d = 0; d < 4; d++)
        for (int k = 0; k < 4; k++) {
            int nr = 0, nc = 0, nb = 0;
            for (int m = 0; m < 4; m++) {
                nr += on(s, k, m, d);
                nc += on(s, m, k, d);
                nb += on(s, ((k >> 1) << 1) + (m >> 1), ((k & 1) << 1) + (m & 1), d);
            }
            bad += (uint32_t)(iabs(nr - 1) + iabs(nc - 1) + iabs(nb - 1));
        }
    return bad;
}

static void error_forever(uint32_t r)
{
    sdk.fail_reason = r;
    sdk.state = ST_ERROR;
    leds(r);
    for (;;) {
        GPIOA_BSRR = 1UL << D1;          delay_ms(125);
        GPIOA_BSRR = 1UL << (D1 + 16U);  delay_ms(125);
    }
}

static void boot_fpga(void)
{
    uint32_t t = g_ms;
    while (!pb(PG)) if (g_ms - t > 100U) error_forever(FAIL_NO_POWER_GOOD);
    GPIOB_BSRR = 1UL << CLKEN;
    delay_ms(10);
    mosi_release();
    GPIOB_BSRR = 1UL << (PROGN + 16U);
    delay_ms(1);
    GPIOB_BSRR = 1UL << PROGN;
    t = g_ms;
    while (!pb(INITN)) if (g_ms - t > 100U) error_forever(FAIL_INITN_STUCK);
    while (!pb(DONE)) {
        if (!pb(INITN)) error_forever(FAIL_CONFIG_ERROR);
        if (g_ms - t > 10000U) error_forever(FAIL_DONE_TIMEOUT);
    }
    sdk.boot_done_ms = g_ms - t;
    mosi_take();
    delay_ms(5);
    if (cmd_status() != 0x00U) error_forever(FAIL_STATUS_NOT_IDLE);
}

static void solve(void)
{
    uint64_t puzzle = ((uint64_t)sdk.puzzle_hi << 32) | sdk.puzzle_lo;
    uint32_t scale = sdk.params & 0xFFU;
    uint32_t maxa = (sdk.params >> 8) & 0xFFU;
    if (scale == 0 || scale > 15) scale = 6;
    if (maxa == 0) maxa = 20;
    if (maxa > MAX_HIST) maxa = MAX_HIST;

    uint32_t t0 = g_ms;
    sdk.attempts = 0; sdk.solved = 0; sdk.conflicts = 0xFFFFFFFFUL;
    sdk.scale_used = scale;

    uint32_t tl = now_us();
    if (loaded_scale != scale) {
        build_j(scale);
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                cm_write((uint32_t)(i * N + j), Jt[i][j]);
        loaded_scale = scale;
    }
    build_h(puzzle, scale);
    for (int i = 0; i < N; i++) cm_write((uint32_t)(H_BASE + i), Ht[i]);
    sdk.load_us = now_us() - tl;

    for (uint32_t a = 0; a < maxa; a++) {
        leds(a + 1U);
        uint32_t ts = now_us();
        cmd_start();
        for (;;) {
            if ((cmd_status() & 0x03U) == 0x03U) break;
            if (now_us() - ts > 2000000U) error_forever(FAIL_ANNEAL_TIMEOUT);
        }
        sdk.anneal_us = now_us() - ts;

        uint64_t s = cmd_spins();
        int32_t ef = cmd_energy();
        int32_t es = energy_sw(s);
        uint64_t grid;
        uint32_t bad = check(s, puzzle, &grid);

        sdk.runs++;
        if (ef == es) sdk.energy_ok++;
        sdk.e_fpga = ef; sdk.e_sw = es;
        sdk.spins_lo = (uint32_t)s; sdk.spins_hi = (uint32_t)(s >> 32);
        sdk.grid_lo = (uint32_t)grid; sdk.grid_hi = (uint32_t)(grid >> 32);
        sdk.conflicts = bad;
        sdk.hist[a][0] = (uint32_t)grid; sdk.hist[a][1] = (uint32_t)(grid >> 32); sdk.hist[a][2] = bad;
        sdk.attempts = a + 1U;
        if (bad == 0) { sdk.solved = 1; break; }
    }
    sdk.total_ms = g_ms - t0;
    sdk.solves++;
}

int main(void)
{
    hw_init();
    SYST_RVR = 8000U - 1U; SYST_CVR = 0; SYST_CSR = 7U;
    sdk.magic = 0x554B4453UL;
    sdk.state = ST_BOOT;
    delay_ms(10);

    boot_fpga();
    sdk.done_seq = sdk.cmd_seq;
    sdk.state = ST_READY;
    leds(0);

    uint32_t blink = g_ms;
    for (;;) {
        if (sdk.cmd_seq != sdk.done_seq) {
            uint32_t seq = sdk.cmd_seq;
            sdk.state = ST_BUSY;
            GPIOA_BSRR = 1UL << D1;
            solve();
            sdk.done_seq = seq;
            sdk.state = ST_READY;
            leds(sdk.solves & 0xFU);
        }
        if (g_ms - blink >= 500U) {
            blink = g_ms;
            GPIOA_BSRR = (GPIOA_ODR & (1UL << D1)) ? (1UL << (D1 + 16U)) : (1UL << D1);
        }
    }
}
