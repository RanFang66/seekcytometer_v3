#ifndef EMMC_TEST_H
#define EMMC_TEST_H

/* On-board eMMC test on SD0 (MIO13..22, 8-bit, MIO23 reset, 1.8V bank).
 * do_write == 0: card init + info + sector 0 read (read-only).
 * do_write == 1: also performs a raw write/read/restore test on a scratch
 *                sector near the end of user data area (original content
 *                is saved and restored).
 * Returns 0 on PASS, non-zero on FAIL.
 */
int emmc_test_run(int do_write);

#endif /* EMMC_TEST_H */
