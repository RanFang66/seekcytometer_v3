#ifndef ETH_TEST_H
#define ETH_TEST_H

/* Ethernet PHY test on GEM3 + KSZ9031RNX.
 * - pulses PHY reset on MIO41
 * - reads PHY ID (address 5 on this board; scans 0..31), expecting 0x0022 / 0x1622
 * - tries GEM3 MDIO first, falls back to GPIO bit-bang MDC/MDIO
 * - reports basic link status (informational; board is tested at 100M)
 * Returns 0 on PASS, non-zero on FAIL.
 */
int eth_test_run(void);

#endif /* ETH_TEST_H */
