#include "fat16.h"

#include "lib.h"

#define SEC 512

typedef struct {
    blk_read_fn read;
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t reserved;
    uint8_t fats;
    uint16_t root_entries;
    uint16_t sectors_per_fat;
    uint32_t root_lba;
    uint32_t data_lba;
} fat16_t;

static fat16_t fs;

static int read_sector(uint32_t lba, void *buf)
{
    return fs.read(lba, 1, buf);
}

int fat16_mount(blk_read_fn read)
{
    uint8_t sec[SEC];
    fs.read = read;

    if (read_sector(0, sec))
        return -1;
    if (sec[510] != 0x55 || sec[511] != 0xAA)
        return -1;

    fs.bytes_per_sector = (uint16_t)(sec[11] | (sec[12] << 8));
    fs.sectors_per_cluster = sec[13];
    fs.reserved = (uint16_t)(sec[14] | (sec[15] << 8));
    fs.fats = sec[16];
    fs.root_entries = (uint16_t)(sec[17] | (sec[18] << 8));
    fs.sectors_per_fat = (uint16_t)(sec[22] | (sec[23] << 8));

    if (fs.bytes_per_sector != SEC || fs.sectors_per_cluster == 0 || fs.fats == 0 ||
        fs.sectors_per_fat == 0)
        return -1;

    fs.root_lba = fs.reserved + (uint32_t)fs.fats * fs.sectors_per_fat;
    fs.data_lba = fs.root_lba + fs.root_entries * 32 / SEC;
    return 0;
}

static int name_to_83(const char *in, char *out)
{
    int n = 0;
    for (int i = 0; i < 11; i++)
        out[i] = ' ';
    while (*in && *in != '.') {
        if (n >= 8)
            return -1;
        out[n++] = *in >= 'a' && *in <= 'z' ? (char)(*in - 32) : *in;
        in++;
    }
    if (*in == '.') {
        in++;
        n = 8;
        while (*in) {
            if (n >= 11)
                return -1;
            out[n++] = *in >= 'a' && *in <= 'z' ? (char)(*in - 32) : *in;
            in++;
        }
    }
    return 0;
}

static int fat_entry(uint16_t cluster, uint16_t *value)
{
    uint8_t sec[SEC];
    uint32_t lba = fs.reserved + cluster / (SEC / 2);
    if (read_sector(lba, sec))
        return -1;
    *value = (uint16_t)(sec[(cluster % (SEC / 2)) * 2] |
                        (sec[(cluster % (SEC / 2)) * 2 + 1] << 8));
    return 0;
}

int fat16_list(char names[][13], int max)
{
    uint8_t sec[SEC];
    int count = 0;
    uint16_t entries_left = fs.root_entries;

    for (uint32_t lba = fs.root_lba; entries_left > 0; lba++) {
        if (read_sector(lba, sec))
            return count;
        for (int i = 0; i < SEC / 32 && entries_left > 0; i++, entries_left--) {
            const uint8_t *e = sec + i * 32;
            if (e[0] == 0x00)
                return count;
            if (e[0] == 0xE5 || (e[11] & 0x08) || (e[11] & 0x0F) == 0x0F)
                continue;

            int n = 0;
            for (int j = 0; j < 8 && e[j] != ' '; j++)
                names[count][n++] = (char)e[j];
            if (e[8] != ' ') {
                names[count][n++] = '.';
                for (int j = 8; j < 11 && e[j] != ' '; j++)
                    names[count][n++] = (char)e[j];
            }
            names[count][n] = 0;
            if (++count >= max)
                return count;
        }
    }
    return count;
}

int fat16_read(const char *name83, char *out, size_t max)
{
    char want[11];
    if (name_to_83(name83, want))
        return -1;

    uint8_t sec[SEC];
    uint16_t entries_left = fs.root_entries;

    for (uint32_t lba = fs.root_lba; entries_left > 0; lba++) {
        if (read_sector(lba, sec))
            return -1;
        for (int i = 0; i < SEC / 32 && entries_left > 0; i++, entries_left--) {
            const uint8_t *e = sec + i * 32;
            if (e[0] == 0x00)
                return -1;
            if (memcmp(e, want, 11) != 0)
                continue;

            uint32_t size = (uint32_t)e[28] | ((uint32_t)e[29] << 8) |
                            ((uint32_t)e[30] << 16) | ((uint32_t)e[31] << 24);
            uint16_t cluster = (uint16_t)(e[26] | (e[27] << 8));
            size_t done = 0;
            uint8_t data[SEC];

            while (done < size && cluster >= 2 && cluster < 0xFFF8) {
                uint32_t base = fs.data_lba + (uint32_t)(cluster - 2) * fs.sectors_per_cluster;
                for (uint8_t c = 0; c < fs.sectors_per_cluster && done < size; c++) {
                    if (read_sector(base + c, data))
                        return -1;
                    size_t chunk = size - done < SEC ? size - done : SEC;
                    size_t space = max - done > 0 ? max - done - 1 : 0;
                    if (chunk > space)
                        chunk = space;
                    memcpy(out + done, data, chunk);
                    done += chunk;
                    if (done + 1 >= max)
                        goto finish;
                }
                if (fat_entry(cluster, &cluster))
                    return -1;
            }
        finish:
            out[done] = 0;
            return (int)done;
        }
    }
    return -1;
}
