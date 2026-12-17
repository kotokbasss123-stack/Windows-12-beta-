#pragma once

#include <stdint.h>

#define ATA_MASTER 0
#define ATA_SLAVE 1

void ata_init(void);
int ata_read_sectors(uint8_t drive, uint32_t lba, uint32_t count, void *buf);
