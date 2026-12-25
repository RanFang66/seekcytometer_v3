/*
 * SeekCytometer V3 core-board bring-up test application.
 * Target: XCZU2CG-2SFVC784I core board, standalone on A53 (psu_cortexa53_0).
 *
 * Tests: UART0, SD1 (SD card), GEM3 + KSZ9031 PHY, USB0 + USB3320C ULPI.
 */
#include "xil_printf.h"
#include "board.h"
#include "uart_test.h"
#include "sd_test.h"
#include "eth_test.h"
#include "usb_test.h"
#include "usb3_test.h"
#include "emmc_test.h"

static void print_banner(void)
{
    xil_printf("\r\n==============================================\r\n");
    xil_printf(" SeekCytometer V3 core-board bring-up test\r\n");
    xil_printf(" Board: XCZU2CG-2SFVC784I\r\n");
    xil_printf(" Console: UART0 MIO42/43 115200 8N1\r\n");
    xil_printf("==============================================\r\n");
}

static void print_menu(void)
{
    xil_printf("\r\nSelect test:\r\n");
    xil_printf("  1 : UART0 loopback test (TX-RX jumper)\r\n");
    xil_printf("  2 : UART0 echo test (send 16 bytes from PC)\r\n");
    xil_printf("  3 : SD card test (SD1, 4-bit, FAT32)\r\n");
    xil_printf("  4 : Ethernet PHY ID test (GEM3 + KSZ9031)\r\n");
    xil_printf("  5 : USB2 ULPI PHY test (USB3320C)\r\n");
    xil_printf("  6 : PS_LED blink (MIO40)\r\n");
    xil_printf("  7 : eMMC test read-only (SD0, MIO13..22)\r\n");
    xil_printf("  8 : eMMC raw write/read/restore test (SD0)\r\n");
    xil_printf("  9 : USB3.0 SS link test (GTR Lane0, connect USB3 host)\r\n");
    xil_printf("  a : run all non-interactive tests\r\n");
    xil_printf("  m : show this menu\r\n");
    xil_printf("Choice> ");
}

static void led_blink_test(void)
{
    int i;
    xil_printf("\r\n--- PS_LED blink test (MIO40) ---\r\n");
    for (i = 0; i < 5; i++) {
        board_led_set(1U);
        board_delay_ms(200U);
        board_led_set(0U);
        board_delay_ms(200U);
    }
    xil_printf("[LED] blink done (observe PS_LED toggling)\r\n");
}

static void run_all(void)
{
    int uart_rc, sd_rc, eth_rc, usb_rc, emmc_rc;

    uart_rc = uart_test_loopback();
    sd_rc   = sd_test_run();
    emmc_rc = emmc_test_run(0);
    eth_rc  = eth_test_run();
    usb_rc  = usb_test_run();

    xil_printf("\r\n=============== SUMMARY ===============\r\n");
    xil_printf(" UART loopback : %s\r\n", (uart_rc == 0) ? "PASS" : "FAIL");
    xil_printf(" SD1 card      : %s\r\n", (sd_rc == 0) ? "PASS" : "FAIL");
    xil_printf(" eMMC SD0      : %s\r\n", (emmc_rc == 0) ? "PASS" : "FAIL");
    xil_printf(" Ethernet PHY  : %s\r\n", (eth_rc == 0) ? "PASS" : "FAIL");
    xil_printf(" USB2 ULPI PHY : %s\r\n", (usb_rc == 0) ? "PASS" : "FAIL");
    xil_printf("=======================================\r\n");
}

int main(void)
{
    char key;

    print_banner();

    if (board_init() != 0) {
        xil_printf("[BOARD] GPIO init FAILED\r\n");
        return -1;
    }
    xil_printf("[BOARD] GPIO init OK (MIO39 USB reset, MIO40 LED, MIO41 PHY reset)\r\n");

    print_menu();

    while (1) {
        key = inbyte();
        /* Ignore CR/LF from terminal. */
        if ((key == '\r') || (key == '\n')) {
            continue;
        }
        xil_printf("%c\r\n", key);

        switch (key) {
        case '1':
            (void)uart_test_loopback();
            break;
        case '2':
            (void)uart_test_echo(16U, 10000U);
            break;
        case '3':
            (void)sd_test_run();
            break;
        case '4':
            (void)eth_test_run();
            break;
        case '5':
            (void)usb_test_run();
            break;
        case '6':
            led_blink_test();
            break;
        case '7':
            (void)emmc_test_run(0);
            break;
        case '8':
            (void)emmc_test_run(1);
            break;
        case '9':
            (void)usb3_test_run();
            break;
        case 'a':
            run_all();
            break;
        case 'm':
            break;
        default:
            xil_printf("Unknown choice\r\n");
            break;
        }
        print_menu();
    }

    return 0;
}
