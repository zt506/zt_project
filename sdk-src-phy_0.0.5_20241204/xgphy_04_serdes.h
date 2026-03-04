#ifndef _XGPHY_04_SERDES_H_
#define _XGPHY_04_SERDES_H_

#include "xgphy_04.h"

#define XGPHY_04_FIELD_DEFINE(reg, hiBit, loBit) { \
        reg, \
        hiBit, \
        loBit, \
        (hiBit-loBit) + 1, \
        (uint32_t) ((((uint64_t) 1 << ((hiBit-loBit) + 1)) - 1) << loBit), \
        (uint32_t) ~((((uint64_t) 1 << ((hiBit-loBit) + 1)) - 1) << loBit)}

#define XGPHY_04_LANE_SEL XGPHY_04_FIELD_DEFINE(0xA314, 31, 29)

#define XGPHY_04_EYE_MAX_VOLT_STEPS 63
#define XGPHY_04_EYE_MAX_PHASE_LEVEL 127

#define XGPHY_04_ESM_PATH_SEL     XGPHY_04_FIELD_DEFINE(0x6058, 16, 16)
#define XGPHY_04_ESM_DFE_SPLR_EN  XGPHY_04_FIELD_DEFINE(0x6058, 13, 10)
#define XGPHY_04_ESM_EN           XGPHY_04_FIELD_DEFINE(0x6058, 18, 18)
#define XGPHY_04_EOM_READY        XGPHY_04_FIELD_DEFINE(0x6038, 3, 3)
#define XGPHY_04_ESM_PHASE        XGPHY_04_FIELD_DEFINE(0x6058, 9, 0)
#define XGPHY_04_ESM_VOLTAGE      XGPHY_04_FIELD_DEFINE(0x6038, 15, 8)
#define XGPHY_04_DFE_CALL         XGPHY_04_FIELD_DEFINE(0x6038, 4, 4)
#define XGPHY_04_EOM_VLD_CNT_P_E  XGPHY_04_FIELD_DEFINE(0x2560, 31, 0)
#define XGPHY_04_EOM_VLD_CNT_P_O  XGPHY_04_FIELD_DEFINE(0x2568, 31, 0)
#define XGPHY_04_EOM_VLD_CNT_N_E  XGPHY_04_FIELD_DEFINE(0x2564, 31, 0)
#define XGPHY_04_EOM_VLD_CNT_N_O  XGPHY_04_FIELD_DEFINE(0x256C, 31, 0)
#define XGPHY_04_EOM_ERR_CNT_P_E  XGPHY_04_FIELD_DEFINE(0x2570, 31, 0)
#define XGPHY_04_EOM_ERR_CNT_P_O  XGPHY_04_FIELD_DEFINE(0x2578, 31, 0)
#define XGPHY_04_EOM_ERR_CNT_N_E  XGPHY_04_FIELD_DEFINE(0x2574, 31, 0)
#define XGPHY_04_EOM_ERR_CNT_N_O  XGPHY_04_FIELD_DEFINE(0x257C, 31, 0)

#define XGPHY_04_COMPHY_ACCESS_CTRL     31, 0xF0AB
#define XGPHY_04_COMPHY_ACCESS_ADDR_REG 31, 0xF0AC
#define XGPHY_04_COMPHY_DATA_MSB        31, 0xF0AD /* Need to write first before LSB */
#define XGPHY_04_COMPHY_DATA_LSB        31, 0xF0AE
    
#define XGPHY_04_COMPHY_READ_CMD  0x0000
#define XGPHY_04_COMPHY_WRITE_CMD 0x0001
    
    /* TX Equalization */
#define XGPHY_04_TX_EM_PO_CTRL   XGPHY_04_FIELD_DEFINE(0x2634, 7, 4)
#define XGPHY_04_TX_EM_PEAK_CTRL XGPHY_04_FIELD_DEFINE(0x2634, 15, 12)
#define XGPHY_04_TX_EM_PRE_CTRL  XGPHY_04_FIELD_DEFINE(0x2634, 11, 8)
#define XGPHY_04_TX_EM_POST_RD   XGPHY_04_FIELD_DEFINE(0x2638, 29, 26)
#define XGPHY_04_TX_EM_PEAK_RD   XGPHY_04_FIELD_DEFINE(0x2638, 25, 22)
#define XGPHY_04_TX_EM_PRE_RD    XGPHY_04_FIELD_DEFINE(0x2638, 21, 18)
    
    /* Miscellaneous */
#define XGPHY_04_TX_MARGIN XGPHY_04_FIELD_DEFINE(0x2010, 31, 29)

