#ifndef _XGPHY_04_H_
#define _XGPHY_04_H_

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*
 * 平台适配宏：
 * - XGPHY_04_PRINT   : 打印接口，默认使用 printf
 * - XGPHY_04_DELAY_MS: 毫秒级延时，默认空实现，Linux 用户态可用 usleep
 *
 * 如需在特定平台（如内核、RTOS）使用，请在编译选项或包含本头文件前自行定义这两个宏。
 */
#ifndef XGPHY_04_PRINT
#define XGPHY_04_PRINT(fmt, ...)  printf(fmt, ##__VA_ARGS__)
#endif

#ifndef XGPHY_04_DELAY_MS
#include <unistd.h>
#define XGPHY_04_DELAY_MS(ms)     usleep((ms) * 1000)
#endif

#define XGPHY_04_E_IF_ERROR_RETURN(op) do {       \
    int32_t __rv__;                         \
    if ((__rv__ = (op)) != 0) {             \
        XGPHY_04_PRINT("\nERROR: %d", __rv__);\
        return(__rv__);                     \
    } } while (0)

#define XGPHY_04_CALC_MASK(fieldOffset,fieldLen,mask)        \
    if((fieldLen + fieldOffset) >= 16)      \
        mask = (0 - (1 << fieldOffset));    \
    else                                    \
        mask = (((1 << (fieldLen + fieldOffset))) - (1 << fieldOffset))

#define XGPHY_04_USE_CLAUSE_45
//#define XGPHY_04_USE_CLAUSE_22

#define XGPHY_04_PHY_ID 1

#define XGPHY_04_PORT_START     0
#define XGPHY_04_PORT_END       3
#define XGPHY_04_MAX_PORT       4

#define XGPHY_04_MAX_PHY_ID 31

#define XGPHY_04_PAGE0_REG13  13
#define XGPHY_04_PAGE0_REG14  14

#define XGPHY_04_HEADER_SIZE 32
#define XGPHY_04_CKSUM_OFFSET 16

#define XGPHY_04_MAX_PORTS_TO_DOWNLOAD 32

#define XGPHY_04_HEADER_SIZE 32
#define XGPHY_04_CKSUM_OFFSET 16

#define XGPHY_04_FIRMWARE_SIZE 280000

#define XGPHY_04_MAX_MAC_SPEED_10G                      (0x0)
#define XGPHY_04_MAX_MAC_SPEED_5G                       (0x2)
#define XGPHY_04_MAX_MAC_SPEED_20G                      (0x2)
#define XGPHY_04_MAX_MAC_SPEED_2P5G                     (0x3)

typedef int32_t xgphy_04_port_t;

typedef enum xgphy_04_error_code_e
{
    XGPHY_04_ERR_FAILED = -1,                                   /* General Error */

    XGPHY_04_ERR_OK = 0,
    XGPHY_04_ERR_INPUT,                                         /* 0x00000001, invalid input parameter */
    XGPHY_04_ERR_UNIT_ID,                                       /* */
    XGPHY_04_ERR_REGISTER_ACCESS,                               /* */
    XGPHY_04_ERR_FIRMWARE_LOAD,
    XGPHY_04_ERR_WRONG_RESULT,
    XGPHY_04_ERR_TIMEOUT
}xgphy_04_error_code_t;

typedef enum xgphy_04_enable_s
{
    XGPHY_04_ENABLE_DISABLED = 0,
    XGPHY_04_ENABLE_ENABLED
}xgphy_04_enable_t;

typedef enum xgphy_04_port_macmode_e
{
    XGPHY_04_PORT_MACMODE_SXGMII = 0,           /* 4 serdes 10G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_DXGMII,               /* 2 serdes 10G for 4 ports of 5G */
    XGPHY_04_PORT_MACMODE_QXGMII,               /* 1 serdes 10G for 4 ports of 2.5G */
    XGPHY_04_PORT_MACMODE_OXGMII,               /* 1 serdes 20G for 4 ports of 2.5G and serdes2 10G for another XGPHY chip */
    XGPHY_04_PORT_MACMODE_XFI,                  /* 4 serdes 10G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_10GKR,                /* 4 serdes 10G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_10GR,                 /* 4 serdes 10G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_20G_DXGMII = 0x9,     /* 2 serdes 20G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_20G_QXGMII = 0xa,     /* 1 serdes 20G for 4 ports of 5G */
    XGPHY_04_PORT_MACMODE_OXGMII_PARTNER = 0xb, /* 1 serdes 10G for 4 ports of 2.5G, QSXGMII mode in nature */
    XGPHY_04_PORT_MACMODE_10GR_RM_AMD_ON = 0xe, /* 4 serdes 10G for 4 ports of 10G */
    XGPHY_04_PORT_MACMODE_INVALID,
}xgphy_04_port_macmode_t;

