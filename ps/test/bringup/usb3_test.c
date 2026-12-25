#include "usb3_test.h"
#include "board.h"
#include "xparameters.h"
#include "xusbpsu.h"
#include "xil_io.h"
#include "sleep.h"
#include "xil_printf.h"
#include <string.h>

#ifdef XPAR_XUSBPSU_0_DEVICE_ID
#define USB0_DEVICE_ID XPAR_XUSBPSU_0_DEVICE_ID
#else
#define USB0_DEVICE_ID 0U
#endif

/* DWC3 global / device register offsets. */
#define DWC3_GCTL              0x0000C110U
#define DWC3_GHWPARAMS0        0x0000C140U
#define DWC3_GDBGLTSSM         0x0000C164U
#define DWC3_GUSB3PIPECTL(n)   (0x0000C2C0U + ((n) * 4U))
#define DWC3_GUSB2PHYCFG(n)    (0x0000C200U + ((n) * 4U))
#define DWC3_DCFG              0x0000C700U
#define DWC3_DCTL              0x0000C704U
#define DWC3_DSTS              0x0000C70CU
#define DWC3_OCFG              0x0000CC00U
#define DWC3_OCTL              0x0000CC04U
#define DWC3_OEVT              0x0000CC08U
#define DWC3_OEVTEN            0x0000CC0CU
#define DWC3_OSTS              0x0000CC10U

#define OSTS_VBUSVLD           (1U << 1)
#define OSTS_BSESVLD           (1U << 2)

#define GUSB3PIPECTL_SUSPHY    (1U << 17)
#define GUSB2PHYCFG_SUSPHY     (1U << 6)

/* PS-GTR Lane0 status registers (from psu_init.tcl). */
#define SERDES_L0_PLL_STATUS   0xFD4023E4U
#define SERDES_L0_REF_CLK_SEL  0xFD402860U
#define SERDES_ICM_CFG0        0xFD410010U
#define USB3_0_FPD_PIPE_CLK    0xFF9D007CU
#define USB3_0_FPD_PWR_PRSNT   0xFF9D0080U

#define DSTS_USBLNKST_SHIFT    18U
#define DSTS_USBLNKST_MASK     0x0FU
#define DSTS_CONNECTSPD_MASK   0x07U
#define DSTS_CONNECTSPD_SS     4U

static struct XUsbPsu s_usb3;

extern s32 XUsbPsu_SetLinkState(struct XUsbPsu *InstancePtr,
                                XusbPsuLinkStateChange State);

static const char *link_state_name(u32 st)
{
    switch (st & DSTS_USBLNKST_MASK) {
    case 0x0U: return "U0";
    case 0x1U: return "U1";
    case 0x2U: return "U2";
    case 0x3U: return "U3";
    case 0x4U: return "SS_DIS";
    case 0x5U: return "RX_DET";
    case 0x6U: return "SS_INACT";
    case 0x7U: return "POLL";
    case 0x8U: return "RECOV";
    case 0x9U: return "HRESET";
    case 0xAU: return "CMPLY";
    case 0xBU: return "LPBK";
    case 0xEU: return "RESET";
    case 0xFU: return "RESUME";
    default:   return "?";
    }
}

static void usb3_print_status(u32 base)
{
    u32 dsts = Xil_In32(base + DWC3_DSTS);
    u32 ltssm = Xil_In32(base + DWC3_GDBGLTSSM);
    u32 speed = dsts & DSTS_CONNECTSPD_MASK;
    u32 link = (dsts >> DSTS_USBLNKST_SHIFT) & DSTS_USBLNKST_MASK;

    xil_printf("[USB3] DSTS=0x%08x spd=%u (%s) link=%u (%s) "
               "GDBGLTSSM=0x%08x\r\n",
               dsts, speed,
               (speed == DSTS_CONNECTSPD_SS) ? "SuperSpeed" : "not-SS",
               link, link_state_name(link), ltssm);
}

