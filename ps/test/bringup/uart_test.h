#ifndef UART_TEST_H
#define UART_TEST_H

#include "xil_types.h"

/* UART0 on MIO42/43, 115200 8N1.
 * Returns 0 on PASS, non-zero on FAIL.
 */
int uart_test_loopback(void);

/* Interactive echo test: send bytes from PC, board echoes them back.
 * Returns 0 if requested bytes received, non-zero on timeout.
 */
int uart_test_echo(u32 num_bytes, u32 timeout_ms);

#endif /* UART_TEST_H */
