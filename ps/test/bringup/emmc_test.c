#include "emmc_test.h"
#include "xsdps.h"
#include "xparameters.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xil_cache.h"
#include <string.h>

#ifndef XPAR_XSDPS_0_DEVICE_ID
#error "SD0 (eMMC) not found in xparameters.h"
#endif

#define EMMC_TEST_SECTOR_FROM_END 0x1000U
#define EMMC_PATTERN_LEN          512U

/* Driver-internal helpers exported by xsdps driver library. */
extern s32 XSdPs_IdentifyCard(XSdPs *InstancePtr);
extern s32 XSdPs_CheckCardDetect(XSdPs *InstancePtr);
extern s32 XSdPs_CardReset(XSdPs *InstancePtr);
extern s32 XSdPs_CardOpCond(XSdPs *InstancePtr);
extern s32 XSdPs_GetCardId(XSdPs *InstancePtr);
extern s32 XSdPs_GetCsd(XSdPs *InstancePtr);
extern s32 XSdPs_Select_Card(XSdPs *InstancePtr);
extern s32 XSdPs_MmcModeInit(XSdPs *InstancePtr);
extern s32 XSdPs_EmmcModeInit(XSdPs *InstancePtr);

static u8 s_orig[512] __attribute__((aligned(64)));
static u8 s_wr[512]   __attribute__((aligned(64)));
static u8 s_rd[512]   __attribute__((aligned(64)));

static void emmc_dump_regs(XSdPs *sd, const char *tag)
{
    u32 base = sd->Config.BaseAddress;

    xil_printf("[EMMC] %s PRES=0x%08x ERR=0x%04x NORM=0x%04x "
               "CLK=0x%04x HC1=0x%02x PWR=0x%02x RESP0=0x%08x\r\n",
               tag,
               XSdPs_ReadReg(base, XSDPS_PRES_STATE_OFFSET),
               XSdPs_ReadReg16(base, XSDPS_ERR_INTR_STS_OFFSET),
               XSdPs_ReadReg16(base, XSDPS_NORM_INTR_STS_OFFSET),
               XSdPs_ReadReg16(base, XSDPS_CLK_CTRL_OFFSET),
               XSdPs_ReadReg8(base, XSDPS_HOST_CTRL1_OFFSET),
               XSdPs_ReadReg8(base, XSDPS_POWER_CTRL_OFFSET),
               XSdPs_ReadReg(base, XSDPS_RESP0_OFFSET));
}

#define EMMC_STAGE(label, expr) do {                     \
        s32 _st = (expr);                                \
        xil_printf("[EMMC] stage %-16s : %s (%d)\r\n",   \
                   (label), (_st == XST_SUCCESS) ? "OK" : "FAIL", (int)_st); \
        if (_st != XST_SUCCESS) {                        \
            emmc_dump_regs(sd, label);                   \
            return -3;                                   \
        }                                                \
    } while (0)

