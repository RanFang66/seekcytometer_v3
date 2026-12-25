#include "sd_test.h"
#include "xsdps.h"
#include "ff.h"
#include "xparameters.h"
#include "xil_printf.h"
#include "xil_io.h"

#ifndef XPAR_XSDPS_1_DEVICE_ID
#error "SD1 not found in xparameters.h"
#endif

#define SD_TEST_DRIVE      "1:/"
#define SD_TEST_FILE       "1:/BRINGUP.TXT"
#define SD_TEST_TEXT       "SeekCytometer V3 SD1 bring-up test\r\n"

/* Driver-internal helpers used only to report which init stage fails. */
extern s32 XSdPs_IdentifyCard(XSdPs *InstancePtr);
extern s32 XSdPs_CheckCardDetect(XSdPs *InstancePtr);
extern s32 XSdPs_CardReset(XSdPs *InstancePtr);
extern s32 XSdPs_CardIfCond(XSdPs *InstancePtr);
extern s32 XSdPs_CardOpCond(XSdPs *InstancePtr);
extern s32 XSdPs_GetCardId(XSdPs *InstancePtr);
extern s32 XSdPs_GetCsd(XSdPs *InstancePtr);
extern s32 XSdPs_Select_Card(XSdPs *InstancePtr);
extern s32 XSdPs_SdModeInit(XSdPs *InstancePtr);
extern s32 XSdPs_CmdTransfer(XSdPs *InstancePtr, u32 Cmd, u32 Arg, u32 BlkCnt);

static u8 s_sector[512] __attribute__((aligned(64)));
static FATFS s_fs;
static FIL   s_fil;

