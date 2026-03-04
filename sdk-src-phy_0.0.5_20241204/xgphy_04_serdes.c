#include "xgphy_04.h"
#include "xgphy_04_serdes.h"

int32_t xgphy_04_PatternStringToU8Array(const char *hexString, uint8_t *u8Array)
{
    char normalizedHexString[21] = "00000000000000000000";
    int  nibbles = (int)strlen(hexString);
    int  normalizedStart = 20 - nibbles;
    int  i;

    if (nibbles > 20)
        return XGPHY_04_ERR_FAILED; /* Pattern String exceeds 80 bit maximum */

    for (i = 0; i < nibbles; i++)
        normalizedHexString[normalizedStart + i] = hexString[i];

    for (i = 0; i < 10; i++) {
        char       *endPtr;
        char        byteString[3];
        const char *bytePtr = &(normalizedHexString[i * 2]);

        strncpy(byteString, bytePtr, 2);
        byteString[2] = '\0';
        u8Array[i] = (uint8_t)strtol(byteString, &endPtr, 16);
    }

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_GenerateStringFromU8Array(uint8_t *u8Array, char *hexString)
{
    char   *hexArray = "0123456789ABCDEF";
    int32_t i;
    for (i = 0; i < 10; i++) {
        hexString[i * 2] = hexArray[u8Array[i] >> 4];
        hexString[i * 2 + 1] = hexArray[u8Array[i] & 0xF];
    }
    hexString[20] = '\0';
    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_hw_write_reg(uint32_t chip_id, xgphy_04_port_t port, uint32_t apbAddress, uint32_t value)
{
    apbAddress >>= 2;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_ACCESS_CTRL, XGPHY_04_COMPHY_WRITE_CMD));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_ACCESS_ADDR_REG, (uint16_t)apbAddress));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_DATA_MSB, (value & 0xFFFF0000) >> 16));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_DATA_LSB, value & 0xFFFF));

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_hw_read_reg(uint32_t chip_id, xgphy_04_port_t port, uint32_t apbAddress, uint32_t *value)
{
    uint16_t tmp;

    apbAddress >>= 2;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_ACCESS_CTRL, XGPHY_04_COMPHY_READ_CMD));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_COMPHY_ACCESS_ADDR_REG, (uint16_t)apbAddress));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_COMPHY_DATA_MSB, &tmp));
    *value = (tmp << 16) & 0xFFFF0000;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_COMPHY_DATA_LSB, &tmp));
    *value |= tmp & 0xFFFF;

    return XGPHY_04_ERR_OK;
}

static int32_t xgphy_04_mcesd_write_field_direct(uint32_t chip_id, xgphy_04_port_t port,
                                                 xgphy04_mcesd_field_t field, uint32_t value)
{
    uint32_t regValue, combinedValue;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_hw_read_reg(chip_id, port, field.reg, &regValue));

    combinedValue = (regValue & field.retainMask) | (value << field.loBit);

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_hw_write_reg(chip_id, port, field.reg, combinedValue));

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_serdes_read_reg(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, uint32_t reg, uint32_t *data)
{
    if (reg < 0x8000) {
        xgphy04_mcesd_field_t laneSel = XGPHY_04_LANE_SEL;
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_mcesd_write_field_direct(chip_id, port, laneSel, (uint32_t)lane));
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_hw_read_reg(chip_id, port, reg, data));
    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_serdes_write_field(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                    xgphy04_mcesd_field_t *fieldPtr, uint32_t value)
{
    uint32_t regValue, combinedValue;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_reg(chip_id, port, lane, fieldPtr->reg, &regValue));

    combinedValue = (regValue & fieldPtr->retainMask) | ((value << fieldPtr->loBit) & fieldPtr->mask);

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_hw_write_reg(chip_id, port, fieldPtr->reg, combinedValue));

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_serdes_read_field(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                   xgphy04_mcesd_field_t *fieldPtr, uint32_t *data)
{
    uint32_t regValue;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_reg(chip_id, port, lane, fieldPtr->reg, &regValue));

    *data = (regValue & fieldPtr->mask) >> fieldPtr->loBit;

    return XGPHY_04_ERR_OK;
}

/** @brief                                 预加重参数配置
 * @param[in]          device_id           芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          param               预加重参数
 * @param[in]          paramValue          预加重参数值
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_SetTxEqParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                              XGPHY_04_TXEQ_PARAM param, uint32_t paramValue)
{
    xgphy04_mcesd_field_t txEmPoCtrl = XGPHY_04_TX_EM_PO_CTRL;
    xgphy04_mcesd_field_t txEmPeakCtrl = XGPHY_04_TX_EM_PEAK_CTRL;
    xgphy04_mcesd_field_t txEmPreCtrl = XGPHY_04_TX_EM_PRE_CTRL;
    xgphy04_mcesd_field_t txMargin = XGPHY_04_TX_MARGIN;

    switch (param) {
        case XGPHY_04_TXEQ_EM_POST_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txEmPoCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_EM_PEAK_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txEmPeakCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_EM_PRE_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txEmPreCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_MARGIN:
            if ((0x1 == paramValue) || (0x2 == paramValue))
                return XGPHY_04_ERR_INPUT;
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txMargin, paramValue));
            break;
        default:
            return XGPHY_04_ERR_INPUT;
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 预加重参数获取
 * @param[in]          device_id           芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          param               预加重参数
 * @param[out]         paramValue          预加重参数值
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_GetTxEqParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                              XGPHY_04_TXEQ_PARAM param, uint32_t *paramValue)
{
    xgphy04_mcesd_field_t txEmPoCtrl = XGPHY_04_TX_EM_POST_RD;
    xgphy04_mcesd_field_t txEmPeakCtrl = XGPHY_04_TX_EM_PEAK_RD;
    xgphy04_mcesd_field_t txEmPreCtrl = XGPHY_04_TX_EM_PRE_RD;
    xgphy04_mcesd_field_t txMargin = XGPHY_04_TX_MARGIN;

    switch (param) {
        case XGPHY_04_TXEQ_EM_POST_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txEmPoCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_EM_PEAK_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txEmPeakCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_EM_PRE_CTRL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txEmPreCtrl, paramValue));
            break;
        case XGPHY_04_TXEQ_MARGIN:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txMargin, paramValue));
            break;
        default:
            return XGPHY_04_ERR_INPUT;
    }

    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_ErrorCheckRsFec(uint32_t chip_id, xgphy_04_port_t port)
{
    xgphy_04_port_macmode_t macType;
    uint16_t                macLinkDownSpeed, macMaxIfSpeed;
    xgphy_04_bool_t         macIfPowerDown;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetMacMode(chip_id, port, &macType, &macIfPowerDown, &macLinkDownSpeed, &macMaxIfSpeed));

    /* Check mac type and on primary port */
    if (macType == XGPHY_04_PORT_MACMODE_20G_DXGMII) {
        if (port % 2) {
            XGPHY_04_PRINT("RS-FEC is on primary port only. \n");
            return XGPHY_04_ERR_FAILED;
        }
    } else if (macType == XGPHY_04_PORT_MACMODE_20G_QXGMII) {
        if (port % 4) {
            XGPHY_04_PRINT("RS-FEC is on primary port only. \n");
            return XGPHY_04_ERR_FAILED;
        }
    } else if (macType == XGPHY_04_PORT_MACMODE_OXGMII || macType == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
        if (port % 8) {
            XGPHY_04_PRINT("RS-FEC is on primary port only. \n");
            return XGPHY_04_ERR_FAILED;
        }
    } else {
        XGPHY_04_PRINT("RS-FEC is not supported on this mac type. \n");
        return XGPHY_04_ERR_FAILED;
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 复位端口C unit
 * @param[in]          device_id           芯片编号
 * @param[in]          port                端口号
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_CunitSwReset(uint32_t chip_id, xgphy_04_port_t port)
{
    xgphy_04_port_macmode_t currMacType;
    uint16_t                currMacLinkDownSpeed, currMacMaxIfSpeed;
    xgphy_04_bool_t         currMacIfPowerDown;
    uint16_t                regValue;

    /* WARNING: */
    /* Assumes if MacType has been changed, the software reset has been issued already */
    /* at the same time the change was made, otherwise the readback of the MACTYPE won't be correct */
    /* If mactype was changed, but port reset was not issued, the readback will be incorrect */
    /* and this code will change the mactype to the readback value (which will have been the previous mactype) */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetMacMode(chip_id, port, &currMacType, &currMacIfPowerDown, &currMacLinkDownSpeed, &currMacMaxIfSpeed));

    /* Must pass in the first(Master) port for DXGMII/QXGMII/OXGMII modes */
    if (currMacType == XGPHY_04_PORT_MACMODE_DXGMII || currMacType == XGPHY_04_PORT_MACMODE_20G_DXGMII
        || currMacType == XGPHY_04_PORT_MACMODE_QXGMII || currMacType == XGPHY_04_PORT_MACMODE_20G_QXGMII
        || currMacType == XGPHY_04_PORT_MACMODE_OXGMII || currMacType == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, XGPHY_04_CUNIT_PORT_CTRL2, 6, 1, &regValue));
        if (regValue != 0x1) {
            XGPHY_04_PRINT("Must pass in the Master(first) port of the port group\n");
            XGPHY_04_PRINT("P0/P2 (P4/P6) for DXGMII, P0 (P4) for QXGMII/OXGMII/OXGMII_PARTNER)\n");
            return XGPHY_04_ERR_FAILED;
        }
    }

    /* this will reset all 4 grouped ports for the DXGMII/QXGMII/OXGMII modes */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_CUNIT_PORT_CTRL, 15, 1, 1));

    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_RsFECGroupEnable(uint32_t chip_id, xgphy_04_port_t port, uint16_t enable)
{
    xgphy_04_port_macmode_t macType;
    uint16_t                macLinkDownSpeed, macMaxIfSpeed, idx;
    xgphy_04_bool_t         macIfPowerDown;
    uint16_t                portNumInGroup = 0;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetMacMode(chip_id, port, &macType, &macIfPowerDown, &macLinkDownSpeed, &macMaxIfSpeed));

    if (macType == XGPHY_04_PORT_MACMODE_20G_DXGMII) {
        portNumInGroup = 2;
    } else if (macType == XGPHY_04_PORT_MACMODE_20G_QXGMII) {
        portNumInGroup = 4;
    } else if (macType == XGPHY_04_PORT_MACMODE_OXGMII) {
        XGPHY_04_PRINT("RS-FEC can't be set/unset for this device in OXGMII mode. \n");
        return XGPHY_04_ERR_FAILED;
    } else {
        XGPHY_04_PRINT("only applicable to 20G mac types. \n");
        return XGPHY_04_ERR_FAILED;
    }

    /* enable/disable RS-FEC in each port of the group */
    for (idx = 0; idx < portNumInGroup; idx++) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port + idx, XGPHY_04_CUNIT_PORT_CTRL2, 13, 2, ((1 << 1) | enable)));
    }

    /* c unit need to apply a sw reset to take effect, only need to apply to the primary port of the group  */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_CunitSwReset(chip_id, port));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 使能RS-FEC功能
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，只支持20G serdes对应的port
 * @param[in]          readToClear         读取RS-FEC counter时是否读清counter
 * @param[in]          enable              使能或去使能
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_RsFECEnable(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t readToClear, uint16_t enable)
{
    uint16_t temp;

    /* ensure only allow primary port */
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    /* set enable/disable to all the ports in the group */
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_RsFECGroupEnable(chip_id, port, enable));

    temp = (readToClear == XGPHY_04_TRUE) ? 0 : 1;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_RS_FEC_CTRL_STATUS7, 0, 1, temp));

    return XGPHY_04_ERR_OK;
}