typedef enum xgphy_04_bool_s
{
    XGPHY_04_FALSE = 0,
    XGPHY_04_TRUE,
}xgphy_04_bool_t;

typedef enum xgphy_04_mdio_clause22_mmd_function_s
{
    XGPHY_04_FUN_ADDR = 0,
    XGPHY_04_FUN_DATA,
    XGPHY_04_FUN_DATA_RW_INCREMENT,
    XGPHY_04_FUN_DATA_W_INCREMENT
}xgphy_04_mdio_clause22_mmd_function_t;

typedef struct xgphy_04_port_phy_ability_s
{
    xgphy_04_bool_t AutoNegotiation;
    xgphy_04_bool_t Half_10M;
    xgphy_04_bool_t Full_10M;
    xgphy_04_bool_t Half_100M;
    xgphy_04_bool_t Full_100M;
    xgphy_04_bool_t Half_1G;
    xgphy_04_bool_t Full_1G;
    xgphy_04_bool_t Full_2P5G;
    xgphy_04_bool_t Full_5G;
    xgphy_04_bool_t Full_10G;
    xgphy_04_bool_t Extended_next_page;
    xgphy_04_bool_t FC;
    xgphy_04_bool_t AsyFC;
}xgphy_04_port_phy_ability_t;

typedef enum xgphy_04_port_speed_s
{
    XGPHY_04_PORT_SPEED_10M = 0,
    XGPHY_04_PORT_SPEED_100M,
    XGPHY_04_PORT_SPEED_1G,
    XGPHY_04_PORT_SPEED_2P5G,
    XGPHY_04_PORT_SPEED_5G,
    XGPHY_04_PORT_SPEED_10G,
}xgphy_04_port_speed_t;

typedef enum xgphy_04_port_duplex_s
{
    XGPHY_04_PORT_DUPLEX_HALF = 0,
    XGPHY_04_PORT_DUPLEX_FULL,
}xgphy_04_port_duplex_t;

typedef enum xgphy_04_port_link_s
{
    XGPHY_04_PORT_LINKDOWN = 0,
    XGPHY_04_PORT_LINKUP,
}xgphy_04_port_link_t;

typedef enum xgphy_04_port_an_s
{
    XGPHY_04_PORT_AN_DISABLE = 0,
    XGPHY_04_PORT_AN_ENABLE,
}xgphy_04_port_an_t;

typedef enum xgphy_04_port_master_mode_s
{
    XGPHY_04_PORT_SLAVE_MODE = 0,
    XGPHY_04_PORT_MASTER_MODE,
    XGPHY_04_PORT_MS_AUTO_MODE,
}xgphy_04_port_master_mode_t;

typedef enum xgphy_04_port_mdix_s
{
    XGPHY_04_PORT_MDI_MODE = 0,
    XGPHY_04_PORT_MDIX_MODE,
    XGPHY_04_PORT_MDIX_AUTO_MODE = 3,
}xgphy_04_port_mdix_mode_t;

typedef struct xgphy_04_port_status_s
{
    xgphy_04_port_link_t link;
    xgphy_04_port_duplex_t duplex;
    xgphy_04_port_speed_t speed;
    xgphy_04_port_an_t an;
}xgphy_04_port_status_t;

typedef struct xgphy_04_port_loopback_s
{
    xgphy_04_enable_t mac_shallow;
    xgphy_04_enable_t line_shallow;
    xgphy_04_enable_t mac_deep;
    xgphy_04_enable_t line_deep;
}xgphy_04_port_loopback_t;