static void sd_dump_regs(XSdPs *sd, const char *tag)
{
    u32 base = sd->Config.BaseAddress;

    xil_printf("[SD] %s PRES=0x%08x ERR=0x%04x NORM=0x%04x "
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

#define SD_STAGE(label, expr) do {                       \
        s32 _st = (expr);                                \
        xil_printf("[SD] stage %-18s : %s (%d)\r\n",     \
                   (label), (_st == XST_SUCCESS) ? "OK" : "FAIL", (int)_st); \
        if (_st != XST_SUCCESS) {                        \
            sd_dump_regs(&sd, label);                    \
            return -3;                                   \
        }                                                \
    } while (0)

static int sd_raw_and_info_test(void)
{
    XSdPs sd;
    XSdPs_Config *cfg;
    s32 status;
    u8 scr[8] = {0};

    cfg = XSdPs_LookupConfig(XPAR_XSDPS_1_DEVICE_ID);
    if (cfg == NULL) {
        xil_printf("[SD] LookupConfig FAILED\r\n");
        return -1;
    }
    xil_printf("[SD] cfg: dev=%u base=0x%08x clk=%u Hz CD=%u WP=%u "
               "bus=%u slot=%u\r\n",
               (u32)cfg->DeviceId, (u32)cfg->BaseAddress,
               (u32)cfg->InputClockHz, (u32)cfg->CardDetect,
               (u32)cfg->WriteProtect, (u32)cfg->BusWidth, (u32)cfg->SlotType);
    xil_printf("[SD] MIO_PIN_46..51=0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x "
               "MST_TRI1=0x%08x\r\n",
               Xil_In32(0xFF1800B8U), Xil_In32(0xFF1800BCU),
               Xil_In32(0xFF1800C0U), Xil_In32(0xFF1800C4U),
               Xil_In32(0xFF1800C8U), Xil_In32(0xFF1800CCU),
               Xil_In32(0xFF180208U));

    memset(&sd, 0, sizeof(sd));
    status = XSdPs_CfgInitialize(&sd, cfg, cfg->BaseAddress);
    if (status != XST_SUCCESS) {
        xil_printf("[SD] CfgInitialize FAILED (%d)\r\n", (int)status);
        return -2;
    }
    xil_printf("[SD] HC_Version=%u Host_Caps=0x%08x\r\n",
               (u32)sd.HC_Version, sd.Host_Caps);

    /* Follow XSdPs_CardInitialize step by step for diagnostics. */
    sd.CardType = XSDPS_CARD_SD;
    sd.Switch1v8 = 0U;
    sd.BusWidth = XSDPS_1_BIT_WIDTH;
    sd.BusSpeed = XSDPS_CLK_400_KHZ;

    SD_STAGE("clk_400k", XSdPs_Change_ClkFreq(&sd, XSDPS_CLK_400_KHZ));
    SD_STAGE("identify", XSdPs_IdentifyCard(&sd));
    xil_printf("[SD] CardType=%u Card_Version=%u\r\n",
               (u32)sd.CardType, (u32)sd.Card_Version);
    SD_STAGE("check_cd", XSdPs_CheckCardDetect(&sd));
    SD_STAGE("cmd0", XSdPs_CardReset(&sd));
    {
        s32 cmd8_st = XSdPs_CmdTransfer(&sd, CMD8, XSDPS_CMD8_VOL_PATTERN, 0U);
        u32 cmd8_r0 = XSdPs_ReadReg(sd.Config.BaseAddress, XSDPS_RESP0_OFFSET);
        xil_printf("[SD] raw CMD8 st=%d resp0=0x%08x\r\n", (int)cmd8_st, cmd8_r0);
        if (cmd8_st != XST_SUCCESS) {
            xil_printf("[SD] card did not answer CMD8 (timeout/no response)\r\n");
            xil_printf("[SD] check: card slot 3.3V, MIO51/CLK toggling, "
                       "MIO50/CMD high, card inserted\r\n");
            sd_dump_regs(&sd, "cmd8");
            return -3;
        }
    }
    SD_STAGE("cmd8", XSdPs_CardIfCond(&sd));
    xil_printf("[SD] after CMD8 Card_Version=%u (1=SDv1, 2=SDv2)\r\n",
               (u32)sd.Card_Version);
    sd.CardType = XSDPS_CARD_SD;
    SD_STAGE("acmd41", XSdPs_CardOpCond(&sd));
    SD_STAGE("cmd2/3", XSdPs_GetCardId(&sd));
    SD_STAGE("cmd9", XSdPs_GetCsd(&sd));
    SD_STAGE("clk_19m", XSdPs_Change_ClkFreq(&sd, 19000000U));
    SD_STAGE("select", XSdPs_Select_Card(&sd));
    SD_STAGE("get_buswidth", XSdPs_Get_BusWidth(&sd, scr));
    xil_printf("[SD] SCR=%02x %02x %02x %02x\r\n", scr[0], scr[1], scr[2], scr[3]);
    SD_STAGE("sd_mode_init", XSdPs_SdModeInit(&sd));

    xil_printf("[SD] CardType=%u BusWidth=%u BusSpeed=%u\r\n",
               (u32)sd.CardType, (u32)sd.BusWidth, (u32)sd.BusSpeed);
    xil_printf("[SD] SectorCount=%u (%u MiB)\r\n",
               sd.SectorCount, sd.SectorCount / 2048U);
    xil_printf("[SD] CID=%08x %08x %08x %08x\r\n",
               sd.CardID[0], sd.CardID[1], sd.CardID[2], sd.CardID[3]);
    xil_printf("[SD] CSD=%08x %08x %08x %08x\r\n",
               sd.CardSpecData[0], sd.CardSpecData[1],
               sd.CardSpecData[2], sd.CardSpecData[3]);

    status = XSdPs_ReadPolled(&sd, 0U, 1U, s_sector);
    if (status != XST_SUCCESS) {
        xil_printf("[SD] sector 0 read FAILED (%d)\r\n", (int)status);
        return -4;
    }
    xil_printf("[SD] sector0 signature=%02x %02x\r\n",
               s_sector[510], s_sector[511]);
    if (!((s_sector[510] == 0x55U) && (s_sector[511] == 0xAAU))) {
        xil_printf("[SD] note: sector 0 has no 0x55AA signature; "
                   "card may not be MBR/FAT32 formatted\r\n");
    }

    return 0;
}

static int sd_fat_test(void)
{
    FRESULT fr;
    UINT bw = 0U;
    UINT br = 0U;
    char rb[64];
    const UINT len = (UINT)(sizeof(SD_TEST_TEXT) - 1U);
    UINT i;

    fr = f_mount(&s_fs, SD_TEST_DRIVE, 1U);
    if (fr != FR_OK) {
        xil_printf("[SD] f_mount(%s) FAILED, FRESULT=%d\r\n",
                   SD_TEST_DRIVE, (int)fr);
        xil_printf("[SD] format card as FAT32 on PC and retry\r\n");
        return -1;
    }
    xil_printf("[SD] FAT mount OK\r\n");

    fr = f_open(&s_fil, SD_TEST_FILE, FA_CREATE_ALWAYS | FA_WRITE);
    if (fr != FR_OK) {
        xil_printf("[SD] f_open(write) FAILED, FRESULT=%d\r\n", (int)fr);
        (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
        return -2;
    }

    fr = f_write(&s_fil, SD_TEST_TEXT, len, &bw);
    (void)f_close(&s_fil);
    if ((fr != FR_OK) || (bw != len)) {
        xil_printf("[SD] f_write FAILED, FRESULT=%d wrote=%u/%u\r\n",
                   (int)fr, bw, len);
        (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
        return -3;
    }

    fr = f_open(&s_fil, SD_TEST_FILE, FA_READ);
    if (fr != FR_OK) {
        xil_printf("[SD] f_open(read) FAILED, FRESULT=%d\r\n", (int)fr);
        (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
        return -4;
    }

    for (i = 0U; i < sizeof(rb); i++) {
        rb[i] = 0;
    }
    fr = f_read(&s_fil, rb, len, &br);
    (void)f_close(&s_fil);
    if ((fr != FR_OK) || (br != len)) {
        xil_printf("[SD] f_read FAILED, FRESULT=%d read=%u/%u\r\n",
                   (int)fr, br, len);
        (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
        return -5;
    }

    for (i = 0U; i < len; i++) {
        if (rb[i] != SD_TEST_TEXT[i]) {
            xil_printf("[SD] file data mismatch at %u: got 0x%02x exp 0x%02x\r\n",
                       i, (u8)rb[i], (u8)SD_TEST_TEXT[i]);
            (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
            return -6;
        }
    }

    (void)f_mount(NULL, SD_TEST_DRIVE, 0U);
    xil_printf("[SD] FAT file write/read PASS (%u bytes)\r\n", len);
    return 0;
}

int sd_test_run(void)
{
    int rc;

    xil_printf("\r\n--- SD1 test ---\r\n");
    rc = sd_raw_and_info_test();
    if (rc != 0) {
        xil_printf("[SD] RESULT: FAIL (stage %d)\r\n", rc);
        return rc;
    }

    rc = sd_fat_test();
    if (rc != 0) {
        xil_printf("[SD] RESULT: FAIL (fat %d)\r\n", rc);
        return rc;
    }

    xil_printf("[SD] RESULT: PASS\r\n");
    return 0;
}