/** @brief                                        配置RS-FEC功能
 * @param[in]          chip_id                    芯片编号
 * @param[in]          port                       端口号，只支持20G serdes对应的port
 * @param[in]          bypassIndicationEnable     FEC解码器是否向PCS指示错误
 *                     -XGPHY_04_ENABLE_ENABLED   不指示错误
 *                     -XGPHY_04_ENABLE_DISABLED  指示错误
 *
 * @param[in]          bypassCorrectionEnable     FEC解码器检测时是否纠错
 *                     -XGPHY_04_ENABLE_ENABLED   不纠错
 *                     -XGPHY_04_ENABLE_DISABLED  纠错
 *
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_SetRsFecControl(uint32_t chip_id, xgphy_04_port_t port,
                                 uint16_t bypassIndicationEnable, uint16_t bypassCorrectionEnable)
{
    uint16_t data16Bits;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    if (bypassCorrectionEnable == XGPHY_04_ENABLE_ENABLED && bypassIndicationEnable == XGPHY_04_ENABLE_ENABLED) {
        XGPHY_04_PRINT("Bypass both is an error\n");
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_CONTROL, &data16Bits));
    xgphy_04_SetRegFieldToWord(data16Bits, bypassCorrectionEnable, 0, 1, &data16Bits);
    xgphy_04_SetRegFieldToWord(data16Bits, bypassIndicationEnable, 1, 1, &data16Bits);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, XGPHY_04_RS_FEC_CONTROL, data16Bits));

    return XGPHY_04_ERR_OK;
}

/** @brief                                       获取RS-FEC功能配置
 * @param[in]          chip_id                   芯片编号
 * @param[in]          port                      端口号，只支持20G serdes对应的port
 * @param[out]         bypassIndicationEnable    FEC解码器是否向PCS指示错误
 *                     -XGPHY_04_ENABLE_ENABLED  不指示错误
 *                     -XGPHY_04_ENABLE_DISABLED 指示错误
 *
 * @param[out]         bypassCorrectionEnable    FEC解码器检测时是否纠错
 *                     -XGPHY_04_ENABLE_ENABLED  不纠错
 *                     -XGPHY_04_ENABLE_DISABLED 纠错
 *
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_GetRsFecControl(uint32_t chip_id, xgphy_04_port_t port,
                                 uint16_t *bypassIndicationEnable, uint16_t *bypassCorrectionEnable)
{
    uint16_t data16Bits;

    *bypassIndicationEnable = *bypassCorrectionEnable = 0;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_CONTROL, &data16Bits));
    xgphy_04_GetRegFieldFromWord(data16Bits, 0, 1, bypassCorrectionEnable);
    xgphy_04_GetRegFieldFromWord(data16Bits, 1, 1, bypassIndicationEnable);

    return XGPHY_04_ERR_OK;
}

/** @brief                                   获取RS-FEC功能状态
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，只支持20G serdes对应的port
 * @param[out]         pcsLaneAlignment      FEC解码器的PCS通道是否对齐
 *                     -1 = 对齐
 *                     -0 = 没对齐
 *
 * @param[out]         fecLaneAlignment      FEC接收器通道是否锁定和对齐
 *                     -1 = 对齐
 *                     -0 = 没对齐
 *
 * @param[out]         latchedRsFecHighErr   FEC错误指示的第一次获取时的状态
 *
 * @param[out]         currRsFecHighErr      FEC错误指示的第二次获取时的状态（当前状态）
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_GetRsFecStatus(uint32_t chip_id, xgphy_04_port_t port,
                                uint16_t *pcsLaneAlignment, uint16_t *fecLaneAlignment,
                                uint16_t *latchedRsFecHighErr, uint16_t *currRsFecHighErr)
{
    uint16_t data16Bits;

    *pcsLaneAlignment = *fecLaneAlignment = *latchedRsFecHighErr = *currRsFecHighErr = 0;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_STATUS, &data16Bits));
    xgphy_04_GetRegFieldFromWord(data16Bits, 15, 1, pcsLaneAlignment);
    xgphy_04_GetRegFieldFromWord(data16Bits, 14, 1, fecLaneAlignment);
    xgphy_04_GetRegFieldFromWord(data16Bits, 2, 1, latchedRsFecHighErr);

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, XGPHY_04_RS_FEC_STATUS, 2, 1, currRsFecHighErr));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 复位RS-FEC模块
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，只支持20G serdes对应的port
 * @return             XGPHY_04_xxx
 * @note               此功能会清除RS-FEC counters
 */