#define XGPHY_04_FFE_DATA_RATE    XGPHY_04_FIELD_DEFINE(0x0208, 7, 4)
#define XGPHY_04_RES1_SEL         XGPHY_04_FIELD_DEFINE(0x0200, 7, 4)
#define XGPHY_04_RES2_SEL_E       XGPHY_04_FIELD_DEFINE(0x0000, 7, 4)
#define XGPHY_04_RES2_SEL_O       XGPHY_04_FIELD_DEFINE(0x0204, 7, 4)
#define XGPHY_04_CAP1_SEL         XGPHY_04_FIELD_DEFINE(0x0200, 3, 0)
#define XGPHY_04_CAP2_SEL_E       XGPHY_04_FIELD_DEFINE(0x0000, 3, 0)
#define XGPHY_04_CAP2_SEL_O       XGPHY_04_FIELD_DEFINE(0x0204, 3, 0)

#define XGPHY_04_DFE_F0_D_N_E     XGPHY_04_FIELD_DEFINE(0x2480, 13, 8)
#define XGPHY_04_DFE_F0_D_P_E     XGPHY_04_FIELD_DEFINE(0x2480, 5, 0)
#define XGPHY_04_DFE_F0_D_N_O     XGPHY_04_FIELD_DEFINE(0x24A0, 13, 8)
#define XGPHY_04_DFE_F0_D_P_O     XGPHY_04_FIELD_DEFINE(0x24A0, 5, 0)
#define XGPHY_04_DFE_F1_E         XGPHY_04_FIELD_DEFINE(0x248C, 5, 0)
#define XGPHY_04_DFE_F1_O         XGPHY_04_FIELD_DEFINE(0x24AC, 5, 0)
#define XGPHY_04_DFE_F2_D_N_E     XGPHY_04_FIELD_DEFINE(0x2484, 13, 8)
#define XGPHY_04_DFE_F2_D_P_E     XGPHY_04_FIELD_DEFINE(0x2484, 5, 0)
#define XGPHY_04_DFE_F2_D_N_O     XGPHY_04_FIELD_DEFINE(0x24A4, 13, 8)
#define XGPHY_04_DFE_F2_D_P_O     XGPHY_04_FIELD_DEFINE(0x24A4, 5, 0)
#define XGPHY_04_DFE_F3_D_N_E     XGPHY_04_FIELD_DEFINE(0x2488, 12, 8)
#define XGPHY_04_DFE_F3_D_P_E     XGPHY_04_FIELD_DEFINE(0x2488, 4, 0)
#define XGPHY_04_DFE_F3_D_N_O     XGPHY_04_FIELD_DEFINE(0x24A8, 12, 8)
#define XGPHY_04_DFE_F3_D_P_O     XGPHY_04_FIELD_DEFINE(0x24A8, 4, 0)
#define XGPHY_04_DFE_F4_E         XGPHY_04_FIELD_DEFINE(0x248C, 13, 8)
#define XGPHY_04_DFE_F4_O         XGPHY_04_FIELD_DEFINE(0x24AC, 13, 8)
#define XGPHY_04_DFE_F5_E         XGPHY_04_FIELD_DEFINE(0x248C, 21, 16)
#define XGPHY_04_DFE_F5_O         XGPHY_04_FIELD_DEFINE(0x24AC, 21, 16)
#define XGPHY_04_DFE_F6_E         XGPHY_04_FIELD_DEFINE(0x248C, 29, 24)
#define XGPHY_04_DFE_F6_O         XGPHY_04_FIELD_DEFINE(0x24AC, 29, 24)
#define XGPHY_04_DFE_F7_E         XGPHY_04_FIELD_DEFINE(0x2490, 4, 0)
#define XGPHY_04_DFE_F7_O         XGPHY_04_FIELD_DEFINE(0x24B0, 4, 0)
#define XGPHY_04_DFE_F8_E         XGPHY_04_FIELD_DEFINE(0x2490, 12, 8)
#define XGPHY_04_DFE_F8_O         XGPHY_04_FIELD_DEFINE(0x24B0, 12, 8)
#define XGPHY_04_DFE_F9_E         XGPHY_04_FIELD_DEFINE(0x2490, 20, 16)
#define XGPHY_04_DFE_F9_O         XGPHY_04_FIELD_DEFINE(0x24B0, 20, 16)
#define XGPHY_04_DFE_F10_E        XGPHY_04_FIELD_DEFINE(0x2490, 28, 24)
#define XGPHY_04_DFE_F10_O        XGPHY_04_FIELD_DEFINE(0x24B0, 28, 24)
#define XGPHY_04_DFE_F11_E        XGPHY_04_FIELD_DEFINE(0x2494, 4, 0)
#define XGPHY_04_DFE_F11_O        XGPHY_04_FIELD_DEFINE(0x24B4, 4, 0)
#define XGPHY_04_DFE_F12_E        XGPHY_04_FIELD_DEFINE(0x2494, 12, 8)
#define XGPHY_04_DFE_F12_O        XGPHY_04_FIELD_DEFINE(0x24B4, 12, 8)
#define XGPHY_04_DFE_F13_E        XGPHY_04_FIELD_DEFINE(0x2494, 20, 16)
#define XGPHY_04_DFE_F13_O        XGPHY_04_FIELD_DEFINE(0x24B4, 20, 16)
#define XGPHY_04_DFE_F14_E        XGPHY_04_FIELD_DEFINE(0x2494, 28, 24)
#define XGPHY_04_DFE_F14_O        XGPHY_04_FIELD_DEFINE(0x24B4, 28, 24)
#define XGPHY_04_DFE_F15_E        XGPHY_04_FIELD_DEFINE(0x2498, 4, 0)
#define XGPHY_04_DFE_F15_O        XGPHY_04_FIELD_DEFINE(0x24B8, 4, 0)
#define XGPHY_04_DFE_FF0_E        XGPHY_04_FIELD_DEFINE(0x2498, 13, 8)
#define XGPHY_04_DFE_FF0_O        XGPHY_04_FIELD_DEFINE(0x24B8, 13, 8)
#define XGPHY_04_DFE_FF1_E        XGPHY_04_FIELD_DEFINE(0x2498, 21, 16)
#define XGPHY_04_DFE_FF1_O        XGPHY_04_FIELD_DEFINE(0x24B8, 21, 16)
#define XGPHY_04_DFE_FF2_E        XGPHY_04_FIELD_DEFINE(0x2498, 29, 24)
#define XGPHY_04_DFE_FF2_O        XGPHY_04_FIELD_DEFINE(0x24B8, 29, 24)
#define XGPHY_04_DFE_FF3_E        XGPHY_04_FIELD_DEFINE(0x249C, 5, 0)
#define XGPHY_04_DFE_FF3_O        XGPHY_04_FIELD_DEFINE(0x24BC, 5, 0)
#define XGPHY_04_DFE_FF4_E        XGPHY_04_FIELD_DEFINE(0x249C, 13, 8)
#define XGPHY_04_DFE_FF4_O        XGPHY_04_FIELD_DEFINE(0x24BC, 13, 8)
#define XGPHY_04_DFE_FF5_E        XGPHY_04_FIELD_DEFINE(0x249C, 21, 16)
#define XGPHY_04_DFE_FF5_O        XGPHY_04_FIELD_DEFINE(0x24BC, 21, 16)