typedef enum xgphy_04_port_counter_s
{
    XGPHY_04_PORT_COUNTER_TX_PACKET = 0,
    XGPHY_04_PORT_COUNTER_TX_BYTE,
    XGPHY_04_PORT_COUNTER_RX_PACKET,
    XGPHY_04_PORT_COUNTER_RX_BYTE,
    XGPHY_04_PORT_COUNTER_RX_ERROR_PACKET
}xgphy_04_port_counter_t;

typedef enum xgphy_04_led_s
{
    XGPHY_04_LED_0 = 0,
    XGPHY_04_LED_1,
    XGPHY_04_LED_2,
    XGPHY_04_LED_3,
}xgphy_04_led_t;

typedef enum xgphy_04_led_blink_mode_s
{
    XGPHY_04_LED_BLINK_SOLID_OFF = 0,
    XGPHY_04_LED_BLINK_RTX,
    XGPHY_04_LED_BLINK_TX,
    XGPHY_04_LED_BLINK_RX,
    XGPHY_04_LED_BLINK_COLLISION,
    XGPHY_04_LED_BLINK_COPPER_LINK,
    XGPHY_04_LED_BLINK_RESERVED,
    
    XGPHY_04_LED_BLINK_10M_LINK = 8,
    XGPHY_04_LED_BLINK_100M_LINK,
    XGPHY_04_LED_BLINK_1G_LINK,
    XGPHY_04_LED_BLINK_10G_LINK,
    XGPHY_04_LED_BLINK_10M_100M_LINK,
    XGPHY_04_LED_BLINK_10M_100M_1G_LINK,
    XGPHY_04_LED_BLINK_100M_10G_LINK,
    XGPHY_04_LED_BLINK_1G_10G_LINK,
    XGPHY_04_LED_BLINK_1G_10G_SLAVE,
    XGPHY_04_LED_BLINK_1G_10G_MASTER,
    XGPHY_04_LED_BLINK_HALF_DUPLEX,
    XGPHY_04_LED_BLINK_FULL_DUPLEX,
    XGPHY_04_LED_BLINK_EEE_MODE,
    XGPHY_04_LED_BLINK_2P5G_LINK,
    XGPHY_04_LED_BLINK_5G_LINK,
    XGPHY_04_LED_BLINK_SOLID_ON,
    XGPHY_04_LED_BLINK_2P5G_5G_SLAVE,
    XGPHY_04_LED_BLINK_2P5G_5G_MASTER,
    
    XGPHY_04_LED_BLINK_BLINK_MIX,
    XGPHY_04_LED_BLINK_SOLID_MIX,
    XGPHY_04_LED_BLINK_SPEED_EEE1,
    XGPHY_04_LED_BLINK_SPEED1,
    XGPHY_04_LED_BLINK_SPEED_EEE2,
    XGPHY_04_LED_BLINK_SPEED2
}xgphy_04_led_blink_mode_t;

typedef enum xgphy_04_led_solid_mode_s
{
    XGPHY_04_LED_SOLID_SOLID_OFF = 0,
    XGPHY_04_LED_SOLID_RTX,
    XGPHY_04_LED_SOLID_TX,
    XGPHY_04_LED_SOLID_RX,
    XGPHY_04_LED_SOLID_COLLISION,
    XGPHY_04_LED_SOLID_COPPER_LINK,
    XGPHY_04_LED_SOLID_RESERVED,
    
    XGPHY_04_LED_SOLID_10M_LINK = 8,
    XGPHY_04_LED_SOLID_100M_LINK,
    XGPHY_04_LED_SOLID_1G_LINK,
    XGPHY_04_LED_SOLID_10G_LINK,
    XGPHY_04_LED_SOLID_10M_100M_LINK,
    XGPHY_04_LED_SOLID_10M_100M_1G_LINK,
    XGPHY_04_LED_SOLID_100M_10G_LINK,
    XGPHY_04_LED_SOLID_1G_10G_LINK,
    XGPHY_04_LED_SOLID_1G_10G_SLAVE,
    XGPHY_04_LED_SOLID_1G_10G_MASTER,
    XGPHY_04_LED_SOLID_HALF_DUPLEX,
    XGPHY_04_LED_SOLID_FULL_DUPLEX,
    XGPHY_04_LED_SOLID_EEE_MODE,
    XGPHY_04_LED_SOLID_2P5G_LINK,
    XGPHY_04_LED_SOLID_5G_LINK,
    XGPHY_04_LED_SOLID_SOLID_ON,
    XGPHY_04_LED_SOLID_2P5G_5G_SLAVE,
    XGPHY_04_LED_SOLID_2P5G_5G_MASTER,
    
    XGPHY_04_LED_SOLID_SPEED_BLINK = 0x1f
}xgphy_04_led_solid_mode_t;