int32_t xgphy_04_RsFECReset(uint32_t chip_id, xgphy_04_port_t port)
{
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_RS_FEC_CONTROL1, 6, 2, 0x3));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_RS_FEC_CONTROL1, 6, 2, 0x2));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_RS_FEC_CONTROL1, 6, 2, 0x0));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取RS-FEC corrected codewords counter
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，只支持20G serdes对应的port
 * @param[out]         codeWordCounter     corrected codewords counter
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetRsFecCorrectedCwCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *codeWordCounter)
{
    uint16_t correctedCodeWordLower, correctedCodeWordUpper;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_CORR_CW_LOW, &correctedCodeWordLower));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_CORR_CW_UPPER, &correctedCodeWordUpper));

    *codeWordCounter = correctedCodeWordLower;
    *codeWordCounter |= (((uint32_t)(correctedCodeWordUpper)) << 16);

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取RS-FEC uncorrected codewords counter
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，只支持20G serdes对应的port
 * @param[out]         codeWordCounter     uncorrected codewords counter
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetRsFecUnCorrectedCwCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *codeWordCounter)
{
    uint16_t uncorrectedCodeWordLower, uncorrectedCodeWordUpper;

    *codeWordCounter = 0;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_UNCORR_CW_LOW, &uncorrectedCodeWordLower));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_UNCORR_CW_UPPER, &uncorrectedCodeWordUpper));

    *codeWordCounter = uncorrectedCodeWordLower;
    *codeWordCounter |= (((uint32_t)(uncorrectedCodeWordUpper)) << 16);

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取RS-FEC symbol error counter
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，只支持20G serdes对应的port
 * @param[out]         errorCounter        symbol error counter
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetRsFecSymbolErrorCntr(uint32_t chip_id, xgphy_04_port_t port, uint32_t *errorCounter)
{
    uint16_t symbolErrorCtrLower, symbolErrorCtrUpper;

    *errorCounter = 0;

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ErrorCheckRsFec(chip_id, port));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_SYM_ERR_CTR_LOW, &symbolErrorCtrLower));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_RS_FEC_SYM_ERR_CTR_UPPER, &symbolErrorCtrUpper));

    *errorCounter = symbolErrorCtrLower;
    *errorCounter |= (((uint32_t)(symbolErrorCtrUpper)) << 16);

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_pin_cfg_set(uint32_t chip_id, xgphy_04_port_t port, uint16_t pin, uint32_t pinValue)
{
    uint16_t i;
    uint16_t mask = 0;
    uint16_t ctrlReg = 0xFFFF;
    uint8_t  overWriteBit = 16;
    uint8_t  ctrlFiledOffset = 0;
    uint8_t  ctrlFieldLength = 1;

    switch (pin) {
        case XGPHY_04_PIN_RESET:
            ctrlReg = 0xF08B;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_ISOLATION_ENB:
            XGPHY_04_PRINT("PIN_ISOLATION_ENB is tied to high and cannot be modified.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_BG_RDY:
            ctrlReg = 0xF089;
            overWriteBit = 15;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_SIF_SEL:
            XGPHY_04_PRINT("PIN_SIF_SEL is tied to low and cannot be modified.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_MCU_CLK:
            XGPHY_04_PRINT("PIN_MCU_CLK is set to 312Mhz and cannot be modified.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_DIRECT_ACCESS_EN:
            ctrlReg = 0xF08B;
            overWriteBit = 5;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_PHY_MODE:
            ctrlReg = 0xF089;
            overWriteBit = 5;
            ctrlFiledOffset = 2;
            ctrlFieldLength = 3;
            break;

        case XGPHY_04_PIN_REFCLK_SEL:
            ctrlReg = 0xF089;
            overWriteBit = 13;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_REF_FREF_SEL:
            ctrlReg = 0xF089;
            overWriteBit = 11;
            ctrlFiledOffset = 6;
            ctrlFieldLength = 5;
            break;

        case XGPHY_04_PIN_PHY_GEN_TX0:
            ctrlReg = 0xF081;
            overWriteBit = 11;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            break;

        case XGPHY_04_PIN_PHY_GEN_TX1:
            ctrlReg = 0xF081;
            overWriteBit = 11;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_PHY_GEN_RX0:
            ctrlReg = 0xF081;
            overWriteBit = 11;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            break;

        case XGPHY_04_PIN_PHY_GEN_RX1:
            ctrlReg = 0xF081;
            overWriteBit = 11;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_DFE_EN0:
            ctrlReg = 0xF083;
            overWriteBit = 11;
            ctrlFiledOffset = 10;
            break;

        case XGPHY_04_PIN_DFE_EN1:
            ctrlReg = 0xF083;
            overWriteBit = 11;
            ctrlFiledOffset = 10;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_PLL0:
            ctrlReg = 0xF080;
            overWriteBit = 15;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_PU_PLL1:
            ctrlReg = 0xF080;
            overWriteBit = 15;
            ctrlFiledOffset = 14;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_RX0:
            ctrlReg = 0xF080;
            overWriteBit = 13;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_PU_RX1:
            ctrlReg = 0xF080;
            overWriteBit = 13;
            ctrlFiledOffset = 12;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_TX0:
            ctrlReg = 0xF080;
            overWriteBit = 11;
            ctrlFiledOffset = 10;
            break;

        case XGPHY_04_PIN_PU_TX1:
            ctrlReg = 0xF080;
            overWriteBit = 11;
            ctrlFiledOffset = 10;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_IDLE0:
            ctrlReg = 0xF082;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_TX_IDLE1:
            ctrlReg = 0xF082;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_IVREF:
            ctrlReg = 0xF080;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_RX_TRAIN_ENABLE0:
            ctrlReg = 0xF083;
            overWriteBit = 7;
            ctrlFiledOffset = 6;
            break;

        case XGPHY_04_PIN_RX_TRAIN_ENABLE1:
            ctrlReg = 0xF083;
            overWriteBit = 7;
            ctrlFiledOffset = 6;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_TRAIN_COMPLETE0:
            ctrlReg = 0xF083;
            overWriteBit = 5;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_RX_TRAIN_COMPLETE1:
            ctrlReg = 0xF083;
            overWriteBit = 5;
            ctrlFiledOffset = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_TRAIN_FAILED0:
            XGPHY_04_PRINT("mtdSerdes28X2SetPinCfg: PIN_RX_TRAIN_FAILED0 is read-only latched status.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_RX_TRAIN_FAILED1:
            XGPHY_04_PRINT("mtdSerdes28X2SetPinCfg: PIN_RX_TRAIN_FAILED1 is read-only latched status.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_TX_TRAIN_ENABLE0:
            ctrlReg = 0xF084;
            overWriteBit = 15;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_TX_TRAIN_ENABLE1:
            ctrlReg = 0xF084;
            overWriteBit = 15;
            ctrlFiledOffset = 14;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_TRAIN_COMPLETE0:
            ctrlReg = 0xF084;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_TX_TRAIN_COMPLETE1:
            ctrlReg = 0xF084;
            overWriteBit = 9;
            ctrlFiledOffset = 8;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_TRAIN_FAILED0:
            XGPHY_04_PRINT("PIN_TX_TRAIN_FAILED0 is read-only latched status.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_TX_TRAIN_FAILED1:
            XGPHY_04_PRINT("PIN_TX_TRAIN_FAILED1 is read-only latched status.\n");
            return XGPHY_04_ERR_FAILED;

        case XGPHY_04_PIN_SQ_DETECTED_LPF0:
            ctrlReg = 0xF078;
            overWriteBit = 13;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_SQ_DETECTED_LPF1:
            ctrlReg = 0xF078;
            overWriteBit = 13;
            ctrlFiledOffset = 12;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_INIT0:
            ctrlReg = 0xF080;
            overWriteBit = 5;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_RX_INIT1:
            ctrlReg = 0xF080;
            overWriteBit = 5;
            ctrlFiledOffset = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_INIT_DONE0:
            ctrlReg = 0xF078;
            overWriteBit = 7;
            ctrlFiledOffset = 6;
            break;

        case XGPHY_04_PIN_RX_INIT_DONE1:
            ctrlReg = 0xF078;
            overWriteBit = 7;
            ctrlFiledOffset = 6;
            port += 1;
            break;
    }

    for (i = 0; i < ctrlFieldLength; i++) {
        mask |= (0x1 << i);
    }

    /* only lower 16-bit is used in pinValue. Need update to handle upper 16-bit if needed */
    pinValue = pinValue & mask;

    if (overWriteBit < 16) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, ctrlReg, overWriteBit, 1, 0x1));
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, ctrlReg, ctrlFiledOffset, ctrlFieldLength, (uint16_t)pinValue));

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_pin_cfg_get(uint32_t chip_id, xgphy_04_port_t port, uint16_t pin, uint32_t *pinValue)
{
    uint16_t pinValue16Bit;
    uint16_t ctrlReg = 0xFFFF;
    uint8_t  ctrlFiledOffset = 0;
    uint8_t  ctrlFieldLength = 1;

    *pinValue = 0;

    switch (pin) {
        case XGPHY_04_PIN_RESET:
            ctrlReg = 0xF08B;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_ISOLATION_ENB:
            /* PIN_ISOLATION_ENB is tied to high and cannot be modified */
            *pinValue = 0x1;
            return XGPHY_04_ERR_OK;

        case XGPHY_04_PIN_BG_RDY:
            ctrlReg = 0xF089;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_SIF_SEL:
            /* PIN_SIF_SEL is tied to low and cannot be modified */
            *pinValue = 0x0;
            return XGPHY_04_ERR_OK;

        case XGPHY_04_PIN_MCU_CLK:
            /* PIN_MCU_CLK is set to 312Mhz and cannot be modified */
            *pinValue = 0x0;
            return XGPHY_04_ERR_OK;

        case XGPHY_04_PIN_DIRECT_ACCESS_EN:
            ctrlReg = 0xF08B;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_PHY_MODE:
            ctrlReg = 0xF089;
            ctrlFiledOffset = 2;
            ctrlFieldLength = 3;
            break;

        case XGPHY_04_PIN_REFCLK_SEL:
            ctrlReg = 0xF089;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_REF_FREF_SEL:
            ctrlReg = 0xF089;
            ctrlFiledOffset = 6;
            ctrlFieldLength = 5;
            break;

        case XGPHY_04_PIN_PHY_GEN_TX0:
            ctrlReg = 0xF081;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            break;

        case XGPHY_04_PIN_PHY_GEN_TX1:
            ctrlReg = 0xF081;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_PHY_GEN_RX0:
            ctrlReg = 0xF081;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            break;

        case XGPHY_04_PIN_PHY_GEN_RX1:
            ctrlReg = 0xF081;
            ctrlFiledOffset = 7;
            ctrlFieldLength = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_DFE_EN0:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 10;
            break;

        case XGPHY_04_PIN_DFE_EN1:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 10;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_PLL0:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_PU_PLL1:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 14;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_RX0:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_PU_RX1:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 12;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_TX0:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 10;
            break;

        case XGPHY_04_PIN_PU_TX1:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 10;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_IDLE0:
            ctrlReg = 0xF082;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_TX_IDLE1:
            ctrlReg = 0xF082;
            ctrlFiledOffset = 8;
            port += 1;
            break;

        case XGPHY_04_PIN_PU_IVREF:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_RX_TRAIN_ENABLE0:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 6;
            break;

        case XGPHY_04_PIN_RX_TRAIN_ENABLE1:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 6;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_TRAIN_COMPLETE0:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_RX_TRAIN_COMPLETE1:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_TRAIN_FAILED0:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 1;
            break;

        case XGPHY_04_PIN_RX_TRAIN_FAILED1:
            ctrlReg = 0xF083;
            ctrlFiledOffset = 1;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_TRAIN_ENABLE0:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 14;
            break;

        case XGPHY_04_PIN_TX_TRAIN_ENABLE1:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 14;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_TRAIN_COMPLETE0:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 8;
            break;

        case XGPHY_04_PIN_TX_TRAIN_COMPLETE1:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 8;
            port += 1;
            break;

        case XGPHY_04_PIN_TX_TRAIN_FAILED0:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 5;
            break;

        case XGPHY_04_PIN_TX_TRAIN_FAILED1:
            ctrlReg = 0xF084;
            ctrlFiledOffset = 5;
            port += 1;
            break;

        case XGPHY_04_PIN_SQ_DETECTED_LPF0:
            ctrlReg = 0xF078;
            ctrlFiledOffset = 12;
            break;

        case XGPHY_04_PIN_SQ_DETECTED_LPF1:
            ctrlReg = 0xF078;
            ctrlFiledOffset = 12;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_INIT0:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 4;
            break;

        case XGPHY_04_PIN_RX_INIT1:
            ctrlReg = 0xF080;
            ctrlFiledOffset = 4;
            port += 1;
            break;

        case XGPHY_04_PIN_RX_INIT_DONE0:
            ctrlReg = 0xF078;
            ctrlFiledOffset = 6;
            break;

        case XGPHY_04_PIN_RX_INIT_DONE1:
            ctrlReg = 0xF078;
            ctrlFiledOffset = 6;
            port += 1;
            break;
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, ctrlReg, ctrlFiledOffset, ctrlFieldLength, &pinValue16Bit));
    *pinValue |= pinValue16Bit & 0xFFFF;

    return XGPHY_04_ERR_OK;
}

int32_t xgphy_04_pin_poll(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_pin_cfg_t pin, uint32_t value, uint32_t timeout_ms)
{
    uint32_t i;
    uint32_t data;

    for (i = 0; i < timeout_ms; i++) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, pin, &data));
        if (data == value)
            return XGPHY_04_ERR_OK;

        XGPHY_04_DELAY_MS(1);
    }

    return XGPHY_04_ERR_FAILED;
}

/** @brief                                 配置serdes ctle参数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          param               CTLE parameter
 * @param[in]          paramValue          配置值
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_SetCTLEParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                              xgphy_04_ctle_param_t param, uint32_t paramValue)
{
    xgphy04_mcesd_field_t ffeDataRate = XGPHY_04_FFE_DATA_RATE;
    xgphy04_mcesd_field_t res1Sel = XGPHY_04_RES1_SEL;
    xgphy04_mcesd_field_t res2SelE = XGPHY_04_RES2_SEL_E;
    xgphy04_mcesd_field_t res2SelO = XGPHY_04_RES2_SEL_O;
    xgphy04_mcesd_field_t cap1Sel = XGPHY_04_CAP1_SEL;
    xgphy04_mcesd_field_t cap2SelE = XGPHY_04_CAP2_SEL_E;
    xgphy04_mcesd_field_t cap2SelO = XGPHY_04_CAP2_SEL_O;

    switch (param) {
        case XGPHY_04_CTLE_DATA_RATE:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ffeDataRate, paramValue));
            break;
        case XGPHY_04_CTLE_RES1_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &res1Sel, paramValue));
            break;
        case XGPHY_04_CTLE_RES2_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &res2SelE, paramValue));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &res2SelO, paramValue));
            break;
        case XGPHY_04_CTLE_CAP1_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &cap1Sel, paramValue));
            break;
        case XGPHY_04_CTLE_CAP2_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &cap2SelE, paramValue));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &cap2SelO, paramValue));
            break;
        default:
            return XGPHY_04_ERR_FAILED; /* Unsupported parameter */
    }

    return XGPHY_04_ERR_OK;
}


/** @brief                                 获取serdes ctle参数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          param               CTLE parameter
 * @param[out]         paramValue          配置的参数值
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetCTLEParam(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                              xgphy_04_ctle_param_t param, uint32_t *paramValue)
{
    xgphy04_mcesd_field_t ffeDataRate = XGPHY_04_FFE_DATA_RATE;
    xgphy04_mcesd_field_t res1Sel = XGPHY_04_RES1_SEL;
    xgphy04_mcesd_field_t res2SelE = XGPHY_04_RES2_SEL_E;
    xgphy04_mcesd_field_t cap1Sel = XGPHY_04_CAP1_SEL;
    xgphy04_mcesd_field_t cap2SelE = XGPHY_04_CAP2_SEL_E;

    switch (param) {
        case XGPHY_04_CTLE_DATA_RATE:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &ffeDataRate, paramValue));
            break;
        case XGPHY_04_CTLE_RES1_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &res1Sel, paramValue));
            break;
        case XGPHY_04_CTLE_RES2_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &res2SelE, paramValue));
            break;
        case XGPHY_04_CTLE_CAP1_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &cap1Sel, paramValue));
            break;
        case XGPHY_04_CTLE_CAP2_SEL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &cap2SelE, paramValue));
            break;
        default:
            return XGPHY_04_ERR_FAILED; /* Unsupported parameter */
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 使能serdes dfe功能
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          state               XGPHY_04_ENABLE_ENABLED:使能 XGPHY_04_ENABLE_DISABLED:不使能
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_SetDfeEnable(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_bool_t state)
{
    switch (lane) {
        case 0:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_DFE_EN0, state));
            break;
        case 1:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_DFE_EN1, state));
            break;
        default:
            return XGPHY_04_ERR_FAILED; /* Invalid lane */
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 查看是否使能serdes dfe功能
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[out]         state               XGPHY_04_ENABLE_ENABLED:使能 XGPHY_04_ENABLE_DISABLED:不使能
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetDfeEnable(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane, xgphy_04_bool_t *state)
{
    uint32_t pinValue;

    switch (lane) {
        case 0:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_DFE_EN0, &pinValue));
            break;
        case 1:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_DFE_EN1, &pinValue));
            break;
        default:
            return XGPHY_04_ERR_FAILED; /* Invalid lane */
    }

    *state = (pinValue == 0) ? XGPHY_04_FALSE : XGPHY_04_TRUE;

    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_ConvertSignedMagnitudeToI32(uint32_t sm, uint16_t smBits)
{
    int32_t value;

    if ((sm >> (smBits - 1)) == 0)
        return (int32_t)sm;
    else {
        value = (int32_t)(sm & ((1 << (smBits - 1)) - 1));
        return -value;
    }
}