#define XGPHY_04_RS_FEC_CONTROL              1,0xA0C8
#define XGPHY_04_RS_FEC_STATUS               1,0xA0C9
#define XGPHY_04_RS_FEC_CTRL_STATUS7         1,0xA10B
#define XGPHY_04_RS_FEC_CORR_CW_LOW          1,0xA0CA
#define XGPHY_04_RS_FEC_CORR_CW_UPPER        1,0xA0CB
#define XGPHY_04_RS_FEC_UNCORR_CW_LOW        1,0xA0CC
#define XGPHY_04_RS_FEC_UNCORR_CW_UPPER      1,0xA0CD
#define XGPHY_04_RS_FEC_SYM_ERR_CTR_LOW      1,0xA0D2
#define XGPHY_04_RS_FEC_SYM_ERR_CTR_UPPER    1,0xA0D3
#define XGPHY_04_RS_FEC_CONTROL1             4,0xF062
#define XGPHY_04_CUNIT_PORT_CTRL2            31,0xF007
#define XGPHY_04_CUNIT_PORT_CTRL             31,0xF001

#define XGPHY_04_PRBS_CONTROL                      0xF030
#define XGPHY_04_PRBS_READ_CLEAR_BIT 13
#define XGPHY_04_PRBS_LOCKED_BIT      8
#define XGPHY_04_PRBS_WAIT_LOCK_BIT   7
#define XGPHY_04_PRBS_CTR_RESET_BIT   6
#define XGPHY_04_PRBS_TX_EN_BIT       5
#define XGPHY_04_PRBS_RX_EN_BIT       4
#define XGPHY_04_PRBS_PATTERN_SEL_BIT 0 /* 4-bit field */

