#include "eth_test.h"
#include "board.h"
#include "xemacps.h"
#include "xparameters.h"
#include "xil_io.h"
#include "sleep.h"
#include "xil_printf.h"

#ifndef XPAR_XEMACPS_0_DEVICE_ID
#error "GEM3 (XEMACPS 0) not found in xparameters.h"
#endif

#define ETH_PHY_ADDR       5U   /* measured on this board: PHYAD strap = 5 */
#define ETH_PHY_ID1_REG    2U
#define ETH_PHY_ID2_REG    3U
#define ETH_PHY_BMSR_REG   1U
#define ETH_PHY_ID1_EXP    0x0022U
#define ETH_PHY_ID2_EXP    0x1622U
#define ETH_BMSR_LINK_BIT  (1U << 2)

/* GPIO bit-bang fallback registers (verified with the JTAG PHY-ID probe). */
#define IOU_SLCR_MIO_PIN_76  0xFF180130U
#define IOU_SLCR_MIO_PIN_77  0xFF180134U
#define IOU_SLCR_MIO_MST_TRI2 0xFF18020CU
#define GPIO_BASE            0xFF0A0000U
#define GPIO_DATA_2          (GPIO_BASE + 0x0048U)
#define GPIO_DATA_RO_2       (GPIO_BASE + 0x0068U)
#define GPIO_DIRM_2          (GPIO_BASE + 0x0284U)
#define GPIO_OUTEN_2         (GPIO_BASE + 0x0288U)
#define GPIO_BANK2_MDC_BIT   (1U << 24)
#define GPIO_BANK2_MDIO_BIT  (1U << 25)
#define MIO_L3SEL_MASK       0x000000E0U
#define MIO_L3SEL_GPIO       0x00000000U
#define MIO_L3SEL_MDIO3      0x000000C0U
#define MDIO_HALF_PERIOD_US  2U

static void reg_mask_write(u32 addr, u32 mask, u32 value)
{
    u32 v = Xil_In32(addr);
    v = (v & ~mask) | (value & mask);
    Xil_Out32(addr, v);
}

static void bb_enter_gpio_mode(void)
{
    u32 v;

    reg_mask_write(IOU_SLCR_MIO_PIN_76, MIO_L3SEL_MASK, MIO_L3SEL_GPIO);
    reg_mask_write(IOU_SLCR_MIO_PIN_77, MIO_L3SEL_MASK, MIO_L3SEL_GPIO);

    v = Xil_In32(GPIO_DIRM_2);
    Xil_Out32(GPIO_DIRM_2, v | (3U << 24));
    v = Xil_In32(GPIO_OUTEN_2);
    Xil_Out32(GPIO_OUTEN_2, v | (3U << 24));

    Xil_Out32(GPIO_DATA_2, GPIO_BANK2_MDC_BIT | GPIO_BANK2_MDIO_BIT);
    usleep(MDIO_HALF_PERIOD_US);
}

static void bb_exit_mdio_mode(void)
{
    Xil_Out32(GPIO_DATA_2, GPIO_BANK2_MDC_BIT | GPIO_BANK2_MDIO_BIT);
    reg_mask_write(IOU_SLCR_MIO_PIN_76, MIO_L3SEL_MASK, MIO_L3SEL_MDIO3);
    reg_mask_write(IOU_SLCR_MIO_PIN_77, MIO_L3SEL_MASK, MIO_L3SEL_MDIO3);
    usleep(MDIO_HALF_PERIOD_US);
}

static void bb_write_bit(u32 bit)
{
    u32 mdio = (bit & 1U) << 25;
    Xil_Out32(GPIO_DATA_2, mdio);                      /* MDC low */
    usleep(MDIO_HALF_PERIOD_US);
    Xil_Out32(GPIO_DATA_2, mdio | GPIO_BANK2_MDC_BIT); /* MDC high */
    usleep(MDIO_HALF_PERIOD_US);
}