static int32_t _xgphy_04_serdes_ReadField(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                          xgphy04_mcesd_field_t *fieldPtr, uint32_t *data)
{
    uint32_t regValue;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_reg(chip_id, port, lane, fieldPtr->reg, &regValue));

    /* Compute the field value */
    *data = (regValue & fieldPtr->mask) >> fieldPtr->loBit;

    return XGPHY_04_ERR_OK;
}

/** @brief                                 查看serdes dfe tap参数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          tap                 tap参数
 * @param[out]         tapValue            参数值
 * @return             XGPHY_04_xxx
 * @note               
 */
int32_t xgphy_04_GetDfeTap(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                           xgphy_04_dfe_tap_t tap, int32_t *tapValue)
{
    uint32_t              dataEven, dataOdd;
    int32_t               signedEven, signedOdd;
    xgphy04_mcesd_field_t f0DNE = XGPHY_04_DFE_F0_D_N_E;
    xgphy04_mcesd_field_t f0DNO = XGPHY_04_DFE_F0_D_N_O;
    xgphy04_mcesd_field_t f0DPE = XGPHY_04_DFE_F0_D_P_E;
    xgphy04_mcesd_field_t f0DPO = XGPHY_04_DFE_F0_D_P_O;
    xgphy04_mcesd_field_t f1E = XGPHY_04_DFE_F1_E;
    xgphy04_mcesd_field_t f1O = XGPHY_04_DFE_F1_O;
    xgphy04_mcesd_field_t f2E = XGPHY_04_DFE_F2_D_N_E;
    xgphy04_mcesd_field_t f2O = XGPHY_04_DFE_F2_D_N_O;
    xgphy04_mcesd_field_t f2DPE = XGPHY_04_DFE_F2_D_P_E;
    xgphy04_mcesd_field_t f2DPO = XGPHY_04_DFE_F2_D_P_O;
    xgphy04_mcesd_field_t f3DNE = XGPHY_04_DFE_F3_D_N_E;
    xgphy04_mcesd_field_t f3DNO = XGPHY_04_DFE_F3_D_N_O;
    xgphy04_mcesd_field_t f3DPE = XGPHY_04_DFE_F3_D_P_E;
    xgphy04_mcesd_field_t f3DPO = XGPHY_04_DFE_F3_D_P_O;
    xgphy04_mcesd_field_t f4E = XGPHY_04_DFE_F4_E;
    xgphy04_mcesd_field_t f4O = XGPHY_04_DFE_F4_O;
    xgphy04_mcesd_field_t f5E = XGPHY_04_DFE_F5_E;
    xgphy04_mcesd_field_t f5O = XGPHY_04_DFE_F5_O;
    xgphy04_mcesd_field_t f6E = XGPHY_04_DFE_F6_E;
    xgphy04_mcesd_field_t f6O = XGPHY_04_DFE_F6_O;
    xgphy04_mcesd_field_t f7E = XGPHY_04_DFE_F7_E;
    xgphy04_mcesd_field_t f7O = XGPHY_04_DFE_F7_O;
    xgphy04_mcesd_field_t f8E = XGPHY_04_DFE_F8_E;
    xgphy04_mcesd_field_t f8O = XGPHY_04_DFE_F8_O;
    xgphy04_mcesd_field_t f9E = XGPHY_04_DFE_F9_E;
    xgphy04_mcesd_field_t f9O = XGPHY_04_DFE_F9_O;
    xgphy04_mcesd_field_t f10E = XGPHY_04_DFE_F10_E;
    xgphy04_mcesd_field_t f10O = XGPHY_04_DFE_F10_O;
    xgphy04_mcesd_field_t f11E = XGPHY_04_DFE_F11_E;
    xgphy04_mcesd_field_t f11O = XGPHY_04_DFE_F11_O;
    xgphy04_mcesd_field_t f12E = XGPHY_04_DFE_F12_E;
    xgphy04_mcesd_field_t f12O = XGPHY_04_DFE_F12_O;
    xgphy04_mcesd_field_t f13E = XGPHY_04_DFE_F13_E;
    xgphy04_mcesd_field_t f13O = XGPHY_04_DFE_F13_O;
    xgphy04_mcesd_field_t f14E = XGPHY_04_DFE_F14_E;
    xgphy04_mcesd_field_t f14O = XGPHY_04_DFE_F14_O;
    xgphy04_mcesd_field_t f15E = XGPHY_04_DFE_F15_E;
    xgphy04_mcesd_field_t f15O = XGPHY_04_DFE_F15_O;
    xgphy04_mcesd_field_t ff0E = XGPHY_04_DFE_FF0_E;
    xgphy04_mcesd_field_t ff0O = XGPHY_04_DFE_FF0_O;
    xgphy04_mcesd_field_t ff1E = XGPHY_04_DFE_FF1_E;
    xgphy04_mcesd_field_t ff1O = XGPHY_04_DFE_FF1_O;
    xgphy04_mcesd_field_t ff2E = XGPHY_04_DFE_FF2_E;
    xgphy04_mcesd_field_t ff2O = XGPHY_04_DFE_FF2_O;
    xgphy04_mcesd_field_t ff3E = XGPHY_04_DFE_FF3_E;
    xgphy04_mcesd_field_t ff3O = XGPHY_04_DFE_FF3_O;
    xgphy04_mcesd_field_t ff4E = XGPHY_04_DFE_FF4_E;
    xgphy04_mcesd_field_t ff4O = XGPHY_04_DFE_FF4_O;
    xgphy04_mcesd_field_t ff5E = XGPHY_04_DFE_FF5_E;
    xgphy04_mcesd_field_t ff5O = XGPHY_04_DFE_FF5_O;

    /* For a given tap, Even & Odd samplers are averaged */
    switch (tap) {
        case XGPHY_04_DFE_F0_N: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f0DNE, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f0DNO, &dataOdd));
            *tapValue = (dataEven + dataOdd) / 2; /* F0 is always a positive value */
        } break;
        case XGPHY_04_DFE_F0_P: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f0DPE, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f0DPO, &dataOdd));
            *tapValue = (dataEven + dataOdd) / 2; /* F0 is always a positive value */
        } break;
        case XGPHY_04_DFE_F1: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f1E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f1O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f1E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f1O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F2_N: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f2E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f2O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f2E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f2O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F2_P: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f2DPE, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f2DPO, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f2DPE.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f2DPO.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F3_N: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f3DNE, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f3DNO, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f3DNE.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f3DNO.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F3_P: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f3DPE, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f3DPO, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f3DPE.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f3DPO.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F4: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f4E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f4O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f4E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f4O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F5: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f5E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f5O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f5E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f5O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F6: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f6E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f6O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f6E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f6O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F7: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f7E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f7O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f7E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f7O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F8: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f8E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f8O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f8E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f8O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F9: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f9E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f9O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f9E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f9O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F10: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f10E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f10O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f10E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f10O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F11: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f11E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f11O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f11E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f11O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F12: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f12E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f12O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f12E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f12O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F13: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f13E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f13O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f13E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f13O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F14: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f14E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f14O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f14E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f14O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_F15: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f15E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &f15O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, f15E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, f15O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF0: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff0E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff0O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff0E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff0O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF1: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff1E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff1O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff1E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff1O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF2: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff2E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff2O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff2E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff2O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF3: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff3E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff3O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff3E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff3O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF4: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff4E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff4O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff4E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff4O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        case XGPHY_04_DFE_FF5: {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff5E, &dataEven));
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_ReadField(chip_id, port, lane, &ff5O, &dataOdd));
            signedEven = _xgphy_04_ConvertSignedMagnitudeToI32(dataEven, ff5E.totalBits);
            signedOdd = _xgphy_04_ConvertSignedMagnitudeToI32(dataOdd, ff5O.totalBits);
            *tapValue = (signedEven + signedOdd) / 2;
        } break;
        default:
            return XGPHY_04_ERR_FAILED; /* Unsupported DFE tap */
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 配置serdes prbs pattern
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[in]          pattSel             pattern参数
 *                     -0000 = IEEE 49.2.8 - PRBS 31
 *                     -0001 = PRBS 7
 *                     -0010 = PRBS 9 IEEE 83.7
 *                     -0011 = PRBS 23
 *                     -0100 = PRBS 31 Inverted
 *                     -0101 = PRBS 7 Inverted
 *                     -1000 = PRBS 15
 *                     -1001 = PRBS 15 Inverted
 *                     -0110 = PBBS 9 Inverted
 *                     -0111 = PRBS 23 Inverted
 *                     -1100 = High-frequency pattern
 *                     -1101 = Low-frequency pattern
 *                     -1110 = Mixed-frequency pattern
 *                     -1111 = Square-wave pattern
 * @return             XGPHY_04_xxx
 * @note               此配置需要打开rx或tx才能配，只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
 */