typedef enum xgphy_04_gpio_mode_s
{
    XGPHY_04_GPIO_INPUT = 0,
    XGPHY_04_GPIO_OUTPUT,
}xgphy_04_gpio_mode_t;

typedef enum xgphy_04_mux_mode_s
{
    XGPHY_04_LED_MODE = 0,
    XGPHY_04_GPIO_MODE
}xgphy_04_mux_mode_t;

typedef struct xgphy_04_led_gpio_mode_s
{
    xgphy_04_mux_mode_t led_gpio_mode;
    
    //led 0-2 has gpio0 only
    xgphy_04_gpio_mode_t gpio0_mode;
    
    //led 3 has gpio0 and gpio1
    xgphy_04_gpio_mode_t gpio1_mode;
}xgphy_04_led_gpio_mode_t;

typedef enum xgphy_04_test_mode_s
{
    XGPHY_04_TESTMODE_OFF = 0,
    XGPHY_04_TESTMODE_1,
    XGPHY_04_TESTMODE_2,
    XGPHY_04_TESTMODE_3,
    XGPHY_04_TESTMODE_4,
    XGPHY_04_TESTMODE_5,
    XGPHY_04_TESTMODE_6,
    XGPHY_04_TESTMODE_7
}xgphy_04_test_mode_t;

typedef enum xgphy_04_test_mode_fre_s
{
    XGPHY_04_DUAL_TONE_1 = 1,
    XGPHY_04_DUAL_TONE_2,
    XGPHY_04_DUAL_TONE_3 = 4,
    XGPHY_04_DUAL_TONE_4,
    XGPHY_04_DUAL_TONE_5
}xgphy_04_test_mode_fre_t;

typedef enum xgphy_04_signal_type_s
{
    XGPHY_04_SIGNAL_TYPE_IDLE = 0,
    XGPHY_04_SIGNAL_TYPE_LOCAL_FAULT,
    XGPHY_04_SIGNAL_TYPE_INTERRUPTION
}xgphy_04_signal_type_t;

typedef enum xgphy_04_fast_retrain_mode_s
{
    XGPHY_04_FAST_RETRAIN_MODE_DISABLE = 0,
    XGPHY_04_FAST_RETRAIN_MODE_10GBASE_T,
    XGPHY_04_FAST_RETRAIN_MODE_NFR,
    XGPHY_04_FAST_RETRAIN_MODE_2P5GBASE_T,
    XGPHY_04_FAST_RETRAIN_MODE_5GBASE_T,
    XGPHY_04_FAST_RETRAIN_MODE_BOTH
}xgphy_04_fast_retrain_mode_t;

typedef enum xgphy_04_eee_mode_s
{
    XGPHY_04_EEE_MODE_DISABLE = 0,
    XGPHY_04_EEE_MODE_ENABLE_NO_LEGACY,
    XGPHY_04_EEE_MODE_ENABLE_WITH_LEGACY,
}xgphy_04_eee_mode_t;

typedef enum xgphy_04_rtx_s
{
    XGPHY_04_RX = 0,
    XGPHY_04_TX
}xgphy_04_rtx_t;

typedef struct xgphy_04_file_header_type_s
{
    uint32_t dataLength;                 
    uint32_t dataDestination;       
    uint16_t secChecksum;         
    uint16_t data_only; 
    uint16_t port_skip;
    uint32_t nextHeaderOffset;       
}xgphy_04_file_header_type_t;

#define XGPHY_04_TUNIT_PMA_PMD_CONTROL        1, 0x0000
#define XGPHY_04_TUNIT_10G_PKTGEN_TXP         1, 0xDC97
    
#define XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR1   3, 0xDC97
#define XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR2   3, 0xDC98
#define XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR3   3, 0xDC99
    