static int emmc_init(XSdPs *sd)
{
    XSdPs_Config *cfg;
    s32 status;

    cfg = XSdPs_LookupConfig(XPAR_XSDPS_0_DEVICE_ID);
    if (cfg == NULL) {
        xil_printf("[EMMC] LookupConfig FAILED\r\n");
        return -1;
    }
    xil_printf("[EMMC] cfg: dev=%u base=0x%08x clk=%u Hz CD=%u WP=%u "
               "bus=%u slot=%u\r\n",
               (u32)cfg->DeviceId, (u32)cfg->BaseAddress,
               (u32)cfg->InputClockHz, (u32)cfg->CardDetect,
               (u32)cfg->WriteProtect, (u32)cfg->BusWidth, (u32)cfg->SlotType);
    xil_printf("[EMMC] MIO13/21/22/23=0x%08x/0x%08x/0x%08x/0x%08x "
               "MST_TRI0=0x%08x\r\n",
               Xil_In32(0xFF180034U), Xil_In32(0xFF180054U),
               Xil_In32(0xFF180058U), Xil_In32(0xFF18005CU),
               Xil_In32(0xFF180204U));

    /* Clear instance: XSdPs_CfgInitialize returns XST_DEVICE_IS_STARTED
     * if a stale IsReady==READY value is left on the stack from a prior run. */
    memset(sd, 0, sizeof(*sd));
    status = XSdPs_CfgInitialize(sd, cfg, cfg->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] CfgInitialize FAILED (%d)\r\n", (int)status);
        return -2;
    }
    xil_printf("[EMMC] HC_Version=%u Host_Caps=0x%08x\r\n",
               (u32)sd->HC_Version, sd->Host_Caps);

    sd->CardType = XSDPS_CARD_MMC;
    sd->Switch1v8 = 0U;
    sd->BusWidth = XSDPS_1_BIT_WIDTH;
    sd->BusSpeed = XSDPS_CLK_400_KHZ;

    EMMC_STAGE("clk_400k", XSdPs_Change_ClkFreq(sd, XSDPS_CLK_400_KHZ));
    EMMC_STAGE("identify", XSdPs_IdentifyCard(sd));
    xil_printf("[EMMC] CardType=%u (2=MMC, 5=eMMC)\r\n", (u32)sd->CardType);
    EMMC_STAGE("check_cd", XSdPs_CheckCardDetect(sd));
    EMMC_STAGE("cmd0", XSdPs_CardReset(sd));
    EMMC_STAGE("cmd1", XSdPs_CardOpCond(sd));
    EMMC_STAGE("cmd2/3", XSdPs_GetCardId(sd));
    EMMC_STAGE("cmd9", XSdPs_GetCsd(sd));
    EMMC_STAGE("clk_26m", XSdPs_Change_ClkFreq(sd, 26000000U));
    EMMC_STAGE("select", XSdPs_Select_Card(sd));
    if (sd->CardType == XSDPS_CHIP_EMMC) {
        EMMC_STAGE("emmc_mode", XSdPs_EmmcModeInit(sd));
    } else {
        EMMC_STAGE("mmc_mode", XSdPs_MmcModeInit(sd));
    }

    /* Mirror XSdPs_MmcCardInitialize: set block size 512 after mode init. */
    if ((sd->Mode != XSDPS_DDR52_MODE) && (sd->Mode != XSDPS_HS400_MODE)) {
        EMMC_STAGE("set_blksize", XSdPs_SetBlkSize(sd, XSDPS_BLK_SIZE_512_MASK));
    } else {
        XSdPs_WriteReg16(sd->Config.BaseAddress, XSDPS_BLK_SIZE_OFFSET,
                         XSDPS_BLK_SIZE_512_MASK);
        sd->BlkSize = XSDPS_BLK_SIZE_512_MASK;
    }

    xil_printf("[EMMC] CardType=%u Card_Version=%u BusWidth=%u BusSpeed=%u Mode=%u BlkSize=%u\r\n",
               (u32)sd->CardType, (u32)sd->Card_Version,
               (u32)sd->BusWidth, (u32)sd->BusSpeed,
               (u32)sd->Mode, (u32)sd->BlkSize);
    xil_printf("[EMMC] SectorCount=%u (%u MiB)\r\n",
               sd->SectorCount, sd->SectorCount / 2048U);
    xil_printf("[EMMC] CID=%08x %08x %08x %08x\r\n",
               sd->CardID[0], sd->CardID[1], sd->CardID[2], sd->CardID[3]);
    xil_printf("[EMMC] CSD=%08x %08x %08x %08x\r\n",
               sd->CardSpecData[0], sd->CardSpecData[1],
               sd->CardSpecData[2], sd->CardSpecData[3]);
    return 0;
}