#define XGPHY_04_PRBS_SYM_TXCTR1                   0xF031
#define XGPHY_04_PRBS_SYM_TXCTR2                   0xF032
#define XGPHY_04_PRBS_SYM_TXCTR3                   0xF033
#define XGPHY_04_PRBS_SYM_RXCTR1                   0xF034
#define XGPHY_04_PRBS_SYM_RXCTR2                   0xF035
#define XGPHY_04_PRBS_SYM_RXCTR3                   0xF036
#define XGPHY_04_PRBS_SYM_ERRCTR1                  0xF037
#define XGPHY_04_PRBS_SYM_ERRCTR2                  0xF038
#define XGPHY_04_PRBS_SYM_ERRCTR3                  0xF039

#define XGPHY_04_SERDES_PT_TX_PATT_SEL   XGPHY_04_FIELD_DEFINE(0x2300, 27, 22)
#define XGPHY_04_SERDES_PT_RX_PATT_SEL   XGPHY_04_FIELD_DEFINE(0x2300, 21, 16)
#define XGPHY_04_SERDES_PT_START_RD      XGPHY_04_FIELD_DEFINE(0x2300, 6, 6)
#define XGPHY_04_SERDES_PT_SATA_LONG     XGPHY_04_FIELD_DEFINE(0x2304, 22, 22)
#define XGPHY_04_SERDES_PT_PRBS_ENC      XGPHY_04_FIELD_DEFINE(0x2304, 23, 23)
#define XGPHY_04_SERDES_PT_CNT_47_16     XGPHY_04_FIELD_DEFINE(0x2314, 31, 0)
#define XGPHY_04_SERDES_PT_CNT_15_0      XGPHY_04_FIELD_DEFINE(0x2318, 31, 16)
#define XGPHY_04_SERDES_PT_ERR_CNT       XGPHY_04_FIELD_DEFINE(0x231C, 31, 0)
#define XGPHY_04_SERDES_PT_USER_PAT_7948 XGPHY_04_FIELD_DEFINE(0x2308, 31, 0)
#define XGPHY_04_SERDES_PT_USER_PAT_4716 XGPHY_04_FIELD_DEFINE(0x230C, 31, 0)
#define XGPHY_04_SERDES_PT_USER_PAT_1500 XGPHY_04_FIELD_DEFINE(0x2310, 31, 16)
#define XGPHY_04_SERDES_PT_USER_K_CHAR   XGPHY_04_FIELD_DEFINE(0x2310, 15, 8)
#define XGPHY_04_SERDES_PT_PHYREADYFORCE XGPHY_04_FIELD_DEFINE(0x2300, 28, 28)
#define XGPHY_04_SERDES_PT_EN_MODE       XGPHY_04_FIELD_DEFINE(0x2300, 30, 29)
#define XGPHY_04_SERDES_PT_EN            XGPHY_04_FIELD_DEFINE(0x2300, 31, 31)
#define XGPHY_04_SERDES_PT_RST           XGPHY_04_FIELD_DEFINE(0x2300, 0, 0)
#define XGPHY_04_SERDES_PT_LOCK          XGPHY_04_FIELD_DEFINE(0x2310, 0, 0)
#define XGPHY_04_SERDES_PT_PASS          XGPHY_04_FIELD_DEFINE(0x2310, 1, 1)
#define XGPHY_04_SERDES_PT_CNT_RST       XGPHY_04_FIELD_DEFINE(0x2300, 7, 7)

#define XGPHY_04_SERDES_DIG_RX2TX_LPBKEN XGPHY_04_FIELD_DEFINE(0x2024, 31, 31)
#define XGPHY_04_SERDES_ANA_TX2RX_LPBKEN XGPHY_04_FIELD_DEFINE(0x0244, 6, 6)
#define XGPHY_04_SERDES_DIG_TX2RX_LPBKEN XGPHY_04_FIELD_DEFINE(0x2148, 31, 31)
#define XGPHY_04_SERDES_DTX_FLOOP_EN     XGPHY_04_FIELD_DEFINE(0xA018, 16, 16)
#define XGPHY_04_SERDES_DTX_FLOOP_ENRING XGPHY_04_FIELD_DEFINE(0xA018, 17, 17)
#define XGPHY_04_SERDES_RX_FOFFSET_DIS   XGPHY_04_FIELD_DEFINE(0x2168, 19, 19)
#define XGPHY_04_SERDES_DTX_FOFFSET      XGPHY_04_FIELD_DEFINE(0xA018, 18, 18)
#define XGPHY_04_SERDES_DTX_FOFFSET_RING XGPHY_04_FIELD_DEFINE(0xA018, 19, 19)
#define XGPHY_04_SERDES_PU_LB            XGPHY_04_FIELD_DEFINE(0x0208, 3, 3)
#define XGPHY_04_SERDES_PU_LB_DLY        XGPHY_04_FIELD_DEFINE(0x0208, 2, 2)

