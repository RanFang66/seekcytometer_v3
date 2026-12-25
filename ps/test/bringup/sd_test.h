#ifndef SD_TEST_H
#define SD_TEST_H

/* SD card test on SD1 (MIO46..51, 4-bit, 3.3V, no CD/WP).
 * Performs driver init, card info dump, sector-0 read, and a FAT
 * file create/write/read-back test at drive 1:/.
 * Returns 0 on PASS, non-zero on FAIL.
 */
int sd_test_run(void);

#endif /* SD_TEST_H */
