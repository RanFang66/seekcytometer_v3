#include "usb_test.h"
#include "board.h"
#include "xparameters.h"
#include "xusbpsu.h"
#include "xil_io.h"
#include "sleep.h"
#include "xil_printf.h"

#ifdef XPAR_XUSBPSU_0_DEVICE_ID
#define USB0_DEVICE_ID XPAR_XUSBPSU_0_DEVICE_ID
#else
#define USB0_DEVICE_ID 0U
#endif

/* DWC3 global registers (same offsets as xusbpsu_hw.h). */
#define DWC3_GCTL             0x0000C110U
#define DWC3_GSTS             0x0000C118U
#define DWC3_GUSB2PHYCFG(n)   (0x0000C200U + ((n) * 4U))
#define DWC3_GUSB2PHYACC(n)   (0x0000C280U + ((n) * 4U))

/* GUSB2PHYACC bits used for ULPI register access. */
#define DWC3_GUSB2PHYACC_NEWREGREQ  (1U << 25)
#define DWC3_GUSB2PHYACC_BUSY       (1U << 23)
#define DWC3_GUSB2PHYACC_ADDR_SHIFT 16U
#define DWC3_GUSB2PHYCFG_SUSPHY     (1U << 6)

#define USB3320_ULPI_VENDOR_LSB  0x00U
#define USB3320_ULPI_VENDOR_MSB  0x01U
#define USB3320_ULPI_PRODUCT_LSB 0x02U
#define USB3320_ULPI_PRODUCT_MSB 0x03U
#define USB3320_VENDOR_ID        0x0424U

static struct XUsbPsu s_usb;

static int ulpi_read_reg(u32 base, u8 reg, u8 *value)
{
    u32 val;
    int i;

    val = DWC3_GUSB2PHYACC_NEWREGREQ | ((u32)reg << DWC3_GUSB2PHYACC_ADDR_SHIFT);
    Xil_Out32(base + DWC3_GUSB2PHYACC(0U), val);

    for (i = 0; i < 10000; i++) {
        val = Xil_In32(base + DWC3_GUSB2PHYACC(0U));
        if ((val & DWC3_GUSB2PHYACC_BUSY) == 0U) {
            *value = (u8)(val & 0xFFU);
            return 0;
        }
    }
    return -1;
}

int usb_test_run(void)
{
    XUsbPsu_Config *cfg;
    u32 base;
    s32 status;
    u8 vid_l = 0U, vid_h = 0U, pid_l = 0U, pid_h = 0U;
    u16 vid;
    int rc = 0;

    xil_printf("\r\n--- USB2.0 ULPI PHY test (USB3320C) ---\r\n");

    /* USB3320C reset on MIO39, active low; verify GPIO readback too. */
    board_pin_write(BOARD_MIO_USB_RESET, 0U);
    board_delay_ms(50U);
    status = (s32)board_pin_read(BOARD_MIO_USB_RESET);
    board_pin_write(BOARD_MIO_USB_RESET, 1U);
    board_delay_ms(200U);
    xil_printf("[USB] MIO39 readback: low=%d high=%u\r\n",
               (int)status, board_pin_read(BOARD_MIO_USB_RESET));

    cfg = XUsbPsu_LookupConfig(USB0_DEVICE_ID);
    if (cfg == NULL) {
        xil_printf("[USB] XUsbPsu_LookupConfig FAILED\r\n");
        return -1;
    }
    base = (u32)cfg->BaseAddress;
    xil_printf("[USB] DWC3 base=0x%08x\r\n", base);

    /* Initialize DWC3 core + PHY (CoreInit does soft reset and PHY reset). */
    status = XUsbPsu_CfgInitialize(&s_usb, cfg, base);
    xil_printf("[USB] XUsbPsu_CfgInitialize status=%d\r\n", (int)status);
    if (status != XST_SUCCESS) {
        xil_printf("[USB] GCTL=0x%08x GSTS=0x%08x GUSB2PHYCFG=0x%08x\r\n",
                   Xil_In32(base + DWC3_GCTL),
                   Xil_In32(base + DWC3_GSTS),
                   Xil_In32(base + DWC3_GUSB2PHYCFG(0U)));
        xil_printf("[USB] RESULT: FAIL (controller init)\r\n");
        return -2;
    }

    {
        u32 phycfg = Xil_In32(base + DWC3_GUSB2PHYCFG(0U));
        xil_printf("[USB] GCTL=0x%08x GSTS=0x%08x GUSB2PHYCFG=0x%08x\r\n",
                   Xil_In32(base + DWC3_GCTL),
                   Xil_In32(base + DWC3_GSTS),
                   phycfg);
        /* Wake up PHY if suspend bit is set, otherwise ULPI clock stops. */
        if ((phycfg & DWC3_GUSB2PHYCFG_SUSPHY) != 0U) {
            Xil_Out32(base + DWC3_GUSB2PHYCFG(0U),
                      phycfg & ~DWC3_GUSB2PHYCFG_SUSPHY);
            xil_printf("[USB] cleared SUSPHY: GUSB2PHYCFG=0x%08x\r\n",
                       Xil_In32(base + DWC3_GUSB2PHYCFG(0U)));
            usleep(20000U);
        }
    }

    if ((ulpi_read_reg(base, USB3320_ULPI_VENDOR_LSB, &vid_l) != 0) ||
        (ulpi_read_reg(base, USB3320_ULPI_VENDOR_MSB, &vid_h) != 0) ||
        (ulpi_read_reg(base, USB3320_ULPI_PRODUCT_LSB, &pid_l) != 0) ||
        (ulpi_read_reg(base, USB3320_ULPI_PRODUCT_MSB, &pid_h) != 0)) {
        xil_printf("[USB] ULPI read timeout (BUSY stuck), "
                   "GUSB2PHYACC=0x%08x\r\n",
                   Xil_In32(base + DWC3_GUSB2PHYACC(0U)));
        xil_printf("[USB] check: USB3320C 3.3V/1.2V power, "
                   "ULPI clock on MIO52, MIO39 high\r\n");
        xil_printf("[USB] RESULT: FAIL\r\n");
        return -3;
    }

    vid = (u16)(vid_l | ((u16)vid_h << 8));
    xil_printf("[USB] ULPI VendorID=0x%04x ProductID=0x%04x\r\n",
               vid, (u16)(pid_l | ((u16)pid_h << 8)));

    if (vid != USB3320_VENDOR_ID) {
        xil_printf("[USB] unexpected vendor ID (expect 0x%04x for USB3320)\r\n",
                   USB3320_VENDOR_ID);
        rc = -4;
    }

    if (rc == 0) {
        xil_printf("[USB] ULPI link PASS\r\n");
        xil_printf("[USB] note: USB2 flash-drive host enumeration needs a "
                   "host stack; see README for options\r\n");
        xil_printf("[USB] RESULT: PASS\r\n");
    } else {
        xil_printf("[USB] RESULT: FAIL\r\n");
    }
    return rc;
}