#define XGPHY_04_SERDES_TX_SEL_BITS      XGPHY_04_FIELD_DEFINE(0x2034, 31, 31)
#define XGPHY_04_SERDES_RX_SEL_BITS      XGPHY_04_FIELD_DEFINE(0x2104, 31, 31)

#define XGPHY_04_PRBS31    0x0000

#define XGPHY_04_MAKEU32FROMU8(msbH, msbL, lsbH, lsbL) (msbH << 24) | (msbL << 16) | (lsbH << 8) | lsbL
#define XGPHY_04_MAKEU16FROMU8(msb, lsb) (msb << 8) | lsb

typedef enum xgphy_04_pin_cfg_e
{
    XGPHY_04_PIN_RESET = 0,
    XGPHY_04_PIN_ISOLATION_ENB = 1,
    XGPHY_04_PIN_BG_RDY = 2,
    XGPHY_04_PIN_SIF_SEL = 3,
    XGPHY_04_PIN_MCU_CLK = 4,
    XGPHY_04_PIN_DIRECT_ACCESS_EN = 5,
    XGPHY_04_PIN_PHY_MODE = 6,
    XGPHY_04_PIN_REFCLK_SEL = 7,
    XGPHY_04_PIN_REF_FREF_SEL = 8,
    XGPHY_04_PIN_PHY_GEN_TX0 = 9,
    XGPHY_04_PIN_PHY_GEN_TX1 = 10,
    XGPHY_04_PIN_PHY_GEN_RX0 = 11,
    XGPHY_04_PIN_PHY_GEN_RX1 = 12,
    XGPHY_04_PIN_DFE_EN0 = 13,
    XGPHY_04_PIN_DFE_EN1 = 14,
    XGPHY_04_PIN_PU_PLL0 = 15,
    XGPHY_04_PIN_PU_PLL1 = 16,
    XGPHY_04_PIN_PU_RX0 = 17,
    XGPHY_04_PIN_PU_RX1 = 18,
    XGPHY_04_PIN_PU_TX0 = 19,
    XGPHY_04_PIN_PU_TX1 = 20,
    XGPHY_04_PIN_TX_IDLE0 = 21,
    XGPHY_04_PIN_TX_IDLE1 = 22,
    XGPHY_04_PIN_PU_IVREF = 23,
    XGPHY_04_PIN_RX_TRAIN_ENABLE0 = 24,
    XGPHY_04_PIN_RX_TRAIN_ENABLE1 = 25,
    XGPHY_04_PIN_RX_TRAIN_COMPLETE0 = 26,
    XGPHY_04_PIN_RX_TRAIN_COMPLETE1 = 27,
    XGPHY_04_PIN_RX_TRAIN_FAILED0 = 28,
    XGPHY_04_PIN_RX_TRAIN_FAILED1 = 29,
    XGPHY_04_PIN_TX_TRAIN_ENABLE0 = 30,
    XGPHY_04_PIN_TX_TRAIN_ENABLE1 = 31,
    XGPHY_04_PIN_TX_TRAIN_COMPLETE0 = 32,
    XGPHY_04_PIN_TX_TRAIN_COMPLETE1 = 33,
    XGPHY_04_PIN_TX_TRAIN_FAILED0 = 34,
    XGPHY_04_PIN_TX_TRAIN_FAILED1 = 35,
    XGPHY_04_PIN_SQ_DETECTED_LPF0 = 36,
    XGPHY_04_PIN_SQ_DETECTED_LPF1 = 37,
    XGPHY_04_PIN_RX_INIT0 = 38,
    XGPHY_04_PIN_RX_INIT1 = 39,
    XGPHY_04_PIN_RX_INIT_DONE0 = 40,
    XGPHY_04_PIN_RX_INIT_DONE1 = 41
} xgphy_04_pin_cfg_t;

typedef enum xgphy_04_ctle_param_e
{
    XGPHY_04_CTLE_DATA_RATE = 0,
    XGPHY_04_CTLE_RES1_SEL = 1,
    XGPHY_04_CTLE_RES2_SEL = 2,
    XGPHY_04_CTLE_CAP1_SEL = 3,
    XGPHY_04_CTLE_CAP2_SEL = 4
} xgphy_04_ctle_param_t;

