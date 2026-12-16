#include "mram.h"
#include "spi_master.h"

#define BUS SPI_BUS_MRAM

#define OP_WREN  0x06u
#define OP_RDSR  0x05u
#define OP_WRSR  0x01u
#define OP_READ  0x03u
#define OP_WRITE 0x02u

#define SR_PROTECT_BITS 0x8Cu

static void send_addr(uint32_t a)
{
    spi_transfer(BUS, (uint8_t)(a >> 16));
    spi_transfer(BUS, (uint8_t)(a >> 8));
    spi_transfer(BUS, (uint8_t)a);
}

static void write_enable(void)
{
    spi_select(BUS);
    spi_transfer(BUS, OP_WREN);
    spi_deselect(BUS);
}

uint8_t mram_read_status(void)
{
    uint8_t v;
    spi_select(BUS); spi_transfer(BUS, OP_RDSR); (void)spi_transfer(BUS, 0u); spi_deselect(BUS);
    spi_select(BUS); spi_transfer(BUS, OP_RDSR); v = spi_transfer(BUS, 0u);   spi_deselect(BUS);
    return v;
}

void mram_write_status(uint8_t v)
{
    write_enable();
    spi_select(BUS);
    spi_transfer(BUS, OP_WRSR);
    spi_transfer(BUS, v);
    spi_deselect(BUS);
}

void mram_read(uint32_t addr, void *buf, uint32_t len)
{
    uint8_t *p = (uint8_t *)buf;
    spi_select(BUS);
    spi_transfer(BUS, OP_READ);
    send_addr(addr);
    for (uint32_t i = 0u; i < len; i++) p[i] = spi_transfer(BUS, 0u);
    spi_deselect(BUS);
}

void mram_write(uint32_t addr, const void *buf, uint32_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    write_enable();
    spi_select(BUS);
    spi_transfer(BUS, OP_WRITE);
    send_addr(addr);
    for (uint32_t i = 0u; i < len; i++) spi_transfer(BUS, p[i]);
    spi_deselect(BUS);
}

uint32_t crc32_update(uint32_t crc, const uint8_t *p, uint32_t n)
{
    crc = ~crc;
    for (uint32_t i = 0u; i < n; i++) {
        crc ^= p[i];
        for (uint32_t b = 0u; b < 8u; b++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

uint32_t crc32_buf(const void *p, uint32_t n)
{
    return crc32_update(0u, (const uint8_t *)p, n);
}

uint32_t mram_crc32(uint32_t addr, uint32_t len)
{
    uint8_t chunk[64];
    uint32_t crc = 0u;
    while (len) {
        uint32_t n = (len > sizeof chunk) ? (uint32_t)sizeof chunk : len;
        mram_read(addr, chunk, n);
        crc = crc32_update(crc, chunk, n);
        addr += n;
        len  -= n;
    }
    return crc;
}

int mram_init(uint32_t probe_addr)
{
    static const uint8_t pat[2][4] = { { 0x5Au, 0xA5u, 0x00u, 0xFFu },
                                       { 0xA5u, 0x5Au, 0xFFu, 0x00u } };
    uint8_t back[4];

    if (mram_read_status() & SR_PROTECT_BITS) {
        mram_write_status(0u);
    }
    for (uint32_t k = 0u; k < 2u; k++) {
        mram_write(probe_addr, pat[k], 4u);
        mram_read(probe_addr, back, 4u);
        for (uint32_t i = 0u; i < 4u; i++) {
            if (back[i] != pat[k][i]) return 0;
        }
    }
    return 1;
}
