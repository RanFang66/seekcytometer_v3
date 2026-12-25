#ifndef USB_TEST_H
#define USB_TEST_H

/* USB2.0 ULPI PHY test (USB3320C + PS USB0).
 * - pulses USB0 reset on MIO39
 * - reads ULPI Vendor/Product ID registers through the DWC3 ULPI viewport
 * Returns 0 on PASS, non-zero on FAIL.
 */
int usb_test_run(void);

#endif /* USB_TEST_H */