typedef enum xgphy_04_dfe_tap_e
{
    XGPHY_04_DFE_F0_N   = 0, /* F0 Negative */
    XGPHY_04_DFE_F0_P   = 1, /* F0 Positive */
    XGPHY_04_DFE_F1     = 2,
    XGPHY_04_DFE_F2_N   = 3, /* F2 Negative */
    XGPHY_04_DFE_F2_P   = 4, /* F2 Positive */
    XGPHY_04_DFE_F3_N   = 5, /* F3 Negative */
    XGPHY_04_DFE_F3_P   = 6, /* F3 Positive */
    XGPHY_04_DFE_F4     = 7,
    XGPHY_04_DFE_F5     = 8,
    XGPHY_04_DFE_F6     = 9,
    XGPHY_04_DFE_F7     = 10,
    XGPHY_04_DFE_F8     = 11,
    XGPHY_04_DFE_F9     = 12,
    XGPHY_04_DFE_F10    = 13,
    XGPHY_04_DFE_F11    = 14,
    XGPHY_04_DFE_F12    = 15,
    XGPHY_04_DFE_F13    = 16,
    XGPHY_04_DFE_F14    = 17,
    XGPHY_04_DFE_F15    = 18,
    XGPHY_04_DFE_FF0    = 19, /* floating tap 0 */
    XGPHY_04_DFE_FF1    = 20, /* floating tap 1 */
    XGPHY_04_DFE_FF2    = 21, /* floating tap 2 */
    XGPHY_04_DFE_FF3    = 22, /* floating tap 3 */
    XGPHY_04_DFE_FF4    = 23, /* floating tap 4 */
    XGPHY_04_DFE_FF5    = 24  /* floating tap 5 */
} xgphy_04_dfe_tap_t;

/* TX Equalization Parameters */
typedef enum {
    XGPHY_04_TXEQ_EM_POST_CTRL = 0,
    XGPHY_04_TXEQ_EM_PEAK_CTRL = 1,
    XGPHY_04_TXEQ_EM_PRE_CTRL = 2,
    XGPHY_04_TXEQ_MARGIN = 3
} XGPHY_04_TXEQ_PARAM;

typedef enum
{
    XGPHY_04_SERDES_ENC_8B10B_DISABLE = 0,
    XGPHY_04_SERDES_ENC_8B10B_ENABLE = 1,
} XGPHY_04_SERDES_ENC_8B10B;

typedef enum
{
    XGPHY_04_PAT_USER               = 0,
    XGPHY_04_PAT_JITTER_K28P5       = 0x8,
    XGPHY_04_PAT_JITTER_1T          = 0x9,
    XGPHY_04_PAT_JITTER_2T          = 0xA,
    XGPHY_04_PAT_JITTER_4T          = 0xB,
    XGPHY_04_PAT_JITTER_5T          = 0xC,
    XGPHY_04_PAT_JITTER_8T          = 0xD,
    XGPHY_04_PAT_JITTER_10T         = 0xE,
    XGPHY_04_PAT_PRBS7              = 0x10,
    XGPHY_04_PAT_PRBS9              = 0x11,
    XGPHY_04_PAT_PRBS11             = 0x12,
    XGPHY_04_PAT_PRBS11_0           = 0x13,
    XGPHY_04_PAT_PRBS11_1           = 0x14,
    XGPHY_04_PAT_PRBS11_2           = 0x15,
    XGPHY_04_PAT_PRBS11_3           = 0x16,
    XGPHY_04_PAT_PRBS15             = 0x17,
    XGPHY_04_PAT_PRBS16             = 0x18,
    XGPHY_04_PAT_PRBS23             = 0x19,
    XGPHY_04_PAT_PRBS31             = 0x1A,
    XGPHY_04_PAT_PRBS32             = 0x1B,
    XGPHY_04_PAT_SATA_LTDP          = 0x20,
    XGPHY_04_PAT_SATA_HTDP          = 0x21,
    XGPHY_04_PAT_SATA_LFSCP         = 0x22,
    XGPHY_04_PAT_SATA_SSOP          = 0x23,
    XGPHY_04_PAT_SATA_LBP           = 0x24,
    XGPHY_04_PAT_SATA_COMP          = 0x25,
    XGPHY_04_PAT_SAS_JTPAT          = 0x28,
    XGPHY_04_PAT_SAS_MJTPAT         = 0x29,
    XGPHY_04_PAT_SAS_CJTPAT         = 0x2A,
    XGPHY_04_PAT_SAS_DFE_TRAIN      = 0x2B,
    XGPHY_04_PAT_SAS_DFE_TRAIN_DONE = 0x2C,
    XGPHY_04_PAT_SAS_58_SCRAMB_IDLE = 0x2D
} XGPHY_04_PATTERN;
    
