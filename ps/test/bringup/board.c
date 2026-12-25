#include "board.h"
#include "xgpiops.h"
#include "xparameters.h"
#include "sleep.h"

static XGpioPs s_gpio;
static int s_gpio_ready = 0;

int board_init(void)
{
    XGpioPs_Config *cfg;
    s32 status;

    if (s_gpio_ready != 0) {
        return 0;
    }

    cfg = XGpioPs_LookupConfig(BOARD_GPIO_DEVICE_ID);
    if (cfg == NULL) {
        return -1;
    }

    status = XGpioPs_CfgInitialize(&s_gpio, cfg, cfg->BaseAddr);
    if (status != XST_SUCCESS) {
        return -1;
    }

    /* Configure the three control pins as push-pull outputs. */
    XGpioPs_SetDirectionPin(&s_gpio, BOARD_MIO_USB_RESET, 1U);
    XGpioPs_SetOutputEnablePin(&s_gpio, BOARD_MIO_USB_RESET, 1U);
    XGpioPs_SetDirectionPin(&s_gpio, BOARD_MIO_PS_LED, 1U);
    XGpioPs_SetOutputEnablePin(&s_gpio, BOARD_MIO_PS_LED, 1U);
    XGpioPs_SetDirectionPin(&s_gpio, BOARD_MIO_PHY_RESET, 1U);
    XGpioPs_SetOutputEnablePin(&s_gpio, BOARD_MIO_PHY_RESET, 1U);

    /* Default state: resets released, LED off. */
    XGpioPs_WritePin(&s_gpio, BOARD_MIO_USB_RESET, 1U);
    XGpioPs_WritePin(&s_gpio, BOARD_MIO_PHY_RESET, 1U);
    XGpioPs_WritePin(&s_gpio, BOARD_MIO_PS_LED, 0U);

    s_gpio_ready = 1;
    return 0;
}

void board_pin_write(u32 pin, u32 value)
{
    XGpioPs_WritePin(&s_gpio, pin, value);
}

u32 board_pin_read(u32 pin)
{
    return XGpioPs_ReadPin(&s_gpio, pin);
}

void board_delay_ms(u32 ms)
{
    usleep((ULONG)ms * 1000UL);
}

void board_reset_pulse(u32 pin, u32 low_ms, u32 settle_ms)
{
    board_pin_write(pin, 0U);
    board_delay_ms(low_ms);
    board_pin_write(pin, 1U);
    if (settle_ms != 0U) {
        board_delay_ms(settle_ms);
    }
}

void board_led_set(u32 on)
{
    board_pin_write(BOARD_MIO_PS_LED, on ? 1U : 0U);
}