int32_t xgphy_04_SetPRBSPattern(uint32_t chip_id, xgphy_04_port_t port, uint16_t pattSel)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_PATTERN_SEL_BIT, 4, (uint16_t)pattSel));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 使能serdes prbs发送和接收
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[in]          txEnable            发送使能
 * @param[in]          rxEnable            接收使能
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_SetPRBSEnableTxRx(uint32_t chip_id, xgphy_04_port_t port, uint16_t txEnable, uint16_t rxEnable)
{
    uint16_t temp;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, 0xF097, &temp));

    if (rxEnable == XGPHY_04_ENABLE_ENABLED) {
        xgphy_04_SetRegFieldToWord(temp, 0x2, 12, 2, &temp);
    } else {
        xgphy_04_SetRegFieldToWord(temp, 0x1, 12, 2, &temp);
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 4, 0xF097, temp));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, &temp));
    xgphy_04_SetRegFieldToWord(temp, txEnable, XGPHY_04_PRBS_TX_EN_BIT, 1, &temp);
    xgphy_04_SetRegFieldToWord(temp, rxEnable, XGPHY_04_PRBS_RX_EN_BIT, 1, &temp);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, temp));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 清除serdes prbs counter
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_PRBSCounterReset(uint32_t chip_id, xgphy_04_port_t port)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_CTR_RESET_BIT, 1, (uint16_t)1));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 配置counter是否在lock前开始prbs计数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[in]          disableWaitforLock  0x0:等到lock后开始计数，0x1:不等直接开始计数
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_SetPRBSWaitForLock(uint32_t chip_id, xgphy_04_port_t port, uint16_t disableWaitforLock)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_WAIT_LOCK_BIT, 1, disableWaitforLock));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取counter是否在lock前开始prbs计数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[out]         disableWaitforLock  0x0:等到lock后开始计数，0x1:不等直接开始计数
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_GetPRBSWaitForLock(uint32_t chip_id, xgphy_04_port_t port, uint16_t *disableWaitforLock)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_WAIT_LOCK_BIT, 1, disableWaitforLock));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 配置serdes prbs counter是否读清
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[in]          enableReadClear     0x0:不使能，0x1:使能
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_SetPRBSClearOnRead(uint32_t chip_id, xgphy_04_port_t port, uint16_t enableReadClear)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_READ_CLEAR_BIT, 1, enableReadClear));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取serdes prbs counter是否读清
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[out]         enableReadClear     0x0:不使能，0x1:使能
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_GetPRBSClearOnRead(uint32_t chip_id, xgphy_04_port_t port, uint16_t *enableReadClear)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_READ_CLEAR_BIT, 1, enableReadClear));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取serdes prbs是否处于lock状态
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[out]         prbsLocked          0x0:unlock，0x1:lock
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_GetPRBSLocked(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t *prbsLocked)
{
    uint16_t temp;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, XGPHY_04_PRBS_CONTROL, XGPHY_04_PRBS_LOCKED_BIT, 1, &temp));
    *prbsLocked = XGPHY_04_GET_BIT_AS_BOOL(temp);

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取serdes prbs counter计数
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0-3
 * @param[out]         txBitCount          发送的码流计数
 * @param[out]         rxBitCount          接收正确码流的计数
 * @param[out]         rxBitErrorCount     接收到的误码计数
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_GetPRBSCounts(uint32_t chip_id, xgphy_04_port_t port,
                               uint64_t *txBitCount, uint64_t *rxBitCount, uint64_t *rxBitErrorCount)
{
    uint16_t lowTxWord, lowRxWord, lowErrWord, midWord, hiWord;

    /* initialize values, in case of error return 0 */
    *txBitCount = *rxBitCount = *rxBitErrorCount = 0;

    /* must read low words first to latch the upper two words */

    /* read tx count lower/mid/upper */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_TXCTR1, &lowTxWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_TXCTR2, &midWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_TXCTR3, &hiWord));
    *txBitCount = lowTxWord + (((uint64_t)(midWord)) << 16) + (((uint64_t)(hiWord)) << 32);

    /* read rx count lower/mid/upper */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_RXCTR1, &lowRxWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_RXCTR2, &midWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_RXCTR3, &hiWord));
    *rxBitCount = lowRxWord + (((uint64_t)(midWord)) << 16) + (((uint64_t)(hiWord)) << 32);

    /* read err count lower/mid/upper */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_ERRCTR1, &lowErrWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_ERRCTR2, &midWord));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, XGPHY_04_PRBS_SYM_ERRCTR3, &hiWord));
    *rxBitErrorCount = lowErrWord + (((uint64_t)(midWord)) << 16) + (((uint64_t)(hiWord)) << 32);

    return XGPHY_04_ERR_OK;
}

/** @brief                                 prbs使用举例
 * @param[in]          chip_id             芯片编号
 * @param[in]          port0               测试端口号，4条serdes lane分别对应0-3
 * @param[in]          port1               测试的另一个端口号，4条serdes lane分别对应0-3
 * @return             XGPHY_04_xxx
 * @note               此配置只适用与XFI/5GR/2.5GX/SGMII/SXGMII/10GR模式
*/
int32_t xgphy_04_PRBSLockedTest_Sample(uint32_t chip_id, xgphy_04_port_t port0, xgphy_04_port_t port1)
{
    uint16_t        patternSelect = XGPHY_04_PRBS31;
    uint16_t        disableWaitForLock = 0x0; /* HW/SW reset value is also 0 */
    uint16_t        timeCount;
    xgphy_04_bool_t prbsLocked;
    uint64_t        txBitCount, rxBitCount, rxBitErrorCount;
    xgphy_04_bool_t prbsLocked1;
    uint64_t        txBitCount1, rxBitCount1, rxBitErrorCount1;

    /* Clear counter before start PRBS transmitter/receiver */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_PRBSCounterReset(chip_id, port0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_PRBSCounterReset(chip_id, port1));

    /* OR */
    /* Turn on the clear-on-read feature */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSClearOnRead(chip_id, port0, XGPHY_04_TRUE));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSClearOnRead(chip_id, port1, XGPHY_04_TRUE));

    /* Users can disable wait-for-lock by setting disableWaitForLock to 1 to */
    /* make PRBS error counter start counting immediately */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSWaitForLock(chip_id, port0, disableWaitForLock));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSWaitForLock(chip_id, port1, disableWaitForLock));

    /* port0 send PRBS to port1 while port1 send PRBS to port0 */
    /* Enable the receiver first before enabling the transmitter */
    /* to ensure all packet sent get received */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port0, XGPHY_04_TRUE, XGPHY_04_FALSE));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port1, XGPHY_04_TRUE, XGPHY_04_FALSE));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port0, XGPHY_04_TRUE, XGPHY_04_TRUE));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port1, XGPHY_04_TRUE, XGPHY_04_TRUE));

    /* Set PRBS Pattern */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSPattern(chip_id, port0, patternSelect));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSPattern(chip_id, port1, patternSelect));

    timeCount = 0;
    XGPHY_04_PRINT("Polling PRBS Locked bit...\n");
    do {
        timeCount++;
        XGPHY_04_DELAY_MS(1000); /* 1s is a example */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSLocked(chip_id, port0, &prbsLocked));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSLocked(chip_id, port1, &prbsLocked1));
    } while ((prbsLocked != XGPHY_04_TRUE || prbsLocked1 != XGPHY_04_TRUE) && timeCount < 1 * 2);

    if (prbsLocked != XGPHY_04_TRUE || prbsLocked1 != XGPHY_04_TRUE) {
        XGPHY_04_PRINT("PRBS wait-for-locked time out\n");
        return XGPHY_04_ERR_FAILED;
    }

    /* Stop PRBS transmitter and receiver */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port0, XGPHY_04_FALSE, XGPHY_04_FALSE));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPRBSEnableTxRx(chip_id, port1, XGPHY_04_FALSE, XGPHY_04_FALSE));

    /* Read-to-clear, the counters should have stop counting and after this read operation they should reset to 0*/
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSCounts(chip_id, port0, &txBitCount, &rxBitCount, &rxBitErrorCount));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSCounts(chip_id, port1, &txBitCount1, &rxBitCount1, &rxBitErrorCount1));

    /* Verify Clear-on-read: all counter should all reset to 0*/
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSCounts(chip_id, port0, &txBitCount, &rxBitCount, &rxBitErrorCount));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPRBSCounts(chip_id, port1, &txBitCount1, &rxBitCount1, &rxBitErrorCount1));

    if (txBitCount != 0 || rxBitCount != 0 || rxBitErrorCount != 0 || txBitCount1 != 0 || rxBitCount1 != 0 || rxBitErrorCount1 != 0) {
        XGPHY_04_PRINT("Counter is not cleared after read.\n");
        return XGPHY_04_ERR_FAILED;
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 配置serdes数据传输通路
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          path                传输通路
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_SetDataPath(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                    XGPHY_04_SERDES_DATAPATH path)
{
    xgphy04_mcesd_field_t digRxToTx = XGPHY_04_SERDES_DIG_RX2TX_LPBKEN;
    xgphy04_mcesd_field_t anaTxToRx = XGPHY_04_SERDES_ANA_TX2RX_LPBKEN;
    xgphy04_mcesd_field_t digTxToRx = XGPHY_04_SERDES_DIG_TX2RX_LPBKEN;
    xgphy04_mcesd_field_t dtxFloopEn = XGPHY_04_SERDES_DTX_FLOOP_EN;
    xgphy04_mcesd_field_t dtxFloopEnRing = XGPHY_04_SERDES_DTX_FLOOP_ENRING;
    xgphy04_mcesd_field_t rxFoffsetDisableLane = XGPHY_04_SERDES_RX_FOFFSET_DIS;
    xgphy04_mcesd_field_t dtxFoffsetSel = XGPHY_04_SERDES_DTX_FOFFSET;
    xgphy04_mcesd_field_t dtxFoffsetSelRing = XGPHY_04_SERDES_DTX_FOFFSET_RING;

    switch (path) {
        case XGPHY_04_SERDES_PATH_EXTERNAL:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &digRxToTx, 0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &anaTxToRx, 0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &digTxToRx, 0));
            break;
        case XGPHY_04_SERDES_PATH_FAR_END_LB:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &dtxFloopEn, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &dtxFloopEnRing, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &rxFoffsetDisableLane, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &dtxFoffsetSel, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &dtxFoffsetSelRing, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &digRxToTx, 1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &anaTxToRx, 0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &digTxToRx, 0));
            break;
        default:
            return XGPHY_04_ERR_FAILED; /* Unsupported parameter */
    }

    return XGPHY_04_ERR_OK;
}