typedef enum
{
    XGPHY_04_SERDES_PATH_EXTERNAL = 1,
    XGPHY_04_SERDES_PATH_FAR_END_LB = 2,
    XGPHY_04_SERDES_PATH_UNKNOWN = 3
} XGPHY_04_SERDES_DATAPATH;
    
typedef enum
{
    XGPHY_04_SERDES_SATA_SHORT = 0,
    XGPHY_04_SERDES_SATA_LONG = 1,
    XGPHY_04_SERDES_SATA_NOT_USED = 2
} XGPHY_04_SERDES_SATA_LONGSHORT;

typedef enum
{
    XGPHY_04_SERDES_DISPARITY_NEGATIVE = 0,
    XGPHY_04_SERDES_DISPARITY_POSITIVE = 1,
    XGPHY_04_SERDES_DISPARITY_NOT_USED = 2
} XGPHY_04_SERDES_SATA_INITIAL_DISPARITY;

/* Training Type */
typedef enum
{
    XGPHY_04_SERDES_TRAINING_TRX = 0,
    XGPHY_04_SERDES_TRAINING_RX = 1
} XGPHY_04_SERDES_TRAINING;

/* TX and RX Data Bus Width */
typedef enum
{
    XGPHY_04_SERDES_DATABUS_40BIT = 0,
    XGPHY_04_SERDES_DATABUS_32BIT = 1
} XGPHY_04_SERDES_DATABUS_WIDTH;

typedef struct xgphy04_mcesd_field_s {
    uint32_t reg;
    int16_t  hiBit;
    int16_t  loBit;
    int16_t  totalBits;
    uint32_t mask;
    uint32_t retainMask;
} xgphy04_mcesd_field_t;

/* Pattern Context */
typedef struct
{
    XGPHY_04_PATTERN pattern;
    XGPHY_04_SERDES_ENC_8B10B enc8B10B;   /* 8B10B encoding is optional for PRBS and User patterns */
} XGPHY_04_SERDES_PATTERN;

typedef struct
{
    xgphy_04_bool_t lock;
    xgphy_04_bool_t pass;
    uint64_t totalBits;
    uint64_t totalErrorBits;
} XGPHY_04_SERDES_PATTERN_STATISTICS;

typedef struct _XGPHY_04_EYE_RAW
{
    int32_t eyeRawData[(XGPHY_04_EYE_MAX_PHASE_LEVEL * 2) + 1][(XGPHY_04_EYE_MAX_VOLT_STEPS * 2) + 1];
} XGPHY_04_EYE_RAW;

typedef struct
{
    int32_t phase;
    uint8_t voltage;
    uint32_t upperBitCount;
    uint32_t upperBitErrorCount;
    uint32_t lowerBitCount;
    uint32_t lowerBitErrorCount;
} XGPHY_04_EOM_DATA;

int32_t xgphy_04_SetTxEqParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, XGPHY_04_TXEQ_PARAM param, uint32_t paramValue);
int32_t xgphy_04_GetTxEqParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, XGPHY_04_TXEQ_PARAM param, uint32_t *paramValue);