#define XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR1   3, 0xDC9A
#define XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR2   3, 0xDC9B
#define XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR3   3, 0xDC9C
    
#define XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR1   3, 0xDCA1
#define XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR2   3, 0xDCA2
#define XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR3   3, 0xDCA3
    
#define XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR1   3, 0xDCA4
#define XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR2   3, 0xDCA5
#define XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR3   3, 0xDCA6
    
#define XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR1     3, 0xDCA7
#define XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR2     3, 0xDCA8
#define XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR3     3, 0xDCA9 
    
#define XGPHY_04_TUNIT_PKTGEN_TXPKTCTR1       3, 0x8036
#define XGPHY_04_TUNIT_PKTGEN_TXPKTCTR2       3, 0x8037
    
#define XGPHY_04_TUNIT_PKTGEN_TXBYTCTR1       3, 0x8038
#define XGPHY_04_TUNIT_PKTGEN_TXBYTCTR2       3, 0x8039
    
#define XGPHY_04_TUNIT_PKTGEN_RXPKTCTR1       3, 0x803A
#define XGPHY_04_TUNIT_PKTGEN_RXPKTCTR2       3, 0x803B
    
#define XGPHY_04_TUNIT_PKTGEN_RXBYTCTR1       3, 0x803C
#define XGPHY_04_TUNIT_PKTGEN_RXBYTCTR2       3, 0x803D
    
#define XGPHY_04_TUNIT_PKTGEN_ERRCTR1         3, 0x803E
#define XGPHY_04_TUNIT_PKTGEN_ERRCTR2         3, 0x803F

#define XGPHY_04_ENABLE 1
#define XGPHY_04_DISABLE 0

#define XGPHY_04_GET_BIT_AS_BOOL(uintVar) ((uintVar) ? XGPHY_04_TRUE : XGPHY_04_FALSE)

typedef struct xgphy_04_mdio_s
{
    int32_t (*mdio_read_c45)(uint32_t chip_id, uint8_t phy, uint8_t dev, uint16_t *val);
    int32_t (*mdio_write_c45)(uint32_t chip_id, uint8_t phy, uint8_t dev, uint16_t val);
    int32_t (*mdio_read_c22)(uint32_t chip_id, uint8_t phy, uint8_t reg, uint16_t *val);
    int32_t (*mdio_write_c22)(uint32_t chip_id, uint8_t phy, uint8_t reg, uint16_t val);
}xgphy_04_mdio_t;

int32_t xgphy_04_ParallelUpdateRamImage(uint32_t chip_id, xgphy_04_port_t port[], uint8_t appData[], uint32_t appSize, uint16_t numPorts, uint16_t erroredPorts[], uint16_t *errCode);

int32_t xgphy_04_port_register_read(uint32_t chip_id, xgphy_04_port_t port, uint8_t device, uint16_t reg, uint16_t *val);
int32_t xgphy_04_port_register_write(uint32_t chip_id, xgphy_04_port_t port, uint8_t device, uint16_t reg, uint16_t val);

int32_t xgphy_04_GetTemp(uint32_t chip_id, xgphy_04_port_t port, int16_t *temp);
int32_t xgphy_04_MdioTest(uint32_t chip_id, xgphy_04_port_t port, uint16_t *val1, uint16_t *val2);

int32_t xgphy_04_SetAutoNegoAbility(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t ability);
int32_t xgphy_04_GetAutoNegoAbility(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t *ability);
int32_t xgphy_04_SetForceSpeed(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_port_duplex_t duplex);
int32_t xgphy_04_GetForceSpeed(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t *speed, xgphy_04_port_duplex_t *duplex);
int32_t xgphy_04_GetPortStatus(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_status_t *status);

int32_t xgphy_04_SetPreferenceMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t m_s);
int32_t xgphy_04_SetMasterSlaveMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t m_s);
int32_t xgphy_04_GetMasterSlaveMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t *force, xgphy_04_port_master_mode_t *pre);
int32_t xgphy_04_GetResolutionMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t *mode);

int32_t xgphy_04_SetMdix(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_mdix_mode_t mdix);
int32_t xgphy_04_GetMdix(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_mdix_mode_t *set, xgphy_04_port_mdix_mode_t *res);