/** @brief                                 配置serdes通路带宽
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          txWidth             发送方向的带宽
 * @param[in]          rxWidth             接收方向的带宽
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_SetDataBusWidth(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_DATABUS_WIDTH txWidth, XGPHY_04_SERDES_DATABUS_WIDTH rxWidth)
{
    xgphy04_mcesd_field_t txSelBits = XGPHY_04_SERDES_TX_SEL_BITS;
    xgphy04_mcesd_field_t rxSelBits = XGPHY_04_SERDES_RX_SEL_BITS;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txSelBits, txWidth));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &rxSelBits, rxWidth));

    return XGPHY_04_ERR_OK;
}

/** @brief                                 获取serdes通路带宽
 * @param[in]          chip_id             芯片编号
 * @param[in]          port                端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[out]         txWidth             发送方向的带宽
 * @param[out]         rxWidth             接收方向的带宽
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_GetDataBusWidth(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_DATABUS_WIDTH *txWidth, XGPHY_04_SERDES_DATABUS_WIDTH *rxWidth)
{
    xgphy04_mcesd_field_t txSelBits = XGPHY_04_SERDES_TX_SEL_BITS;
    xgphy04_mcesd_field_t rxSelBits = XGPHY_04_SERDES_RX_SEL_BITS;
    uint32_t              txData, rxData;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txSelBits, &txData));
    *txWidth = (XGPHY_04_SERDES_DATABUS_WIDTH)txData;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &rxSelBits, &rxData));
    *rxWidth = (XGPHY_04_SERDES_DATABUS_WIDTH)rxData;

    return XGPHY_04_ERR_OK;
}

/** @brief                                   配置serdes prbs pattern
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          txPattern             发送的pattern
 * @param[in]          rxPattern             接收的pattern
 * @param[in]          sataLongShort         -XGPHY_04_SERDES_SATA_SHORT, XGPHY_04_SERDES_SATA_LONG or XGPHY_04_SERDES_SATA_NOT_USED
 * @param[in]          sataInitialDisparity  -XGPHY_04_SERDES_DISPARITY_NEGATIVE, XGPHY_04_SERDES_DISPARITY_POSITIVE or XGPHY_04_SERDES_DISPARITY_NOT_USED
 * @param[in]          userPattern           自定义码型,20位16进制
 * @param[in]          userK                 64-bit自定义码型中的K码用于8bit/10bit编码
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_SetTxRxPattern(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                       XGPHY_04_SERDES_PATTERN *txPattern, XGPHY_04_SERDES_PATTERN *rxPattern,
                                       XGPHY_04_SERDES_SATA_LONGSHORT         sataLongShort,
                                       XGPHY_04_SERDES_SATA_INITIAL_DISPARITY sataInitialDisparity,
                                       const char *userPattern, uint8_t userK)
{
    xgphy04_mcesd_field_t         txPatternSel = XGPHY_04_SERDES_PT_TX_PATT_SEL;
    xgphy04_mcesd_field_t         rxPatternSel = XGPHY_04_SERDES_PT_RX_PATT_SEL;
    xgphy04_mcesd_field_t         prbsEnc = XGPHY_04_SERDES_PT_PRBS_ENC;
    xgphy04_mcesd_field_t         sataLong = XGPHY_04_SERDES_PT_SATA_LONG;
    xgphy04_mcesd_field_t         startRd = XGPHY_04_SERDES_PT_START_RD;
    xgphy04_mcesd_field_t         userPattern_79_48 = XGPHY_04_SERDES_PT_USER_PAT_7948;
    xgphy04_mcesd_field_t         userPattern_47_16 = XGPHY_04_SERDES_PT_USER_PAT_4716;
    xgphy04_mcesd_field_t         userPattern_15_0 = XGPHY_04_SERDES_PT_USER_PAT_1500;
    xgphy04_mcesd_field_t         userKChar = XGPHY_04_SERDES_PT_USER_K_CHAR;
    XGPHY_04_SERDES_DATABUS_WIDTH txWidth;
    XGPHY_04_SERDES_DATABUS_WIDTH rxWidth;
    uint8_t                       u8Pattern[10];

    if (txPattern->pattern == XGPHY_04_PAT_USER) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txPatternSel, (txPattern->enc8B10B == XGPHY_04_SERDES_ENC_8B10B_DISABLE) ? 1 : 2));
    } else {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &txPatternSel, txPattern->pattern));
    }

    if (rxPattern->pattern == XGPHY_04_PAT_USER) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &rxPatternSel, (rxPattern->enc8B10B == XGPHY_04_SERDES_ENC_8B10B_DISABLE) ? 1 : 2));
    } else {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &rxPatternSel, rxPattern->pattern));
    }

    if (((txPattern->pattern >= XGPHY_04_PAT_PRBS7) && (txPattern->pattern <= XGPHY_04_PAT_PRBS32))
        || ((rxPattern->pattern >= XGPHY_04_PAT_PRBS7) && (rxPattern->pattern <= XGPHY_04_PAT_PRBS32))) {
        if ((txPattern->enc8B10B == XGPHY_04_SERDES_ENC_8B10B_ENABLE)
            || (rxPattern->enc8B10B == XGPHY_04_SERDES_ENC_8B10B_ENABLE)) {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &prbsEnc, 1));
        } else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &prbsEnc, 0));
    }

    if ((sataLongShort == XGPHY_04_SERDES_SATA_LONG) || (sataLongShort == XGPHY_04_SERDES_SATA_SHORT))
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &sataLong, sataLongShort));

    if ((sataInitialDisparity == XGPHY_04_SERDES_DISPARITY_NEGATIVE)
        || (sataInitialDisparity == XGPHY_04_SERDES_DISPARITY_POSITIVE))
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &startRd, sataInitialDisparity));

    if (strlen(userPattern) > 0) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_PatternStringToU8Array(userPattern, u8Pattern));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &userPattern_79_48, XGPHY_04_MAKEU32FROMU8(u8Pattern[0], u8Pattern[1], u8Pattern[2], u8Pattern[3])));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &userPattern_47_16, XGPHY_04_MAKEU32FROMU8(u8Pattern[4], u8Pattern[5], u8Pattern[6], u8Pattern[7])));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &userPattern_15_0, XGPHY_04_MAKEU16FROMU8(u8Pattern[8], u8Pattern[9])));
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &userKChar, userK));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_GetDataBusWidth(chip_id, port, lane, &txWidth, &rxWidth));
    if ((XGPHY_04_PAT_JITTER_8T == txPattern->pattern) || (XGPHY_04_PAT_JITTER_4T == txPattern->pattern))
        txWidth = XGPHY_04_SERDES_DATABUS_32BIT;
    else if ((XGPHY_04_PAT_JITTER_10T == txPattern->pattern) || (XGPHY_04_PAT_JITTER_5T == txPattern->pattern))
        txWidth = XGPHY_04_SERDES_DATABUS_40BIT;

    if ((XGPHY_04_PAT_JITTER_8T == rxPattern->pattern) || (XGPHY_04_PAT_JITTER_4T == rxPattern->pattern))
        rxWidth = XGPHY_04_SERDES_DATABUS_32BIT;
    else if ((XGPHY_04_PAT_JITTER_10T == rxPattern->pattern) || (XGPHY_04_PAT_JITTER_5T == rxPattern->pattern))
        rxWidth = XGPHY_04_SERDES_DATABUS_40BIT;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_SetDataBusWidth(chip_id, port, lane, txWidth, rxWidth));

    return XGPHY_04_ERR_OK;
}

/** @brief                                   获取配置的serdes prbs pattern
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[out]         txPattern             发送的pattern
 * @param[out]         rxPattern             接收的pattern
 * @param[out]         sataLongShort         -XGPHY_04_SERDES_SATA_SHORT, XGPHY_04_SERDES_SATA_LONG or XGPHY_04_SERDES_SATA_NOT_USED
 * @param[out]         sataInitialDisparity  -XGPHY_04_SERDES_DISPARITY_NEGATIVE, XGPHY_04_SERDES_DISPARITY_POSITIVE or XGPHY_04_SERDES_DISPARITY_NOT_USED
 * @param[out]         userPattern           自定义码型,20位16进制
 * @param[out]         userK                 64-bit自定义码型中的K码用于8bit/10bit编码
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_GetTxRxPattern(
    uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
    XGPHY_04_SERDES_PATTERN                *txPattern,
    XGPHY_04_SERDES_PATTERN                *rxPattern,
    XGPHY_04_SERDES_SATA_LONGSHORT         *sataLongShort,
    XGPHY_04_SERDES_SATA_INITIAL_DISPARITY *sataInitialDisparity,
    char                                   *userPattern,
    uint8_t                                *userK)
{
    xgphy04_mcesd_field_t txPatternSel = XGPHY_04_SERDES_PT_TX_PATT_SEL;
    xgphy04_mcesd_field_t rxPatternSel = XGPHY_04_SERDES_PT_RX_PATT_SEL;
    xgphy04_mcesd_field_t prbsEnc = XGPHY_04_SERDES_PT_PRBS_ENC;
    xgphy04_mcesd_field_t sataLong = XGPHY_04_SERDES_PT_SATA_LONG;
    xgphy04_mcesd_field_t startRd = XGPHY_04_SERDES_PT_START_RD;
    xgphy04_mcesd_field_t userKChar = XGPHY_04_SERDES_PT_USER_K_CHAR;
    xgphy04_mcesd_field_t userPatternFieldArray[] = {XGPHY_04_SERDES_PT_USER_PAT_7948, XGPHY_04_SERDES_PT_USER_PAT_4716, XGPHY_04_SERDES_PT_USER_PAT_1500};
    int32_t               userPatternFieldArrayCount = sizeof(userPatternFieldArray) / sizeof(xgphy04_mcesd_field_t);
    int32_t               i;
    uint32_t              txPatternSelData, rxPatternSelData, prbsEncData, sataLongData, startRdData, userPatternData, userKData;
    uint8_t               u8Pattern[10];
    xgphy04_mcesd_field_t userPatternField;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &txPatternSel, &txPatternSelData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &rxPatternSel, &rxPatternSelData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &prbsEnc, &prbsEncData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &sataLong, &sataLongData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &startRd, &startRdData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &userKChar, &userKData));

    if ((txPatternSelData == 1) || (txPatternSelData == 2)) {
        txPattern->pattern = XGPHY_04_PAT_USER;
        txPattern->enc8B10B = (txPatternSelData == 1) ? XGPHY_04_SERDES_ENC_8B10B_DISABLE : XGPHY_04_SERDES_ENC_8B10B_ENABLE;
    } else {
        txPattern->pattern = (XGPHY_04_PATTERN)txPatternSelData;

        if (txPattern->pattern > XGPHY_04_PAT_SATA_LTDP)
            txPattern->enc8B10B = XGPHY_04_SERDES_ENC_8B10B_ENABLE;
        else if ((txPattern->pattern >= XGPHY_04_PAT_PRBS7) && (txPattern->pattern <= XGPHY_04_PAT_PRBS32))
            txPattern->enc8B10B = (prbsEncData == 0) ? XGPHY_04_SERDES_ENC_8B10B_DISABLE : XGPHY_04_SERDES_ENC_8B10B_ENABLE;
        else
            txPattern->enc8B10B = XGPHY_04_SERDES_ENC_8B10B_DISABLE;
    }

    if ((rxPatternSelData == 1) || (rxPatternSelData == 2)) {
        rxPattern->pattern = XGPHY_04_PAT_USER;
        rxPattern->enc8B10B = (rxPatternSelData == 1) ? XGPHY_04_SERDES_ENC_8B10B_DISABLE : XGPHY_04_SERDES_ENC_8B10B_ENABLE;
    } else {
        rxPattern->pattern = (XGPHY_04_PATTERN)rxPatternSelData;

        if (rxPattern->pattern > XGPHY_04_PAT_SATA_LTDP)
            rxPattern->enc8B10B = XGPHY_04_SERDES_ENC_8B10B_ENABLE;
        else if ((rxPattern->pattern >= XGPHY_04_PAT_PRBS7) && (rxPattern->pattern <= XGPHY_04_PAT_PRBS32))
            rxPattern->enc8B10B = (prbsEncData == 0) ? XGPHY_04_SERDES_ENC_8B10B_DISABLE : XGPHY_04_SERDES_ENC_8B10B_ENABLE;
        else
            rxPattern->enc8B10B = XGPHY_04_SERDES_ENC_8B10B_DISABLE;
    }

    *sataLongShort = (XGPHY_04_SERDES_SATA_LONGSHORT)sataLongData;
    *sataInitialDisparity = (XGPHY_04_SERDES_SATA_INITIAL_DISPARITY)startRdData;

    for (i = 0; i < userPatternFieldArrayCount; i++) {
        userPatternField = userPatternFieldArray[i];
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane,
                                                              &userPatternField, &userPatternData));
        if (i != userPatternFieldArrayCount - 1) {
            u8Pattern[i * 4 + 0] = (uint8_t)(userPatternData >> 24);
            u8Pattern[i * 4 + 1] = (uint8_t)((userPatternData >> 16) & 0xFF);
            u8Pattern[i * 4 + 2] = (uint8_t)((userPatternData >> 8) & 0xFF);
            u8Pattern[i * 4 + 3] = (uint8_t)(userPatternData & 0xFF);
        } else {
            u8Pattern[i * 4 + 0] = (int8_t)(userPatternData >> 8);
            u8Pattern[i * 4 + 1] = (int8_t)(userPatternData & 0xFF);
        }
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GenerateStringFromU8Array(u8Pattern, userPattern));

    *userK = (uint8_t)(userKData & 0xFF);

    return XGPHY_04_ERR_OK;
}

/** @brief                                   配置开始serdes prbs测试
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_StartPhyTest(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane)
{
    xgphy04_mcesd_field_t ptEn = XGPHY_04_SERDES_PT_EN;
    xgphy04_mcesd_field_t ptEnMode = XGPHY_04_SERDES_PT_EN_MODE;
    xgphy04_mcesd_field_t ptPhyReadyForce = XGPHY_04_SERDES_PT_PHYREADYFORCE;
    xgphy04_mcesd_field_t ptRst = XGPHY_04_SERDES_PT_RST;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptEn, 0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptPhyReadyForce, 0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptEnMode, 2));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptEn, 1));

    /* Reset PHY Test */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptRst, 0));
    XGPHY_04_DELAY_MS(1);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptRst, 1));
    XGPHY_04_DELAY_MS(1);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptRst, 0));

    /* Wait 10 ms for CDR to lock... */
    XGPHY_04_DELAY_MS(10);

    /* ...before starting pattern checker */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptPhyReadyForce, 1));
    return XGPHY_04_ERR_OK;
}