int32_t xgphy_04_RsFECEnable(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t readToClear, uint16_t enable);
int32_t xgphy_04_SetRsFecControl(uint32_t chip_id, xgphy_04_port_t port, uint16_t bypassIndicationEnable, uint16_t bypassCorrectionEnable);
int32_t xgphy_04_GetRsFecControl(uint32_t chip_id, xgphy_04_port_t port, uint16_t *bypassIndicationEnable, uint16_t *bypassCorrectionEnable);
int32_t xgphy_04_GetRsFecStatus(uint32_t chip_id, xgphy_04_port_t port, uint16_t *pcsLaneAlignment, uint16_t *fecLaneAlignment, uint16_t *latchedRsFecHighErr, uint16_t *currRsFecHighErr);
int32_t xgphy_04_RsFECReset(uint32_t chip_id, xgphy_04_port_t port);
int32_t xgphy_04_GetRsFecCorrectedCwCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *codeWordCounter);
int32_t xgphy_04_GetRsFecUnCorrectedCwCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *codeWordCounter);
int32_t xgphy_04_GetRsFecSymbolErrorCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *errorCounter);
int32_t xgphy_04_SetCTLEParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_ctle_param_t param, uint32_t paramValue);
int32_t xgphy_04_GetCTLEParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_ctle_param_t param, uint32_t *paramValue);
int32_t xgphy_04_SetDfeEnable(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_bool_t state);
int32_t xgphy_04_GetDfeEnable(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_bool_t *state);
int32_t xgphy_04_GetDfeTap(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_dfe_tap_t tap, int32_t *tapValue);
int32_t xgphy_04_SetPRBSPattern(uint32_t chip_id, xgphy_04_port_t port, uint16_t pattSel);
int32_t xgphy_04_SetPRBSEnableTxRx(uint32_t chip_id, xgphy_04_port_t port, uint16_t txEnable, uint16_t rxEnable);
int32_t xgphy_04_PRBSCounterReset(uint32_t chip_id, xgphy_04_port_t port);
int32_t xgphy_04_SetPRBSWaitForLock(uint32_t chip_id, xgphy_04_port_t port, uint16_t disableWaitforLock);
int32_t xgphy_04_GetPRBSWaitForLock(uint32_t chip_id, xgphy_04_port_t port, uint16_t *disableWaitforLock);
int32_t xgphy_04_SetPRBSClearOnRead(uint32_t chip_id, xgphy_04_port_t port, uint16_t enableReadClear);
int32_t xgphy_04_GetPRBSClearOnRead(uint32_t chip_id, xgphy_04_port_t port, uint16_t *enableReadClear);
int32_t xgphy_04_GetPRBSLocked(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t *prbsLocked);
int32_t xgphy_04_GetPRBSCounts(uint32_t chip_id, xgphy_04_port_t port,
                               uint64_t *txBitCount, uint64_t *rxBitCount, uint64_t *rxBitErrorCount);
int32_t xgphy_04_PRBSLockedTest_Sample(uint32_t chip_id, xgphy_04_port_t port0, xgphy_04_port_t port1);
int32_t xgphy_04_serdes_SetDataPath(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                    XGPHY_04_SERDES_DATAPATH path);
int32_t xgphy_04_serdes_SetDataBusWidth(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_DATABUS_WIDTH txWidth, XGPHY_04_SERDES_DATABUS_WIDTH rxWidth);
int32_t xgphy_04_serdes_GetDataBusWidth(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_DATABUS_WIDTH *txWidth, XGPHY_04_SERDES_DATABUS_WIDTH *rxWidth);
int32_t xgphy_04_serdes_SetTxRxPattern(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                       XGPHY_04_SERDES_PATTERN *txPattern, XGPHY_04_SERDES_PATTERN *rxPattern,
                                       XGPHY_04_SERDES_SATA_LONGSHORT         sataLongShort,
                                       XGPHY_04_SERDES_SATA_INITIAL_DISPARITY sataInitialDisparity,
                                       const char *userPattern, uint8_t userK);
int32_t xgphy_04_serdes_GetTxRxPattern(
    uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
    XGPHY_04_SERDES_PATTERN                *txPattern,
    XGPHY_04_SERDES_PATTERN                *rxPattern,
    XGPHY_04_SERDES_SATA_LONGSHORT         *sataLongShort,
    XGPHY_04_SERDES_SATA_INITIAL_DISPARITY *sataInitialDisparity,
    char                                   *userPattern,
    uint8_t                                *userK);
int32_t xgphy_04_serdes_StartPhyTest(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane);
int32_t xgphy_04_serdes_StopPhyTest(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane);
int32_t xgphy_04_serdes_ExecuteTraining(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_TRAINING type);
int32_t xgphy_04_serdes_ResetComparatorStats(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane);
int32_t xgphy_04_serdes_GetComparatorStats(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                           XGPHY_04_SERDES_PATTERN_STATISTICS *statistics);
int32_t xgphy_04_serdes_Sample(uint32_t chip_id, xgphy_04_port_t port0, uint8_t lane0,
                               xgphy_04_port_t port1, uint8_t lane1);
int32_t xgphy_04_eye_raw_data(uint32_t chip_id, xgphy_04_port_t port, uint8_t serdesLane, XGPHY_04_EYE_RAW *pEyeRawData);
int32_t xgphy_04_eye_plot_ptats(XGPHY_04_EYE_RAW *pEyeRawData, uint16_t *eyeWidth, uint16_t *eyeHeight, uint16_t *eyeArea);
int32_t xgphy_04_eye_stats_sample(uint32_t chip_id, xgphy_04_port_t port, uint8_t serdesLane);

#endif
