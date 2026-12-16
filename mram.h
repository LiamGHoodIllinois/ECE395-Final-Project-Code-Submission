#ifndef MRAM_H
#define MRAM_H

#include <stdint.h>

#define MRAM_SIZE 0x80000u

int mram_init(uint32_t probe_addr);

uint8_t mram_read_status(void);
void mram_write_status(uint8_t v);

void mram_read(uint32_t addr, void *buf, uint32_t len);
void mram_write(uint32_t addr, const void *buf, uint32_t len);

uint32_t crc32_update(uint32_t crc, const uint8_t *p, uint32_t n);
uint32_t crc32_buf(const void *p, uint32_t n);
uint32_t mram_crc32(uint32_t addr, uint32_t len);

#endif