int32_t xgphy_04_SetMacMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_macmode_t mode);
int32_t xgphy_04_GetMacMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_macmode_t *mode, 
    xgphy_04_bool_t *macIfPowerDown, uint16_t *macLinkDownSpeed, uint16_t *macMaxIfSpeed);

int32_t xgphy_04_SetLoopBack(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_port_loopback_t mode);
int32_t xgphy_04_GetLoopBack(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_loopback_t *mode);

int32_t xgphy_04_GetCounter(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_port_counter_t whichCounter, uint64_t *Count);
int32_t xgphy_04_ClearCounter(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed);

int32_t xgphy_04_LedGpioSet(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, xgphy_04_led_gpio_mode_t mode);
int32_t xgphy_04_LedGpioGet(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, xgphy_04_led_gpio_mode_t *mode);
int32_t xgphy_04_Gpio_Set_Get(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, uint8_t gpio, xgphy_04_gpio_mode_t mode, uint16_t *data);

int32_t xgphy_04_GetDownshift(uint32_t chip_id, xgphy_04_port_t port, uint16_t *downshiftThreshold, xgphy_04_bool_t *noEnergyReset, xgphy_04_bool_t *downshiftEnable);
int32_t xgphy_04_SetDownshift(uint32_t chip_id, xgphy_04_port_t port, uint16_t downshiftThreshold, xgphy_04_bool_t noEnergyReset, xgphy_04_bool_t downshiftEnable);

int32_t xgphy_04_GetCable(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t break_link, uint8_t terminationCode[], uint8_t length[]);

int32_t xgphy_04_Packet_Generate(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, uint16_t pkt_len, uint32_t payload, uint16_t num, xgphy_04_bool_t enableGenerator, xgphy_04_bool_t enableChecker);

int32_t xgphy_04_GetEye(uint32_t chip_id, xgphy_04_port_t port, uint16_t lane);
int32_t xgphy_04_GetSnr(uint32_t chip_id, xgphy_04_port_t port, float operating[], float minimum[]);

int32_t xgphy_04_GetPMATestModes(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t *speed, xgphy_04_test_mode_t *testMode, xgphy_04_test_mode_fre_t *testFrequency);
int32_t xgphy_04_SetPMATestModes(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_test_mode_t testMode, xgphy_04_test_mode_fre_t testFrequency);

int32_t xgphy_04_GetFastRetrainResolution(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_fast_retrain_mode_t *mode, xgphy_04_signal_type_t *type, uint16_t *ld_thp_enable, uint16_t *lp_thp_enable);
int32_t xgphy_04_SetFastRetrain(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_fast_retrain_mode_t mode, xgphy_04_signal_type_t type, uint16_t thp_enable);

int32_t xgphy_04_Set_EEE(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t speed);
int32_t xgphy_04_Get_EEE(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t *speed, xgphy_04_port_phy_ability_t *lp_speed, xgphy_04_enable_t *enable, xgphy_04_eee_mode_t *mode);
int32_t xgphy_04_EEEBufferCfg(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_eee_mode_t EEE_Mode_Control, uint8_t XGMII_Enter_Timeout, uint8_t GMII_Enter_Timeout, uint8_t MII_Enter_Timeout, uint8_t XGMII_Exit_Timeout, uint8_t GMII_Exit_Timeout, uint8_t MII_Exit_Timeout, uint8_t IPG_Length, xgphy_04_bool_t Use0p5usecResolution);

void xgphy_04_SetRegFieldToWord(uint16_t regData, uint16_t bitFieldData, uint8_t fieldOffset, uint8_t fieldLength,
                                        uint16_t *data);
void xgphy_04_GetRegFieldFromWord(uint16_t regData, uint8_t fieldOffset, uint8_t fieldLength, uint16_t *data);
int32_t xgphy_04_GetPhyRegField(uint32_t chip_id, xgphy_04_port_t port, uint8_t dev, uint16_t regAddr,
                                uint8_t fieldOffset, uint8_t fieldLength, uint16_t *data);
int32_t xgphy_04_SetPhyRegField(uint32_t chip_id, xgphy_04_port_t port, uint8_t dev, uint16_t regAddr,
                                uint8_t fieldOffset, uint8_t fieldLength, uint16_t data);

#endif