/** @brief                                   配置停止serdes prbs测试
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_StopPhyTest(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane)
{
    xgphy04_mcesd_field_t ptEn = XGPHY_04_SERDES_PT_EN;
    xgphy04_mcesd_field_t ptPhyReadyForce = XGPHY_04_SERDES_PT_PHYREADYFORCE;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptPhyReadyForce, 0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptEn, 0));

    return XGPHY_04_ERR_OK;
}

/** @brief                                   执行rx、tx训练
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[in]          type                  训练类型
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_ExecuteTraining(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        XGPHY_04_SERDES_TRAINING type)
{
    uint32_t failed;

    if (type == XGPHY_04_SERDES_TRAINING_TRX) {
        switch (lane) {
            case 0:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE0, 0));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE0, 1));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_poll(chip_id, port, XGPHY_04_PIN_TX_TRAIN_COMPLETE0, 1, 5000));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_TX_TRAIN_FAILED0, &failed));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE0, 0));
                break;
            case 1:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE1, 0));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE1, 1));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_poll(chip_id, port, XGPHY_04_PIN_TX_TRAIN_COMPLETE1, 1, 5000));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_TX_TRAIN_FAILED1, &failed));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_TX_TRAIN_ENABLE1, 0));
                break;
            default:
                return XGPHY_04_ERR_FAILED; /* Invalid lane */
        }
    } else {
        switch (lane) {
            case 0:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE0, 0));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE0, 1));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_poll(chip_id, port, XGPHY_04_PIN_RX_TRAIN_COMPLETE0, 1, 5000));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_RX_TRAIN_FAILED0, &failed));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE0, 0));
                break;
            case 1:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE1, 0));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE1, 1));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_poll(chip_id, port, XGPHY_04_PIN_RX_TRAIN_COMPLETE1, 1, 5000));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_get(chip_id, port, XGPHY_04_PIN_RX_TRAIN_FAILED1, &failed));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_pin_cfg_set(chip_id, port, XGPHY_04_PIN_RX_TRAIN_ENABLE1, 0));
                break;
            default:
                return XGPHY_04_ERR_FAILED; /* Invalid lane */
        }
    }

    return (failed == 0) ? XGPHY_04_ERR_OK : XGPHY_04_ERR_FAILED;
}

/** @brief                                   清除serdes prbs counter
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_ResetComparatorStats(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane)
{
    xgphy04_mcesd_field_t ptCntRst = XGPHY_04_SERDES_PT_CNT_RST;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptCntRst, 0));
    XGPHY_04_DELAY_MS(1);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptCntRst, 1));
    XGPHY_04_DELAY_MS(1);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &ptCntRst, 0));

    return XGPHY_04_ERR_OK;
}

/** @brief                                   获取serdes prbs counter
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane                  serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[out]         statistics            counter
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_GetComparatorStats(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                           XGPHY_04_SERDES_PATTERN_STATISTICS *statistics)
{
    xgphy04_mcesd_field_t         ptPass = XGPHY_04_SERDES_PT_PASS;
    xgphy04_mcesd_field_t         ptLock = XGPHY_04_SERDES_PT_LOCK;
    xgphy04_mcesd_field_t         ptCnt_47_16 = XGPHY_04_SERDES_PT_CNT_47_16;
    xgphy04_mcesd_field_t         ptCnt_15_0 = XGPHY_04_SERDES_PT_CNT_15_0;
    xgphy04_mcesd_field_t         errCnt = XGPHY_04_SERDES_PT_ERR_CNT;
    uint32_t                      passData, lockData, ErrData, data_47_16, data_15_0;
    XGPHY_04_SERDES_DATABUS_WIDTH txWidth;
    XGPHY_04_SERDES_DATABUS_WIDTH rxWidth;
    uint64_t                      frames;

    if (statistics == NULL)
        return XGPHY_04_ERR_FAILED;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &ptPass, &passData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &ptLock, &lockData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &ptCnt_47_16, &data_47_16));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &ptCnt_15_0, &data_15_0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &errCnt, &ErrData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_GetDataBusWidth(chip_id, port, lane, &txWidth, &rxWidth));

    frames = ((uint64_t)data_47_16 << 16) + data_15_0;

    statistics->totalBits = frames * ((rxWidth == XGPHY_04_SERDES_DATABUS_32BIT) ? 32 : 40);
    statistics->totalErrorBits = ErrData;
    statistics->pass = (passData == 0) ? XGPHY_04_FALSE : XGPHY_04_TRUE;
    statistics->lock = (lockData == 0) ? XGPHY_04_FALSE : XGPHY_04_TRUE;

    return XGPHY_04_ERR_OK;
}

/** @brief                                   prbs使用举例
 * @param[in]          chip_id               芯片编号
 * @param[in]          port0                 测试端口号0，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane0                 serdes lane0，4条serdes lane分别对应0,1,0,1
 * @param[in]          port1                 测试端口号1，4条serdes lane分别对应0,0,2,2
 * @param[in]          lane1                 serdes lane1，4条serdes lane分别对应0,1,0,1
 * @return             XGPHY_04_xxx
 * @note
*/
int32_t xgphy_04_serdes_Sample(uint32_t chip_id, xgphy_04_port_t port0, uint8_t lane0,
                               xgphy_04_port_t port1, uint8_t lane1)
{
    XGPHY_04_SERDES_PATTERN            txPattern, rxPattern;
    XGPHY_04_SERDES_PATTERN_STATISTICS stats0, stats1;

    /* Even ports set even lanes, odd ports set odd lanes */
    lane0 = (port0 % 2);
    lane1 = (port1 % 2);

    /* PRBS Init - freeze PCS */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port0, 4, 0xF08D, 0x0016));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port1, 4, 0xF08D, 0x0016));

    /* Set path, configure TX and RX pattern to PRBS31, start PHY Test: Pattern Generator and Pattern Comparator */
    txPattern.pattern = XGPHY_04_PAT_PRBS31;
    txPattern.enc8B10B = XGPHY_04_SERDES_ENC_8B10B_DISABLE;
    rxPattern.pattern = XGPHY_04_PAT_PRBS31;
    rxPattern.enc8B10B = XGPHY_04_SERDES_ENC_8B10B_DISABLE;

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_SetDataPath(chip_id, port0, lane0, XGPHY_04_SERDES_PATH_EXTERNAL));
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_SetTxRxPattern(chip_id, port0, lane0, &txPattern, &rxPattern, XGPHY_04_SERDES_SATA_NOT_USED, XGPHY_04_SERDES_DISPARITY_NOT_USED, "", XGPHY_04_PAT_USER));
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_StartPhyTest(chip_id, port0, lane0));

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_SetDataPath(chip_id, port1, lane1, XGPHY_04_SERDES_PATH_EXTERNAL));
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_SetTxRxPattern(chip_id, port1, lane1, &txPattern, &rxPattern, XGPHY_04_SERDES_SATA_NOT_USED, XGPHY_04_SERDES_DISPARITY_NOT_USED, "", XGPHY_04_PAT_USER));
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_StartPhyTest(chip_id, port1, lane1));

    /* Initiate Training */
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_ExecuteTraining(chip_id, port0, lane0, XGPHY_04_SERDES_TRAINING_RX));

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_ExecuteTraining(chip_id, port1, lane1, XGPHY_04_SERDES_TRAINING_RX));

    XGPHY_04_DELAY_MS(1000);

    /* Clear Comparator stats */
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_ResetComparatorStats(chip_id, port0, lane0));

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_ResetComparatorStats(chip_id, port1, lane1));

    /* Wait 2 seconds to accumulate statistics */
    XGPHY_04_DELAY_MS(2000);

    /* Retrieve statistics */
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_GetComparatorStats(chip_id, port0, lane0, &stats0));

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_GetComparatorStats(chip_id, port1, lane1, &stats1));

    /* Stop PHY Test */
    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_StopPhyTest(chip_id, port0, lane0));

    XGPHY_04_E_IF_ERROR_RETURN((int32_t)xgphy_04_serdes_StopPhyTest(chip_id, port1, lane1));

    /* Software Reset to recover link from PHY Test */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_CunitSwReset(chip_id, port0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_CunitSwReset(chip_id, port1));

    /* Check statistics */
    if (((stats0.totalBits != 0) && (stats0.totalErrorBits == 0) && (stats1.totalBits != 0) && (stats1.totalErrorBits == 0)) && ((stats0.pass == XGPHY_04_TRUE) && (stats0.lock == XGPHY_04_TRUE) && (stats1.pass == XGPHY_04_TRUE) && (stats1.lock == XGPHY_04_TRUE))) {
        XGPHY_04_PRINT("1st Port Comparator Statistics: Total Bits: %llu, Total Errors: %llu, Pass: %s, Locked: %s\n", (unsigned long long)stats0.totalBits,
                       (unsigned long long)stats0.totalErrorBits, (stats0.pass == XGPHY_04_TRUE) ? "TRUE" : "FALSE", (stats1.lock == XGPHY_04_TRUE) ? "TRUE" : "FALSE");

        XGPHY_04_PRINT("2nd Port Comparator Statistics: Total Bits: %llu, Total Errors: %llu, Pass: %s, Locked: %s\n", (unsigned long long)stats1.totalBits,
                       (unsigned long long)stats1.totalErrorBits, (stats1.pass == XGPHY_04_TRUE) ? "TRUE" : "FALSE", (stats1.lock == XGPHY_04_TRUE) ? "TRUE" : "FALSE");

        return XGPHY_04_ERR_OK;
    } else {
        XGPHY_04_PRINT("Error occurred during mtdSerdesSample28X2PRBS Test.\n");
        XGPHY_04_PRINT("1st Port Comparator Statistics: Total Bits: %llu, Total Errors: %llu, Pass: %s, Locked: %s\n", (unsigned long long)stats0.totalBits,
                       (unsigned long long)stats0.totalErrorBits, (stats0.pass == XGPHY_04_TRUE) ? "TRUE" : "FALSE", (stats1.lock == XGPHY_04_TRUE) ? "TRUE" : "FALSE");

        XGPHY_04_PRINT("2nd Port Comparator Statistics: Total Bits: %llu, Total Errors: %llu, Pass: %s, Locked: %s\n", (unsigned long long)stats1.totalBits,
                       (unsigned long long)stats1.totalErrorBits, (stats1.pass == XGPHY_04_TRUE) ? "TRUE" : "FALSE", (stats1.lock == XGPHY_04_TRUE) ? "TRUE" : "FALSE");
        return XGPHY_04_ERR_FAILED;
    }
}

static int32_t _xgphy_04_serdes_poll_field(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                           xgphy04_mcesd_field_t *fieldPtr, uint32_t value, uint32_t timeout_ms)
{
    uint32_t i;
    uint32_t data;

    for (i = 0; i < timeout_ms; i++) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, fieldPtr, &data));
        if (data == value)
            return XGPHY_04_ERR_OK;

        XGPHY_04_DELAY_MS(1);
    }

    return XGPHY_04_ERR_FAILED;
}