/* Clause 22 read: preamble(32 x 1) | ST=01 | OP=10 | PHYAD | REGAD | TA | DATA16 */
static u16 bb_phy_read(u32 phy_addr, u32 reg_addr)
{
    int i;
    u16 data = 0U;
    u32 v;

    bb_enter_gpio_mode();

    for (i = 0; i < 32; i++) {
        bb_write_bit(1U);
    }
    bb_write_bit(0U); /* ST = 01 */
    bb_write_bit(1U);
    bb_write_bit(1U); /* OP = 10 (read) */
    bb_write_bit(0U);

    for (i = 4; i >= 0; i--) {
        bb_write_bit((phy_addr >> i) & 1U);
    }
    for (i = 4; i >= 0; i--) {
        bb_write_bit((reg_addr >> i) & 1U);
    }

    /* Turn MDIO around: release bus (input) for PHY to drive. */
    v = Xil_In32(GPIO_OUTEN_2);
    Xil_Out32(GPIO_OUTEN_2, v & ~GPIO_BANK2_MDIO_BIT);

    /* Two turnaround clocks with MDIO released. */
    Xil_Out32(GPIO_DATA_2, 0U);
    usleep(MDIO_HALF_PERIOD_US);
    Xil_Out32(GPIO_DATA_2, GPIO_BANK2_MDC_BIT);
    usleep(MDIO_HALF_PERIOD_US);
    Xil_Out32(GPIO_DATA_2, 0U);
    usleep(MDIO_HALF_PERIOD_US);
    Xil_Out32(GPIO_DATA_2, GPIO_BANK2_MDC_BIT);
    usleep(MDIO_HALF_PERIOD_US);

    for (i = 0; i < 16; i++) {
        Xil_Out32(GPIO_DATA_2, 0U); /* MDC low, sample while low */
        usleep(MDIO_HALF_PERIOD_US);
        data = (u16)((data << 1) |
                     ((Xil_In32(GPIO_DATA_RO_2) & GPIO_BANK2_MDIO_BIT) ? 1U : 0U));
        Xil_Out32(GPIO_DATA_2, GPIO_BANK2_MDC_BIT);
        usleep(MDIO_HALF_PERIOD_US);
    }

    /* Restore MDIO output and idle bus. */
    v = Xil_In32(GPIO_OUTEN_2);
    Xil_Out32(GPIO_OUTEN_2, v | GPIO_BANK2_MDIO_BIT);
    bb_write_bit(1U);

    bb_exit_mdio_mode();
    return data;
}

static int emac_phy_read_checked(XEmacPs *emac, u32 phy, u32 reg, u16 *val)
{
    *val = 0xFFFFU;
    if (XEmacPs_PhyRead(emac, phy, reg, val) != XST_SUCCESS) {
        return -1;
    }
    return 0;
}

static void bb_line_check(void)
{
    u32 ro;
    u32 outen;

    bb_enter_gpio_mode();
    ro = Xil_In32(GPIO_DATA_RO_2);
    outen = Xil_In32(GPIO_OUTEN_2);
    xil_printf("[ETH] bb idle: DATA_RO_2=0x%08x OUTEN_2=0x%08x "
               "(MDC=%u MDIO=%u)\r\n",
               ro, outen,
               (ro & GPIO_BANK2_MDC_BIT) ? 1U : 0U,
               (ro & GPIO_BANK2_MDIO_BIT) ? 1U : 0U);
    bb_exit_mdio_mode();
}