static int emmc_write_read_restore_test(XSdPs *sd)
{
    u32 lba;
    s32 status;
    u32 i;

    if (sd->SectorCount < 0x2000U) {
        xil_printf("[EMMC] SectorCount too small (%u), skip write test\r\n",
                   sd->SectorCount);
        return -1;
    }
    lba = sd->SectorCount - EMMC_TEST_SECTOR_FROM_END;
    xil_printf("[EMMC] write/read/restore test at LBA %u\r\n", lba);

    /* Save original sector. */
    status = XSdPs_ReadPolled(sd, lba, 1U, s_orig);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] read original FAILED (%d)\r\n", (int)status);
        return -1;
    }

    /* Build test pattern. */
    for (i = 0U; i < EMMC_PATTERN_LEN; i++) {
        s_wr[i] = (u8)((i * 37U) ^ 0xA5U);
        s_rd[i] = 0U;
    }
    s_wr[0] = 'S';
    s_wr[1] = 'C';
    s_wr[2] = 'V';
    s_wr[3] = '3';

    Xil_DCacheFlushRange((INTPTR)s_wr, EMMC_PATTERN_LEN);
    status = XSdPs_WritePolled(sd, lba, 1U, s_wr);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] write FAILED (%d)\r\n", (int)status);
        return -2;
    }

    Xil_DCacheInvalidateRange((INTPTR)s_rd, EMMC_PATTERN_LEN);
    status = XSdPs_ReadPolled(sd, lba, 1U, s_rd);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] read back FAILED (%d)\r\n", (int)status);
        return -3;
    }
    for (i = 0U; i < EMMC_PATTERN_LEN; i++) {
        if (s_rd[i] != s_wr[i]) {
            xil_printf("[EMMC] write/read mismatch at %u: got 0x%02x exp 0x%02x\r\n",
                       i, s_rd[i], s_wr[i]);
            return -4;
        }
    }

    /* Restore original sector. */
    Xil_DCacheFlushRange((INTPTR)s_orig, EMMC_PATTERN_LEN);
    status = XSdPs_WritePolled(sd, lba, 1U, s_orig);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] restore write FAILED (%d)\r\n", (int)status);
        return -5;
    }
    Xil_DCacheInvalidateRange((INTPTR)s_rd, EMMC_PATTERN_LEN);
    status = XSdPs_ReadPolled(sd, lba, 1U, s_rd);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] restore read FAILED (%d)\r\n", (int)status);
        return -6;
    }
    for (i = 0U; i < EMMC_PATTERN_LEN; i++) {
        if (s_rd[i] != s_orig[i]) {
            xil_printf("[EMMC] restore mismatch at %u: got 0x%02x exp 0x%02x\r\n",
                       i, s_rd[i], s_orig[i]);
            return -7;
        }
    }

    xil_printf("[EMMC] raw write/read/restore PASS (512 bytes)\r\n");
    return 0;
}

int emmc_test_run(int do_write)
{
    XSdPs sd;
    s32 status;
    int rc;

    xil_printf("\r\n--- eMMC test (SD0, MIO13..22, 8-bit) ---\r\n");

    rc = emmc_init(&sd);
    if (rc != 0) {
        xil_printf("[EMMC] RESULT: FAIL (init %d)\r\n", rc);
        return rc;
    }

    status = XSdPs_ReadPolled(&sd, 0U, 1U, s_rd);
    if (status != XST_SUCCESS) {
        xil_printf("[EMMC] sector 0 read FAILED (%d)\r\n", (int)status);
        emmc_dump_regs(&sd, "read0");
        xil_printf("[EMMC] RESULT: FAIL\r\n");
        return -4;
    }
    xil_printf("[EMMC] sector0[0..3]=%02x %02x %02x %02x, sig=%02x %02x\r\n",
               s_rd[0], s_rd[1], s_rd[2], s_rd[3], s_rd[510], s_rd[511]);

    if (do_write) {
        rc = emmc_write_read_restore_test(&sd);
        if (rc != 0) {
            xil_printf("[EMMC] RESULT: FAIL (write %d)\r\n", rc);
            return rc;
        }
    }

    xil_printf("[EMMC] RESULT: PASS\r\n");
    return 0;
}
