#include "uart_test.h"
#include "xuartps.h"
#include "xparameters.h"
#include "sleep.h"
#include "xil_printf.h"

#ifndef XPAR_XUARTPS_0_DEVICE_ID
#error "UART0 not found in xparameters.h"
#endif

static int uart_open(XUartPs *uart)
{
    XUartPs_Config *cfg = XUartPs_LookupConfig(XPAR_XUARTPS_0_DEVICE_ID);

    if (cfg == NULL) {
        return -1;
    }
    if (XUartPs_CfgInitialize(uart, cfg, cfg->BaseAddress) != XST_SUCCESS) {
        return -1;
    }
    (void)XUartPs_SetBaudRate(uart, 115200U);
    XUartPs_SetRecvTimeout(uart, 20U);
    return 0;
}

int uart_test_loopback(void)
{
    XUartPs uart;
    u8 tx[32];
    u8 rx[32];
    u32 base;
    u32 i;
    u32 got = 0;
    const u32 byte_timeout_loops = 500U; /* ~500 ms total per byte */

    if (uart_open(&uart) != 0) {
        xil_printf("[UART] driver init FAILED\r\n");
        return -1;
    }

    base = uart.Config.BaseAddress;
    for (i = 0; i < sizeof(tx); i++) {
        tx[i] = (u8)(0xA5U ^ (i * 7U));
        rx[i] = 0U;
    }

    (void)XUartPs_Send(&uart, tx, sizeof(tx));

    for (i = 0; i < sizeof(tx); i++) {
        u32 loops = 0U;
        while (!XUartPs_IsReceiveData(base)) {
            if (++loops > byte_timeout_loops) {
                break;
            }
            usleep(1000U);
        }
        if (!XUartPs_IsReceiveData(base)) {
            break;
        }
        rx[i] = XUartPs_RecvByte(base);
        got++;
    }

    if (got != sizeof(tx)) {
        xil_printf("[UART] loopback received %u/%u bytes (timeout)\r\n",
                   got, (u32)sizeof(tx));
        xil_printf("[UART] hint: short TX-RX on MIO42/MIO43 and retry\r\n");
        return -2;
    }

    for (i = 0; i < sizeof(tx); i++) {
        if (tx[i] != rx[i]) {
            xil_printf("[UART] loopback mismatch at %u: tx=0x%02x rx=0x%02x\r\n",
                       i, tx[i], rx[i]);
            return -3;
        }
    }

    xil_printf("[UART] loopback PASS (%u bytes)\r\n", (u32)sizeof(tx));
    return 0;
}

int uart_test_echo(u32 num_bytes, u32 timeout_ms)
{
    XUartPs uart;
    u32 base;
    u32 received = 0U;
    u32 elapsed = 0U;

    if (uart_open(&uart) != 0) {
        xil_printf("[UART] driver init FAILED\r\n");
        return -1;
    }
    base = uart.Config.BaseAddress;

    xil_printf("[UART] echo test: send %u bytes from PC within %u ms\r\n",
               num_bytes, timeout_ms);
    xil_printf("[UART] data received will be echoed back\r\n");

    while ((received < num_bytes) && (elapsed < timeout_ms)) {
        if (XUartPs_IsReceiveData(base)) {
            u8 c = XUartPs_RecvByte(base);
            (void)XUartPs_Send(&uart, &c, 1U);
            received++;
            elapsed = 0U;
        } else {
            usleep(1000U);
            elapsed++;
        }
    }

    if (received < num_bytes) {
        xil_printf("[UART] echo timeout: got %u/%u bytes\r\n", received, num_bytes);
        return -2;
    }

    xil_printf("\r\n[UART] echo PASS (%u bytes)\r\n", received);
    return 0;
}