int eth_test_run(void)
{
    XEmacPs emac;
    XEmacPs_Config *cfg;
    u16 id1 = 0U, id2 = 0U;
    u16 bmsr = 0U;
    u32 addr;
    u32 found_addr = 0U;
    u16 found_id1 = 0U, found_id2 = 0U;
    int rc;
    u32 p41_low, p41_high;

    xil_printf("\r\n--- Ethernet PHY test (GEM3 + KSZ9031) ---\r\n");

    /* PHY reset pulse on MIO41 (active low); also verify GPIO readback. */
    board_pin_write(BOARD_MIO_PHY_RESET, 0U);
    board_delay_ms(50U);
    p41_low = board_pin_read(BOARD_MIO_PHY_RESET);
    board_pin_write(BOARD_MIO_PHY_RESET, 1U);
    board_delay_ms(500U);
    p41_high = board_pin_read(BOARD_MIO_PHY_RESET);
    xil_printf("[ETH] MIO41 readback: low=%u high=%u\r\n", p41_low, p41_high);

    xil_printf("[ETH] MIO_PIN_76/77=0x%08x/0x%08x MST_TRI2=0x%08x\r\n",
               Xil_In32(IOU_SLCR_MIO_PIN_76),
               Xil_In32(IOU_SLCR_MIO_PIN_77),
               Xil_In32(IOU_SLCR_MIO_MST_TRI2));
    bb_line_check();

    cfg = XEmacPs_LookupConfig(XPAR_XEMACPS_0_DEVICE_ID);
    if (cfg == NULL) {
        xil_printf("[ETH] XEmacPs_LookupConfig FAILED\r\n");
        return -1;
    }
    rc = XEmacPs_CfgInitialize(&emac, cfg, cfg->BaseAddress);
    if (rc != XST_SUCCESS) {
        xil_printf("[ETH] XEmacPs_CfgInitialize FAILED (%d)\r\n", rc);
        return -1;
    }
    XEmacPs_SetMdioDivisor(&emac, MDC_DIV_128);

    /* Try GEM3 hardware MDIO at the expected address, then scan all. */
    for (addr = 0U; addr < 32U; addr++) {
        u32 try_addr = (addr == 0U) ? ETH_PHY_ADDR : (addr - 1U);
        if ((addr > 0U) && (try_addr == ETH_PHY_ADDR)) {
            continue;
        }
        id1 = 0xFFFFU;
        id2 = 0xFFFFU;
        if ((emac_phy_read_checked(&emac, try_addr, ETH_PHY_ID1_REG, &id1) == 0) &&
            (emac_phy_read_checked(&emac, try_addr, ETH_PHY_ID2_REG, &id2) == 0)) {
            if ((addr == 0U) || ((id1 != 0xFFFFU) && (id2 != 0xFFFFU) && (id1 != 0x0000U))) {
                xil_printf("[ETH] GEM3 MDIO addr %u: ID1=0x%04x ID2=0x%04x\r\n",
                           try_addr, id1, id2);
            }
            if ((id1 != 0xFFFFU) && (id2 != 0xFFFFU) && (id1 != 0x0000U)) {
                found_addr = try_addr;
                found_id1 = id1;
                found_id2 = id2;
                break;
            }
        }
    }

    /* If GEM3 MDIO found nothing, scan all addresses via GPIO bit-bang. */
    if (found_addr == 0U) {
        xil_printf("[ETH] GEM3 MDIO found no PHY; scanning 0..31 via GPIO\r\n");
        for (addr = 0U; addr < 32U; addr++) {
            u16 a1 = bb_phy_read(addr, ETH_PHY_ID1_REG);
            u16 a2 = bb_phy_read(addr, ETH_PHY_ID2_REG);
            if ((a1 != 0xFFFFU) && (a2 != 0xFFFFU) && (a1 != 0x0000U)) {
                xil_printf("[ETH] GPIO MDIO hit addr %u: ID1=0x%04x ID2=0x%04x\r\n",
                           addr, a1, a2);
                if (found_addr == 0U) {
                    found_addr = addr;
                    found_id1 = a1;
                    found_id2 = a2;
                }
            }
        }
    }

    if (found_addr == 0U) {
        xil_printf("[ETH] no PHY responded on any MDIO address\r\n");
        xil_printf("[ETH] check: PHY 1.2V/3.3V power, MIO41 high, "
                   "MDIO pull-up, 25MHz crystal\r\n");
        xil_printf("[ETH] RESULT: FAIL\r\n");
        return -2;
    }

    if ((found_id1 != ETH_PHY_ID1_EXP) || (found_id2 != ETH_PHY_ID2_EXP)) {
        xil_printf("[ETH] PHY ID mismatch at addr %u: got 0x%04x/0x%04x "
                   "expect 0x%04x/0x%04x\r\n",
                   found_addr, found_id1, found_id2,
                   ETH_PHY_ID1_EXP, ETH_PHY_ID2_EXP);
        xil_printf("[ETH] RESULT: FAIL\r\n");
        return -3;
    }

    xil_printf("[ETH] PHY ID PASS (KSZ9031 @ addr %u)\r\n", found_addr);

    if (found_addr == ETH_PHY_ADDR) {
        if (emac_phy_read_checked(&emac, found_addr, ETH_PHY_BMSR_REG, &bmsr) != 0) {
            bmsr = bb_phy_read(found_addr, ETH_PHY_BMSR_REG);
        }
    } else {
        bmsr = bb_phy_read(found_addr, ETH_PHY_BMSR_REG);
    }
    xil_printf("[ETH] BMSR=0x%04x link=%s (informational)\r\n",
               bmsr, (bmsr & ETH_BMSR_LINK_BIT) ? "UP" : "DOWN");

    xil_printf("[ETH] RESULT: PASS (PHY/MDIO verified; run lwIP echo app for ping/TCP)\r\n");
    return 0;
}
