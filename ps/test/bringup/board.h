/*
 * board.h - Common board GPIO / reset helpers for core-board bring-up.
 *
 * Hardware mapping (XCZU2CG-2SFVC784I core board):
 *   MIO39 = USB0 reset (USB3320C RESET, active low)
 *   MIO40 = PS_LED (active high)
 *   MIO41 = Ethernet PHY reset (KSZ9031 RESET_n, active low)
 */
#ifndef BOARD_H
#define BOARD_H

#include "xil_types.h"

#define BOARD_GPIO_DEVICE_ID XPAR_XGPIOPS_0_DEVICE_ID
#define BOARD_MIO_USB_RESET  39U
#define BOARD_MIO_PS_LED     40U
#define BOARD_MIO_PHY_RESET  41U

int  board_init(void);
void board_pin_write(u32 pin, u32 value);
u32  board_pin_read(u32 pin);
void board_reset_pulse(u32 pin, u32 low_ms, u32 settle_ms);
void board_delay_ms(u32 ms);
void board_led_set(u32 on);

#endif /* BOARD_H */