static int32_t _xgphy_04_EOM_init(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane)
{
    xgphy04_mcesd_field_t esmPathSel = XGPHY_04_ESM_PATH_SEL;
    xgphy04_mcesd_field_t esmDfeAdaptSplrEn = XGPHY_04_ESM_DFE_SPLR_EN;
    xgphy04_mcesd_field_t esmEn = XGPHY_04_ESM_EN;
    xgphy04_mcesd_field_t eomReady = XGPHY_04_EOM_READY;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmPathSel, 1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmDfeAdaptSplrEn, 0xC));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmEn, 1));
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_poll_field(chip_id, port, lane, &eomReady, 1, 3000));

    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_EOM_meas_point(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane,
                                        int32_t phase, uint8_t voltage, XGPHY_04_EOM_DATA *measurement)
{
    xgphy04_mcesd_field_t esmPhase = XGPHY_04_ESM_PHASE;
    xgphy04_mcesd_field_t esmVoltage = XGPHY_04_ESM_VOLTAGE;
    xgphy04_mcesd_field_t eomDfeCall = XGPHY_04_DFE_CALL;
    xgphy04_mcesd_field_t eomVldCntPE = XGPHY_04_EOM_VLD_CNT_P_E;
    xgphy04_mcesd_field_t eomVldCntPO = XGPHY_04_EOM_VLD_CNT_P_O;
    xgphy04_mcesd_field_t eomVldCntNE = XGPHY_04_EOM_VLD_CNT_N_E;
    xgphy04_mcesd_field_t eomVldCntNO = XGPHY_04_EOM_VLD_CNT_N_O;
    xgphy04_mcesd_field_t eomErrCntPE = XGPHY_04_EOM_ERR_CNT_P_E;
    xgphy04_mcesd_field_t eomErrCntPO = XGPHY_04_EOM_ERR_CNT_P_O;
    xgphy04_mcesd_field_t eomErrCntNE = XGPHY_04_EOM_ERR_CNT_N_E;
    xgphy04_mcesd_field_t eomErrCntNO = XGPHY_04_EOM_ERR_CNT_N_O;
    uint32_t              vldCntPEData, vldCntPOData, vldCntNEData, vldCntNOData;
    uint32_t              errCntPEData, errCntPOData, errCntNEData, errCntNOData;

    if (measurement == NULL)
        return XGPHY_04_ERR_FAILED;

    /* Set Phase & Voltage */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmPhase, phase));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmVoltage, voltage));

    /* Call DFE to collect statistics */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &eomDfeCall, 1));
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_serdes_poll_field(chip_id, port, lane, &eomDfeCall, 0, 2000));

    /* Retrieve valid counts */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomVldCntPE, &vldCntPEData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomVldCntPO, &vldCntPOData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomVldCntNE, &vldCntNEData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomVldCntNO, &vldCntNOData));

    /* Retrieve error counts */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomErrCntPE, &errCntPEData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomErrCntPO, &errCntPOData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomErrCntNE, &errCntNEData));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_read_field(chip_id, port, lane, &eomErrCntNO, &errCntNOData));

    /* Update data structure */
    measurement->phase = phase;
    measurement->voltage = voltage;
    measurement->upperBitCount = vldCntPEData + vldCntPOData;
    measurement->upperBitErrorCount = errCntPEData + errCntPOData;
    measurement->lowerBitCount = vldCntNEData + vldCntNOData;
    measurement->lowerBitErrorCount = errCntNEData + errCntNOData;

    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_EOM_finalize(uint32_t chip_id, xgphy_04_port_t port, uint8_t lane)
{
    xgphy04_mcesd_field_t esmEn = XGPHY_04_ESM_EN;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_serdes_write_field(chip_id, port, lane, &esmEn, 0));

    return XGPHY_04_ERR_OK;
}

/** @brief                                   获取serdes眼图
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          serdesLane            serdes lane，4条serdes lane分别对应0,1,0,1
 * @param[out]         pEyeRawData           获取的眼图数据
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_eye_raw_data(uint32_t chip_id, xgphy_04_port_t port, uint8_t serdesLane, XGPHY_04_EYE_RAW *pEyeRawData)
{
    int16_t           voltage;
    int32_t           phase;
    int16_t           startPt, tmp, offset = 10;
    int16_t           phaseIdx, voltIdx;
    int16_t           leftPhase, rightPhase, maxVoltageStep;
    XGPHY_04_EOM_DATA eomData;

    if (!pEyeRawData) {
        XGPHY_04_PRINT("pEyeRawData point is NULL.\n");
        return XGPHY_04_ERR_FAILED;
    }

    maxVoltageStep = XGPHY_04_EYE_MAX_VOLT_STEPS;
    leftPhase = XGPHY_04_EYE_MAX_PHASE_LEVEL;
    rightPhase = -(XGPHY_04_EYE_MAX_PHASE_LEVEL);

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_EOM_init(chip_id, port, serdesLane));

    phaseIdx = 0; /* initialized the array */
    for (phase = leftPhase; phase >= rightPhase; phase--) {
        voltIdx = 0;
        for (voltage = maxVoltageStep; voltage >= -maxVoltageStep; voltage--) {
            pEyeRawData->eyeRawData[phaseIdx][voltIdx] = -1;
            voltIdx++;
        }
        phaseIdx++;
    }

    /* decreasing phase moves to the right */
    startPt = 0;
    phaseIdx = 0;
    voltage = 0;
    for (phase = leftPhase; phase >= rightPhase; phase--) {
        voltage = ((startPt + offset) > maxVoltageStep) ? maxVoltageStep : (startPt + offset); /* voltage, eye height not centered */
        while (voltage >= 0) {
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_EOM_meas_point(chip_id, port, serdesLane, phase, (uint8_t)voltage, &eomData));

            pEyeRawData->eyeRawData[phaseIdx][maxVoltageStep - voltage] = eomData.upperBitErrorCount;
            pEyeRawData->eyeRawData[phaseIdx][maxVoltageStep + voltage] = eomData.lowerBitErrorCount;

            if ((eomData.upperBitErrorCount == 0) && (eomData.lowerBitErrorCount == 0)) {
                startPt = voltage;
                break;
            }
            voltage--;
        }

        /* patch zeros in between */
        if (voltage > 0) {
            for (tmp = voltage - 1; tmp >= 0; tmp--) {
                pEyeRawData->eyeRawData[phaseIdx][maxVoltageStep - tmp] = 0;
                pEyeRawData->eyeRawData[phaseIdx][maxVoltageStep + tmp] = 0;
            }
        }
        phaseIdx++;
    }

    /* fill untouched outer area with maxBit (error) */
    for (voltIdx = maxVoltageStep * 2; voltIdx >= 0; voltIdx--) {
        for (phaseIdx = 0; phaseIdx < leftPhase - rightPhase + 1; phaseIdx++) {
            if (pEyeRawData->eyeRawData[phaseIdx][voltIdx] == -1)
                pEyeRawData->eyeRawData[phaseIdx][voltIdx] = 0xFFFFFF;
        }
    }

    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_EOM_finalize(chip_id, port, serdesLane));

    return XGPHY_04_ERR_OK;
}

/** @brief                                   打印serdes眼图数据
 * @param[in]          pEyeRawData           serdes眼图数据
 * @param[out]         eyeWidth              眼宽
 * @param[out]         eyeHeight             眼高
 * @param[out]         eyeArea               采样数
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_eye_plot_ptats(XGPHY_04_EYE_RAW *pEyeRawData, uint16_t *eyeWidth, uint16_t *eyeHeight, uint16_t *eyeArea)
{
    uint16_t phaseIndex, voltageIndex;
    uint16_t phaseInterval, timeUnit;

    if (!pEyeRawData) {
        XGPHY_04_PRINT("xgphy_04_eye_plot_ptats: pEyeRawData point is NULL.\n");
        return XGPHY_04_ERR_FAILED;
    }

    phaseInterval = (XGPHY_04_EYE_MAX_PHASE_LEVEL * 2) + 1;
    timeUnit = (XGPHY_04_EYE_MAX_VOLT_STEPS * 2) + 1;

    *eyeArea = *eyeWidth = *eyeHeight = 0;

    for (voltageIndex = 0; voltageIndex < timeUnit; voltageIndex++) /* through all amplitudes */
    {
        for (phaseIndex = 0; phaseIndex < phaseInterval; phaseIndex++) /* through all phases */
        {
            if (phaseIndex + 1 >= phaseInterval) {
                XGPHY_04_PRINT("\n");
            } else if (voltageIndex == XGPHY_04_EYE_MAX_VOLT_STEPS + 1) {
                XGPHY_04_PRINT("-");
                if (pEyeRawData->eyeRawData[phaseIndex][voltageIndex] == 0) {
                    (*eyeWidth)++;
                    (*eyeArea)++;
                }
            } else if (phaseIndex == XGPHY_04_EYE_MAX_PHASE_LEVEL + 1) {
                XGPHY_04_PRINT("|");
                if (pEyeRawData->eyeRawData[phaseIndex][voltageIndex] == 0) {
                    (*eyeHeight)++;
                    (*eyeArea)++;
                }
            } else if (pEyeRawData->eyeRawData[phaseIndex][voltageIndex] == 0) {
                XGPHY_04_PRINT(" ");
                (*eyeArea)++;
            } else if (pEyeRawData->eyeRawData[phaseIndex][voltageIndex] < 1000) {
                XGPHY_04_PRINT(".");
            } else {
                XGPHY_04_PRINT("X");
            }
        }
    }

    XGPHY_04_PRINT("xgphy_04_eye_plot_ptats: eyeWidth:%d  eyeHeight:%d eyeArea:%d\n",
                   *eyeWidth, *eyeHeight, *eyeArea);

    return XGPHY_04_ERR_OK;
}

/** @brief                                   获取serdes眼图样例
 * @param[in]          chip_id               芯片编号
 * @param[in]          port                  端口号，4条serdes lane分别对应0,0,2,2
 * @param[in]          serdesLane            serdes lane，4条serdes lane分别对应0,1,0,1
 * @return             XGPHY_04_xxx
 * @note
 */
int32_t xgphy_04_eye_stats_sample(uint32_t chip_id, xgphy_04_port_t port, uint8_t serdesLane)
{
    int32_t           ret = 0;
    XGPHY_04_EYE_RAW *eyeRawData;
    uint16_t          eyeWidth;
    uint16_t          eyeHeight;
    uint16_t          eyeArea;

    eyeRawData = malloc(sizeof(XGPHY_04_EYE_RAW));
    if (eyeRawData == NULL) {
        XGPHY_04_PRINT("malloc fail.\n");
        return 1;
    }

    memset(eyeRawData, 0, sizeof(XGPHY_04_EYE_RAW));

    ret = xgphy_04_eye_raw_data(chip_id, port, serdesLane, eyeRawData);
    if (ret != 0) {
        goto err;
    }

    ret = xgphy_04_eye_plot_ptats(eyeRawData, &eyeWidth, &eyeHeight, &eyeArea);
    if (ret != 0) {
        goto err;
    }

err:
    free(eyeRawData);
    return ret;
}