int usb3_test_run(void)
{
    XUsbPsu_Config *cfg;
    u32 base;
    u32 pipectl;
    s32 status;
    u32 i;
    u32 last_dsts = 0xFFFFFFFFU;
    u32 last_ltssm = 0xFFFFFFFFU;
    int pass = 0;

    xil_printf("\r\n--- USB3.0 SS test (PS-GTR Quad505 Lane0, device mode) ---\r\n");
    xil_printf("[USB3] connect the USB3 SS pair (CN3 26/28/32/34) to a USB3 host\r\n");

    cfg = XUsbPsu_LookupConfig(USB0_DEVICE_ID);
    if (cfg == NULL) {
        xil_printf("[USB3] XUsbPsu_LookupConfig FAILED\r\n");
        return -1;
    }
    base = (u32)cfg->BaseAddress;
    memset(&s_usb3, 0, sizeof(s_usb3));
    xil_printf("[USB3] DWC3 base=0x%08x EnableSuperSpeed=%u\r\n",
               base, (u32)cfg->EnableSuperSpeed);

    status = XUsbPsu_CfgInitialize(&s_usb3, cfg, base);
    xil_printf("[USB3] XUsbPsu_CfgInitialize status=%d\r\n", (int)status);
    if (status != XST_SUCCESS) {
        xil_printf("[USB3] RESULT: FAIL (controller init)\r\n");
        return -2;
    }

    pipectl = Xil_In32(base + DWC3_GUSB3PIPECTL(0U));
    xil_printf("[USB3] GCTL=0x%08x GHWPARAMS0=0x%08x GUSB3PIPECTL=0x%08x\r\n",
               Xil_In32(base + DWC3_GCTL),
               Xil_In32(base + DWC3_GHWPARAMS0), pipectl);
    xil_printf("[USB3] GTR: PLL_STS=0x%08x(lk=%u) ICM_CFG0=0x%08x "
               "REFCLK_SEL=0x%08x fpd_pipe=0x%08x fpd_pwr=0x%08x\r\n",
               Xil_In32(SERDES_L0_PLL_STATUS),
               (Xil_In32(SERDES_L0_PLL_STATUS) >> 4) & 1U,
               Xil_In32(SERDES_ICM_CFG0),
               Xil_In32(SERDES_L0_REF_CLK_SEL),
               Xil_In32(USB3_0_FPD_PIPE_CLK),
               Xil_In32(USB3_0_FPD_PWR_PRSNT));
    if ((pipectl & GUSB3PIPECTL_SUSPHY) != 0U) {
        Xil_Out32(base + DWC3_GUSB3PIPECTL(0U),
                  pipectl & ~GUSB3PIPECTL_SUSPHY);
        xil_printf("[USB3] cleared GUSB3PIPECTL.SUSPHY -> 0x%08x\r\n",
                   Xil_In32(base + DWC3_GUSB3PIPECTL(0U)));
        usleep(20000U);
    }
    {
        u32 phy2 = Xil_In32(base + DWC3_GUSB2PHYCFG(0U));
        if ((phy2 & GUSB2PHYCFG_SUSPHY) != 0U) {
            Xil_Out32(base + DWC3_GUSB2PHYCFG(0U),
                      phy2 & ~GUSB2PHYCFG_SUSPHY);
            phy2 = Xil_In32(base + DWC3_GUSB2PHYCFG(0U));
            xil_printf("[USB3] cleared GUSB2PHYCFG.SUSPHY -> 0x%08x\r\n", phy2);
            usleep(20000U);
        } else {
            xil_printf("[USB3] GUSB2PHYCFG=0x%08x\r\n", phy2);
        }
    }
    xil_printf("[USB3] OTG: OCFG=0x%08x OCTL=0x%08x OEVT=0x%08x "
               "OEVTEN=0x%08x OSTS=0x%08x (vbus=%u bses=%u)\r\n",
               Xil_In32(base + DWC3_OCFG), Xil_In32(base + DWC3_OCTL),
               Xil_In32(base + DWC3_OEVT), Xil_In32(base + DWC3_OEVTEN),
               Xil_In32(base + DWC3_OSTS),
               (Xil_In32(base + DWC3_OSTS) & OSTS_VBUSVLD) ? 1U : 0U,
               (Xil_In32(base + DWC3_OSTS) & OSTS_BSESVLD) ? 1U : 0U);

    status = XUsbPsu_Start(&s_usb3);
    xil_printf("[USB3] XUsbPsu_Start status=%d DCTL=0x%08x DCFG=0x%08x\r\n",
               (int)status,
               Xil_In32(base + DWC3_DCTL),
               Xil_In32(base + DWC3_DCFG));
    if (status != XST_SUCCESS) {
        xil_printf("[USB3] RESULT: FAIL (controller start)\r\n");
        return -3;
    }

    /* Request Rx.Detect to enable SS link training (leave SS.Disabled). */
    status = XUsbPsu_SetLinkState(&s_usb3, XUSBPSU_LINK_STATE_CHANGE_RX_DET);
    xil_printf("[USB3] SetLinkState(RX_DET) status=%d DCTL=0x%08x\r\n",
               (int)status, Xil_In32(base + DWC3_DCTL));
    usleep(20000U);
    xil_printf("[USB3] after 20ms: DCTL=0x%08x DSTS=0x%08x\r\n",
               Xil_In32(base + DWC3_DCTL),
               Xil_In32(base + DWC3_DSTS));

    usb3_print_status(base);

    /* Poll up to 20 s for SuperSpeed link U0. */
    for (i = 0U; i < 200U; i++) {
        u32 dsts = Xil_In32(base + DWC3_DSTS);
        u32 ltssm = Xil_In32(base + DWC3_GDBGLTSSM);
        u32 speed = dsts & DSTS_CONNECTSPD_MASK;
        u32 link = (dsts >> DSTS_USBLNKST_SHIFT) & DSTS_USBLNKST_MASK;

        if ((speed != (last_dsts & DSTS_CONNECTSPD_MASK)) ||
            (link != ((last_dsts >> DSTS_USBLNKST_SHIFT) & DSTS_USBLNKST_MASK)) ||
            (ltssm != last_ltssm)) {
            xil_printf("[USB3] t=%u ms: ", i * 100U);
            usb3_print_status(base);
            last_dsts = dsts;
            last_ltssm = ltssm;
        }
        if ((speed == DSTS_CONNECTSPD_SS) && (link == 0U)) {
            pass = 1;
            break;
        }
        board_delay_ms(100U);
    }

    if (pass) {
        xil_printf("[USB3] SuperSpeed link U0 established\r\n");
        xil_printf("[USB3] RESULT: PASS (GTR Lane0 link training OK)\r\n");
        return 0;
    }

    xil_printf("[USB3] no SuperSpeed U0 detected within timeout\r\n");
    xil_printf("[USB3] check: 100MHz refclk X2, CN3 26/28(TX)/32/34(RX) wiring, "
               "TX 100nF AC coupling on carrier, USB3 host/cable\r\n");
    xil_printf("[USB3] RESULT: FAIL\r\n");
    return -4;
}
