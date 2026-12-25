#ifndef USB3_TEST_H
#define USB3_TEST_H

/* USB3.0 SuperSpeed path test on PS-GTR Quad505 Lane0 (USB0 device mode).
 * Initializes DWC3 with SuperSpeed enabled, starts device mode, and polls
 * DSTS/GDBGLTSSM while the user connects the SS pair to a USB3 host.
 * Returns 0 on PASS (SuperSpeed link U0 detected), non-zero on FAIL.
 */
int usb3_test_run(void);

#endif /* USB3_TEST_H */
