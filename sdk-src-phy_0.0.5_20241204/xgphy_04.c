#include "xgphy_04.h"

uint32_t xgphy_04_pkt_gen_flag[XGPHY_04_MAX_PORT] = {0};

/* 全局 MDIO 访问函数指针，由 xgphy_04_mdio_interface_load() 初始化。 */
xgphy_04_mdio_t mdio_read_write;

/* Linux / 通用环境下的默认 MDIO 空实现，保证链接通过。
 * 实际项目中请在此处接入真实的 MDIO 访问函数（如通过驱动 ioctl、/dev/mdio 等）。 */
static int32_t xgphy_04_default_mdio_read_c45(uint32_t chip_id, uint8_t phy, uint8_t dev, uint16_t *val)
{
    (void)chip_id;
    (void)phy;
    (void)dev;
    if (val)
        *val = 0;
    return XGPHY_04_ERR_REGISTER_ACCESS;
}

static int32_t xgphy_04_default_mdio_write_c45(uint32_t chip_id, uint8_t phy, uint8_t dev, uint16_t val)
{
    (void)chip_id;
    (void)phy;
    (void)dev;
    (void)val;
    return XGPHY_04_ERR_REGISTER_ACCESS;
}

static int32_t xgphy_04_default_mdio_read_c22(uint32_t chip_id, uint8_t phy, uint8_t reg, uint16_t *val)
{
    (void)chip_id;
    (void)phy;
    (void)reg;
    if (val)
        *val = 0;
    return XGPHY_04_ERR_REGISTER_ACCESS;
}

static int32_t xgphy_04_default_mdio_write_c22(uint32_t chip_id, uint8_t phy, uint8_t reg, uint16_t val)
{
    (void)chip_id;
    (void)phy;
    (void)reg;
    (void)val;
    return XGPHY_04_ERR_REGISTER_ACCESS;
}

void xgphy_04_mdio_interface_load()
{
    mdio_read_write.mdio_read_c22  = xgphy_04_default_mdio_read_c22;
    mdio_read_write.mdio_write_c22 = xgphy_04_default_mdio_write_c22;
    mdio_read_write.mdio_read_c45  = xgphy_04_default_mdio_read_c45;
    mdio_read_write.mdio_write_c45 = xgphy_04_default_mdio_write_c45;
}

static void _xgphy_04_GetRegFieldFromWord(uint16_t regData, uint8_t fieldOffset, uint8_t fieldLength, uint16_t *data)
{
    uint16_t mask;
    
    XGPHY_04_CALC_MASK(fieldOffset, fieldLength, mask);
    
    *data = (regData & mask) >> fieldOffset;
}

static void _xgphy_04_SetRegFieldFromWord(uint16_t regData, uint16_t bitFieldData, uint8_t fieldOffset, 
    uint8_t fieldLength, uint16_t *data)
{
    uint16_t mask;
    
    XGPHY_04_CALC_MASK(fieldOffset, fieldLength, mask);
    
    regData &= ~mask;
    regData |= ((bitFieldData << fieldOffset) & mask);
    
    *data = regData;
}

static void _xgphy_04_SetRegFieldToWord(uint16_t regData, uint16_t bitFieldData, uint8_t fieldOffset, uint8_t fieldLength, 
    uint16_t *data)
{
    uint16_t mask;            /* Bits mask to be read */
    
    XGPHY_04_CALC_MASK(fieldOffset, fieldLength, mask);
    
    /* Set the desired bits to 0.                       */
    regData &= ~mask;
    /* Set the given data into the above reset bits.    */
    regData |= ((bitFieldData << fieldOffset) & mask);
    
    *data = regData;
}

static void _xgphy_04_GetU16fromBuf(uint16_t *num, uint8_t *buf)
{
    unsigned counter;
    
    for(*num = 0, counter = 0; counter < 2; counter++)
    {
        *num += (((uint16_t)(buf[counter]))<<(counter*8));
    }   
}

static void _xgphy_04_GetU32fromBuf(uint32_t *num, uint8_t *buf)
{
    unsigned counter;
    
    for(*num = 0, counter = 0; counter < 4; counter++)
    {
        *num += (((uint32_t)(buf[counter]))<<(counter*8));
    }
}

/** @brief                              读取寄存器
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          device          设备号
  * @param[in]          reg             寄存器地址
  * @param[out]         val             读回的值
  * @return             XGPHY_04_xxx
  * @note
  */
int32_t xgphy_04_port_register_read(uint32_t chip_id, xgphy_04_port_t port, uint8_t device, uint16_t reg, 
    uint16_t *val)
{
    uint8_t phy_addr = 0;
    
    //user need to modify
    phy_addr |= port;
    phy_addr |= (XGPHY_04_PHY_ID << 2);
    
#if defined(XGPHY_04_USE_CLAUSE_22)
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG13, device) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG14, reg) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG13, device | (XGPHY_04_FUN_DATA << 14)) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_read_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG14, val) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
#elif defined(XGPHY_04_USE_CLAUSE_45)
    if(mdio_read_write.mdio_write_c45(chip_id, phy_addr, device, reg) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_read_c45(chip_id, phy_addr, device, val) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
#endif
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              写寄存器
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          device          设备号
  * @param[in]          reg             寄存器地址
  * @param[in]          val             写入的值
  * @return             XGPHY_04_xxx
  * @note
  */
int32_t xgphy_04_port_register_write(uint32_t chip_id, xgphy_04_port_t port, uint8_t device, uint16_t reg, 
    uint16_t val)
{
    uint8_t phy_addr = 0;
    
    //user need to modify
    phy_addr |= port;
    phy_addr |= (XGPHY_04_PHY_ID << 2);
    
#if defined(XGPHY_04_USE_CLAUSE_22)
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG13, device) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG14, reg) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG13, device | (XGPHY_04_FUN_DATA << 14)) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c22(chip_id, phy_addr, XGPHY_04_PAGE0_REG14, val) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
#elif defined(XGPHY_04_USE_CLAUSE_45)
    if(mdio_read_write.mdio_write_c45(chip_id, phy_addr, device, reg) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
        
    if(mdio_read_write.mdio_write_c45(chip_id, phy_addr, device, val) != 0)
        return XGPHY_04_ERR_REGISTER_ACCESS;
#endif
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取寄存器指定bit
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          dev             设备号
  * @param[in]          regAddr         寄存器地址
  * @param[in]          fieldOffset     从寄存器第几bit开始获取
  * @param[in]          fieldLength     获取的长度
  * @param[out]         data            获取的值
  * @return             XGPHY_04_xxx
  * @note
  */
int32_t xgphy_04_GetPhyRegField(uint32_t chip_id, xgphy_04_port_t port, uint8_t dev, uint16_t regAddr, 
    uint8_t fieldOffset, uint8_t fieldLength, uint16_t *data)
{
    uint16_t tmpData;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, dev, regAddr, &tmpData));
    
    _xgphy_04_GetRegFieldFromWord(tmpData, fieldOffset, fieldLength, data);
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              写入寄存器指定bit
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          dev             设备号
  * @param[in]          regAddr         寄存器地址
  * @param[in]          fieldOffset     从寄存器第几bit开始写入
  * @param[in]          fieldLength     写入的长度
  * @param[in]          data            写入的值
  * @return             XGPHY_04_xxx
  * @note
  */
int32_t xgphy_04_SetPhyRegField(uint32_t chip_id, xgphy_04_port_t port, uint8_t dev, uint16_t regAddr, 
    uint8_t fieldOffset, uint8_t fieldLength, uint16_t data)
{
    uint16_t tmpData, newData;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, dev, regAddr, &tmpData));
    
    _xgphy_04_SetRegFieldFromWord(tmpData, data, fieldOffset, fieldLength, &newData);
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, dev, regAddr, newData));
    
    return XGPHY_04_ERR_OK;
}

static xgphy_04_bool_t _xgphy_04_GetHeader(xgphy_04_file_header_type_t *hdr, uint8_t *buf)
{
    uint16_t calcdChecksum = 0, hdrChecksum;
    uint16_t hdrSizeInBytes = XGPHY_04_HEADER_SIZE - XGPHY_04_CKSUM_OFFSET;
    uint8_t *bufPtr = buf;
    
    while(hdrSizeInBytes--)
        calcdChecksum += *bufPtr++;
        
    calcdChecksum = (~calcdChecksum);
    _xgphy_04_GetU16fromBuf(&hdrChecksum, &buf[XGPHY_04_CKSUM_OFFSET]);
    
    if(hdrChecksum != calcdChecksum)
        return XGPHY_04_FALSE;
        
    _xgphy_04_GetU32fromBuf(&(hdr->dataLength), buf);
    
    buf += 4;
    _xgphy_04_GetU32fromBuf(&(hdr->dataDestination), buf);
    
    buf += 4;
    _xgphy_04_GetU16fromBuf(&(hdr->secChecksum), buf);
    
    buf += 2;
    hdr->data_only = ((*buf++) & 0x40)>>6;
    hdr->port_skip = *buf++;
    _xgphy_04_GetU32fromBuf(&(hdr->nextHeaderOffset), buf);
    
    XGPHY_04_PRINT("dataLength:%x  dataDestination:0x%x  secChecksum:0x%x  data_only:0x%x  port_skip:0x%x  nextHeaderOffset:0x%x\n", 
        hdr->dataLength, hdr->dataDestination, hdr->secChecksum, hdr->data_only, hdr->port_skip, hdr->nextHeaderOffset);
        
    return XGPHY_04_TRUE;
}

static int32_t _xgphy_04_PutPhyInMdioDownloadMode(uint32_t chip_id, xgphy_04_port_t port)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF008, 5, 1, 0x1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf001, 12, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_IsPhyInMdioDownloadMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t *downloadMode)
{    
    uint16_t val;
    
    *downloadMode = XGPHY_04_FALSE;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc050, &val));
    
    if(((val & 0x6)>>1) == 0x1)
        *downloadMode =  XGPHY_04_TRUE;
    else
        *downloadMode = XGPHY_04_FALSE;
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_PutMultipleDownloadMode(uint32_t chip_id, xgphy_04_port_t ports[], uint16_t numPorts, uint16_t erroredPorts[], uint16_t *errCode)
{
    uint32_t i;
    xgphy_04_bool_t downloadMode;
    uint32_t status = 0;
    
    for(i = 0; i < numPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_PutPhyInMdioDownloadMode(chip_id, ports[i]));
    }
    
    XGPHY_04_DELAY_MS(50);
    
    for(i = 0; i < numPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_IsPhyInMdioDownloadMode(chip_id, ports[i], &downloadMode));
        
        if(downloadMode == XGPHY_04_FALSE)
        {
            XGPHY_04_PRINT("T unit in port %d is not in waiting on download mode.\n", (int)ports[i]);
            XGPHY_04_PRINT("Download failed on MDIO port %d\n", (int)ports[i]);
            erroredPorts[i] = 0xffff;
            status = XGPHY_04_ERR_FIRMWARE_LOAD;
        }
    }
    
    if(status == XGPHY_04_ERR_FIRMWARE_LOAD)
        *errCode = 0xffff;
        
    return status;
}

static int32_t _xgphy_04_ParRamDownloadCalcChecksums(uint32_t chip_id, xgphy_04_port_t ports[], uint16_t numPorts, 
    uint16_t portsSkip, uint16_t sectionCount, uint16_t erroredPorts[], uint8_t data[], uint32_t size, uint32_t ramAddress, 
    uint16_t *ramChecksumByByte, uint16_t *wordChecksum, uint16_t *errCode)
{
    uint32_t buffCount;
    uint8_t  lowByte, highByte;
    uint16_t byteChecksum, byteChecksumRead, tmp;
    uint16_t i;
    xgphy_04_port_t localPorts[XGPHY_04_MAX_PORTS_TO_DOWNLOAD], portsIndexes[XGPHY_04_MAX_PORTS_TO_DOWNLOAD], localNumPorts;
    xgphy_04_port_t basePort, relativePort;
    
    localPorts[0] = 0;
    for(i=0, localNumPorts=0; i < numPorts; i++)
    {
        basePort = ((ports[i]/(XGPHY_04_MAX_PORT))*(XGPHY_04_MAX_PORT));
        relativePort = ports[i] - basePort - XGPHY_04_PORT_START;
        if (!(portsSkip & (1<<relativePort)))
        {
            localPorts[localNumPorts] = ports[i];
            portsIndexes[localNumPorts] = i;
            localNumPorts++;
        }
    }
    
    for(i = 0; i < localNumPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, localPorts[i], 3, 0xd0f3, &tmp));
    }
    
    for(i = 0; i < localNumPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, localPorts[i], 3, 0xD101, (1<<14)));
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, localPorts[0], 3, 0xd0f0, (uint16_t)ramAddress));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, localPorts[0], 3, 0xd0f1, (uint16_t)(ramAddress>>16)));
    
    buffCount=0;
    byteChecksum = 0; 
    *wordChecksum = 0;
    while(buffCount < size)
    {
        lowByte = data[buffCount++];
        highByte = data[buffCount++];
        
        byteChecksum += lowByte;
        byteChecksum += highByte;
        
        *wordChecksum += ((((uint16_t)highByte)<<8)|lowByte);
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, localPorts[0], 3, 0xd0f2, (((uint16_t)highByte)<<8)|lowByte));
    }
    
    *ramChecksumByByte = byteChecksum;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, localPorts[0], 3, 0xD101, 0x0));
    
    for(i = 0; i < localNumPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, localPorts[i], 3, 0xd0f3, &byteChecksumRead));
        
        if(byteChecksum != byteChecksumRead)   
        {
            XGPHY_04_PRINT("Error downloading code on MDIO port %d. Expected RAM HW checksum to be 0x%04X but it was 0x%04X\n", 
            (int)localPorts[i], (int)byteChecksum, (int)byteChecksumRead);
            
            if(erroredPorts[portsIndexes[i]] == 0)
                erroredPorts[portsIndexes[i]] = 0xffef;
        }
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_DidPhyAppCodeStart(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t *appStarted)
{
    uint16_t val;
    
    *appStarted = XGPHY_04_FALSE;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc050, &val));
    
    if((val & 0x10)>>4)
        *appStarted = XGPHY_04_TRUE;
        
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_WaitForRegFieldValue(uint32_t chip_id, xgphy_04_port_t port, uint16_t dev, uint16_t regAddr, 
    uint8_t fieldOffset, uint8_t fieldLength, uint16_t expectedValue, uint16_t timeoutMs)
{
    uint16_t waitCounter, valueRead;
    
    waitCounter = 0;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, dev, regAddr, fieldOffset, fieldLength, &valueRead));
    while((valueRead != expectedValue) && (waitCounter < timeoutMs))
    {
        XGPHY_04_DELAY_MS(1);
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, dev, regAddr, fieldOffset, fieldLength, &valueRead));
        waitCounter++;
    }
    
    if(valueRead == expectedValue)
        return XGPHY_04_ERR_OK;
    else
        return XGPHY_04_ERR_FIRMWARE_LOAD;
}

static int32_t _xgphy_04_StartMultipleAppCode(uint32_t chip_id, xgphy_04_port_t ports[], uint16_t numPorts, uint16_t portsSkip, 
    xgphy_04_bool_t waitDone, uint16_t sectionCount, uint16_t erroredPorts[], uint16_t *errCode)
{
    xgphy_04_port_t localPorts[XGPHY_04_MAX_PORTS_TO_DOWNLOAD], portsIndexes[XGPHY_04_MAX_PORTS_TO_DOWNLOAD], localNumPorts;
    xgphy_04_port_t i, basePort, relativePort;
    xgphy_04_bool_t appStarted;
    xgphy_04_bool_t timedOut = XGPHY_04_FALSE;
    
    for(i = 0, localNumPorts = 0; i < numPorts; i++)
    {
        basePort = ((ports[i]/(XGPHY_04_MAX_PORT))*(XGPHY_04_MAX_PORT));
        relativePort = ports[i] - basePort - XGPHY_04_PORT_START;
        if(!(portsSkip & (1<<relativePort)))
        {
            localPorts[localNumPorts] = ports[i];
            portsIndexes[localNumPorts] = i;
            localNumPorts++;
        }
    }
    
    for(i = 0; i < localNumPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, localPorts[i], 1, 0xc050, 6, 1, 0x1));
    }
    
    XGPHY_04_DELAY_MS(200);
    
    for(i = 0; i < localNumPorts; i++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_DidPhyAppCodeStart(chip_id, localPorts[i], &appStarted));
        
        if(appStarted == XGPHY_04_FALSE)
        {
            XGPHY_04_PRINT("App code did not start on port %d.\n", (int)localPorts[i]);
            XGPHY_04_PRINT("App download failed.\n");
            
            if(erroredPorts[portsIndexes[i]] == 0)
                erroredPorts[portsIndexes[i]] = 0xFFE3;
                
            *errCode = 0xFFE3;
            return XGPHY_04_ERR_FIRMWARE_LOAD;
        }              
    }
    
    if(waitDone)
    {
        i = 0;
        while(!timedOut && i < localNumPorts)
        {
            if(erroredPorts[portsIndexes[i]] == 0)
            {
                if(_xgphy_04_WaitForRegFieldValue(chip_id, localPorts[i], 1, 0xc001, 0, 12, 0xbff, 3000) == XGPHY_04_ERR_FIRMWARE_LOAD)
                {
                    timedOut = XGPHY_04_TRUE;
                    erroredPorts[portsIndexes[i]] = 0xFFD8;
                    *errCode = 0xFFD8;
                    XGPHY_04_PRINT("_xgphy_04_WaitForRegFieldValue\n");
                    return XGPHY_04_ERR_FIRMWARE_LOAD;
                }
            }
            
            i++;
        }
        
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_PutMultipleDownloadMode(chip_id, ports, numPorts, erroredPorts, errCode));
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_ParallelMdioRamDownload(uint32_t chip_id, uint8_t data[], uint32_t size, xgphy_04_port_t ports[], 
    uint16_t numPorts, uint16_t erroredPorts[], uint16_t *errCode) 
{
    uint16_t word_checksum, byte_checksum, sectionCount = 0, maxSections;
    uint32_t imageIndex = 0;    
    xgphy_04_file_header_type_t fHeader;
    uint32_t addressOffset;
    xgphy_04_bool_t moreSectionsComing;
    
    *errCode = 0;
    
    memset(&fHeader, 0, sizeof(xgphy_04_file_header_type_t));
    
    maxSections = 8;
    
    if(size%2)
    {
        *errCode = 0xFFE6;
        XGPHY_04_PRINT("size must be an even number of bytes\n");
        return XGPHY_04_ERR_FIRMWARE_LOAD;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_PutMultipleDownloadMode(chip_id, ports, numPorts, erroredPorts, errCode));
    
    do
    {
        if(imageIndex > size)
        {
            XGPHY_04_PRINT("Image size and image data do not match. Went past end of image.\n");
            
            *errCode = 0xFFD9;
            return XGPHY_04_ERR_FIRMWARE_LOAD;
        }
        
        if(_xgphy_04_GetHeader(&fHeader, &data[imageIndex]) == XGPHY_04_FALSE)
        {
            XGPHY_04_PRINT("Header corrupted\n");
            *errCode = 0xFFDA;
            return XGPHY_04_ERR_FIRMWARE_LOAD;
        }
        
        addressOffset = 0x28000000 + XGPHY_04_HEADER_SIZE*sectionCount;
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ParRamDownloadCalcChecksums(chip_id, ports, numPorts, fHeader.port_skip, sectionCount, erroredPorts, &data[imageIndex], XGPHY_04_HEADER_SIZE, addressOffset, &byte_checksum, &word_checksum, errCode));
        
        imageIndex += XGPHY_04_HEADER_SIZE;
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ParRamDownloadCalcChecksums(chip_id, ports, numPorts, fHeader.port_skip, sectionCount, erroredPorts, &data[imageIndex], fHeader.dataLength, fHeader.dataDestination, &byte_checksum, &word_checksum, errCode));
        
        byte_checksum = (~byte_checksum);
        if(byte_checksum != fHeader.secChecksum)
        {
            XGPHY_04_PRINT("Error downloading code. Expected RAM HDR checksum to be 0x%04X but it was 0x%04X on section %d\n", (int)fHeader.secChecksum, (int)(byte_checksum), (int)sectionCount);
            *errCode = 0xFFDD;
            return XGPHY_04_ERR_FIRMWARE_LOAD;
        }
        
        /* if this is an executable section, execute the code */
        if(!fHeader.data_only)
        {
            if((fHeader.nextHeaderOffset != 0 && fHeader.nextHeaderOffset != 0xFFFFFFFF) && ((sectionCount+1) < maxSections) == 1)
                moreSectionsComing = XGPHY_04_TRUE;
            else
                moreSectionsComing = XGPHY_04_FALSE;
            
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_StartMultipleAppCode(chip_id, ports, numPorts, fHeader.port_skip, moreSectionsComing, sectionCount, erroredPorts, errCode));
        }
        
        if(fHeader.nextHeaderOffset != 0 && fHeader.nextHeaderOffset != 0xFFFFFFFF)
        {
            sectionCount++;
            imageIndex = fHeader.nextHeaderOffset;
        }
        
    }while((fHeader.nextHeaderOffset != 0 && fHeader.nextHeaderOffset != 0xFFFFFFFF) && (sectionCount < maxSections));
    
    if((sectionCount >= maxSections) && (fHeader.nextHeaderOffset != 0 && fHeader.nextHeaderOffset != 0xFFFFFFFF))
    {
        XGPHY_04_PRINT("Max sections reached but more data is coming. Error in input data.\n");
        *errCode = 0xFFD7;
        return XGPHY_04_ERR_FIRMWARE_LOAD;
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              端口初始化
  * @param[in]          chip_id         芯片编号
  * @param[in]          ports           端口组
  * @param[in]          appData         固件数据
  * @param[in]          appSize         固件大小
  * @param[in]          numPorts        初始化端口数量
  * @param[out]         erroredPorts    初始化中，不成功所返回的端口号数组
  * @param[out]         errCode         错误号
  * @return             XGPHY_04_xxx
  * @note   传入的ports参数中，这些端口必须属于同一组SMI总线，且从芯片的第一个端口号开始递增
  */
int32_t xgphy_04_ParallelUpdateRamImage(uint32_t chip_id, xgphy_04_port_t ports[], uint8_t appData[], uint32_t appSize, 
    uint16_t numPorts, uint16_t erroredPorts[], uint16_t *errCode)
{
    uint16_t i;
    
    *errCode = 0;
    
    if(numPorts > XGPHY_04_MAX_PORTS_TO_DOWNLOAD)
    {
        *errCode = 0xFFE4;
        return XGPHY_04_ERR_FIRMWARE_LOAD;
    }
    
    if(numPorts % 2)
    {
        XGPHY_04_PRINT("Device must download firmware on paired ports(P0/P1 or P2/P3, etc.). numPorts must be groups of 2!\n");
        *errCode = 0xFFD6;
        return XGPHY_04_ERR_FIRMWARE_LOAD;
    }
    
    for(i = 0; i < numPorts; i++)
        erroredPorts[i] = 0;
        
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_ParallelMdioRamDownload(chip_id, appData, appSize, ports, numPorts, erroredPorts, errCode));    
    
    for(i = 0; i < numPorts; i++)
    {
        if(erroredPorts[i] != 0)
        {
            *errCode = 0xFFDE;
            return XGPHY_04_ERR_FIRMWARE_LOAD;
        }
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              SMI总线测试
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in and out]  val1            测试所输入的第一个值，如果测试失败则返回实际读到的值
  * @param[in and out]  val2            测试所输入的第二个值，如果测试失败则返回实际读到的值
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_MdioTest(uint32_t chip_id, xgphy_04_port_t port, uint16_t *val1, uint16_t *val2)
{
    uint16_t val;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc003, *val1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc003, &val));
    if(val != *val1)
    {
        *val1 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc003, *val2));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc003, &val));
    if(val != *val2)
    {
        *val2 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc004, *val1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc004, &val));
    if(val != *val1)
    {
        *val1 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc004, *val2));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc004, &val));
    if(val != *val2)
    {
        *val2 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc005, *val1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc005, &val));
    if(val != *val1)
    {
        *val1 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xc005, *val2));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc005, &val));
    if(val != *val2)
    {
        *val2 = val;
        return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口温度
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         temp            温度
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetTemp(uint32_t chip_id, xgphy_04_port_t port, int16_t *temp)
{
    uint16_t val;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 3, 0x8042, &val));
    val &= 0xff;
    *temp = (int16_t) val - 75;
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_IsPhyReadyAfterReset(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t *phyReady)
{
    uint16_t val;
    
    *phyReady = XGPHY_04_FALSE;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 15, 1, &val));
    
    if(val)
    {
        *phyReady = XGPHY_04_FALSE;   /* if still in reset return '0' (could be coming up, or disabled by download mode) */
    }
    else
    {
        *phyReady = XGPHY_04_TRUE;   /* if Phy is in normal operation */
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_PMASoftwareReset(uint32_t chip_id, xgphy_04_port_t port, uint16_t timeoutMs)
{
    uint16_t counter;
    xgphy_04_bool_t phyReady;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 15, 1, 0x1));
    
    if(timeoutMs)
    {
        counter = 0;
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_IsPhyReadyAfterReset(chip_id, port, &phyReady));
        while (phyReady == XGPHY_04_FALSE && counter <= timeoutMs)
        {
            XGPHY_04_DELAY_MS(1);
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_IsPhyReadyAfterReset(chip_id, port, &phyReady));
            counter++;
        }
        
        if(counter < timeoutMs)
            return XGPHY_04_ERR_OK;
        else
            return XGPHY_04_ERR_TIMEOUT;
    }
    else
        return XGPHY_04_ERR_OK;
}

/** @brief                              端口自协商能力设置
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          ability         自协商能力
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetAutoNegoAbility(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t ability)
{
    uint16_t tempRegValue, val;
    uint16_t speeds_bit = 0;
    
    if(!(ability.Half_1G || ability.Full_2P5G || ability.Full_5G || ability.Full_10G))
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf001, 0, 3, &val));
        
        if(val == 5)
            return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    speeds_bit |= ability.Half_10M;
    speeds_bit |= (ability.Full_10M << 1);
    speeds_bit |= (ability.Half_100M << 2);
    speeds_bit |= (ability.Full_100M << 3);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0010, 5, 4, speeds_bit));
    
    speeds_bit = 0;
    speeds_bit |= ability.Half_1G;
    speeds_bit |= (ability.Full_1G << 1);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x8000, 8, 2, speeds_bit));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 7, 0x0020, &tempRegValue));
    tempRegValue &= (~0x1180);
    tempRegValue |= (ability.Full_10G << 12);
    tempRegValue |= (ability.Full_5G << 8);
    tempRegValue |= (ability.Full_2P5G << 7);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 7, 0x0020, tempRegValue));
    
    //extended next page
    if(ability.Full_2P5G || ability.Full_5G || ability.Full_10G)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0, 12, 1, &val));
        if(val == 0)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x1));
        }

        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc000, 10, 1, 0x0));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 13, 1, 0x1));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0010, 12, 1, 0x1));
    }
    else
    {
        if(ability.Full_1G)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x0));
        }
        else if(ability.Full_100M)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x1));
        }
        else if(ability.Full_10M)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x0));
        }
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc000, 10, 1, 0x1));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 13, 1, 0x0));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0010, 12, 1, 0x0));
    }
    
    //enable auto
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, 0x1));
    
    //anRestart
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              端口自协商能力获取
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         ability         自协商能力
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetAutoNegoAbility(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t *ability)
{
    uint16_t lower_speeds, gig_speeds, xgig_speed, hgig_speeds, auto_enable, next_page;
    
    ability->Half_10M = XGPHY_04_FALSE;
    ability->Full_10M = XGPHY_04_FALSE;
    ability->Half_100M = XGPHY_04_FALSE;
    ability->Full_100M = XGPHY_04_FALSE;
    ability->Half_1G = XGPHY_04_FALSE;
    ability->Full_1G = XGPHY_04_FALSE;
    ability->Full_2P5G = XGPHY_04_FALSE;
    ability->Full_5G = XGPHY_04_FALSE;
    ability->Full_10G = XGPHY_04_FALSE;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0010, 5, 4, &lower_speeds));
    if(lower_speeds & 0x1)
        ability->Half_10M = XGPHY_04_TRUE;
    if(lower_speeds & 0x2)
        ability->Full_10M = XGPHY_04_TRUE;
    if(lower_speeds & 0x4)
        ability->Half_100M = XGPHY_04_TRUE;
    if(lower_speeds & 0x8)
        ability->Full_100M = XGPHY_04_TRUE;    
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x8000, 8, 2, &gig_speeds));
    if(gig_speeds & 0x1)
        ability->Half_1G = XGPHY_04_TRUE;
    if(gig_speeds & 0x2)
        ability->Full_1G = XGPHY_04_TRUE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id,port, 7, 0x0020, 7, 2, &hgig_speeds));
    if(hgig_speeds & 0x1)
        ability->Full_2P5G = XGPHY_04_TRUE;
    if(hgig_speeds & 0x2)
        ability->Full_5G = XGPHY_04_TRUE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id,port, 7, 0x0020, 12, 1, &xgig_speed));
    if(xgig_speed & 0x1)
        ability->Full_10G = XGPHY_04_TRUE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, &auto_enable));
    ability->AutoNegotiation = (xgphy_04_bool_t) auto_enable;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0000, 13, 1, &next_page));
    ability->Extended_next_page = (xgphy_04_bool_t) next_page;
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              强制端口速率双工设置
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          speed           速率
  * @param[in]          duplex          双工
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetForceSpeed(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, 
    xgphy_04_port_duplex_t duplex)
{
    uint16_t duplexBit = duplex, val;
    
    if(speed <= XGPHY_04_PORT_SPEED_100M)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf001, 0, 3, &val));
        
        if(val == 5)
            return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    switch(speed)
    {
        case XGPHY_04_PORT_SPEED_10M:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x0));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x8000, 4, 1, duplexBit));
            break;
            
        case XGPHY_04_PORT_SPEED_100M:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 13, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 6, 1, 0x0));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x8000, 4, 1, duplexBit));
            break;
            
        default:
            return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    //disable an
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0, 12, 1, 0x0));
    
    /* when speed bits are changed, T unit sw reset is required wait until phy is ready */
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_PMASoftwareReset(chip_id, port, 1000));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口设置的强制速率双工
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         speed           速率
  * @param[out]         duplex          双工
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetForceSpeed(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t *speed, 
    xgphy_04_port_duplex_t *duplex)
{
    uint16_t duplexBit, val;   
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, &val));
    
    if((val & 0x2040) == 0x2040)
        return XGPHY_04_ERR_WRONG_RESULT;
    else if((val & 0x2040) == 0x2000)
        *speed = XGPHY_04_PORT_SPEED_100M;
    else if((val & 0x2040) == 0)
        *speed = XGPHY_04_PORT_SPEED_10M;
    else
        return XGPHY_04_ERR_WRONG_RESULT;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x8000, 4, 1, &duplexBit));
    
    *duplex = (xgphy_04_port_duplex_t) duplexBit;
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口的状态
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         status          各种状态
  * @return             XGPHY_04_xxx
  * @note   当端口link up，获取的是link后的状态，当link down，获取的是设置的状态
  */
int32_t xgphy_04_GetPortStatus(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_status_t *status)
{
    uint16_t cuDuplex, cuSpeed, cuLinkStatus, an;
    xgphy_04_port_phy_ability_t ability;
    
    status->an = XGPHY_04_PORT_AN_DISABLE;
    status->duplex = XGPHY_04_PORT_DUPLEX_HALF;
    status->link = XGPHY_04_PORT_LINKDOWN;
    status->speed = XGPHY_04_PORT_SPEED_10M;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 10, 1, &cuLinkStatus));
    
    status->link = (xgphy_04_port_link_t) cuLinkStatus;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0, 12, 1, &an));
    if(an)
        status->an = XGPHY_04_PORT_AN_ENABLE;
        
    if(cuLinkStatus)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 14, 2, &cuSpeed));
        if(cuSpeed == 3)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 2, 2, &cuSpeed));
            
            if(cuSpeed == 0)
                status->speed = XGPHY_04_PORT_SPEED_10G;
            else if(cuSpeed == 1)
                status->speed = XGPHY_04_PORT_SPEED_2P5G;
            else if(cuSpeed == 2)
                status->speed = XGPHY_04_PORT_SPEED_5G;
            else
                return XGPHY_04_ERR_WRONG_RESULT;
        }
        else
        {
            if(cuSpeed == 0)
                status->speed = XGPHY_04_PORT_SPEED_10M;
            else if(cuSpeed == 1)
                status->speed = XGPHY_04_PORT_SPEED_100M;
            else
                status->speed = XGPHY_04_PORT_SPEED_1G;
        }
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 13, 1, &cuDuplex));
        
        status->duplex = (xgphy_04_port_duplex_t) cuDuplex;
    }
    else
    {
        if(an)
        {            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetAutoNegoAbility(chip_id, port, &ability));
            
            if(ability.Full_10G)
            {
                status->speed = XGPHY_04_PORT_SPEED_10G;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Full_5G)
            {
                status->speed = XGPHY_04_PORT_SPEED_5G;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Full_2P5G)
            {
                status->speed = XGPHY_04_PORT_SPEED_2P5G;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Full_1G)
            {
                status->speed = XGPHY_04_PORT_SPEED_1G;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Half_1G)
            {
                status->speed = XGPHY_04_PORT_SPEED_1G;
                status->duplex = XGPHY_04_PORT_DUPLEX_HALF;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Full_100M)
            {
                status->speed = XGPHY_04_PORT_SPEED_100M;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Half_100M)
            {
                status->speed = XGPHY_04_PORT_SPEED_100M;
                status->duplex = XGPHY_04_PORT_DUPLEX_HALF;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Full_10M)
            {
                status->speed = XGPHY_04_PORT_SPEED_10M;
                status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
                return XGPHY_04_ERR_OK;
            }
            else if(ability.Half_10M)
            {
                status->speed = XGPHY_04_PORT_SPEED_10M;
                status->duplex = XGPHY_04_PORT_DUPLEX_HALF;
                return XGPHY_04_ERR_OK;
            }
        }    
        else
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetForceSpeed(chip_id, port, &status->speed, &status->duplex));
        }
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置强制端口协商为master或slave
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          m_s              master或slave
  * @return             XGPHY_04_xxx
  * @note
  */
int32_t xgphy_04_SetMasterSlaveMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t m_s)
{
    uint16_t mode = m_s;
    
    if(m_s == XGPHY_04_PORT_MS_AUTO_MODE)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 15, 1, 0x0));
    else
    {
        mode |= 0x2;
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 14, 2, mode));
    }
    
    //enable auto
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, 0x1));
    
    //anRestart
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置端口偏向协商为master或slave
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          m_s             master或slave
  * @return             XGPHY_04_xxx
  * @note   不会强制配置为master或slave，只是更偏向与协商为master或slave，协商出的结果不一定是设置的结果
  */
int32_t xgphy_04_SetPreferenceMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t m_s)
{
    uint16_t mode = m_s;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 15, 1, 0x0));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 13, 1, mode));
    
    //enable auto
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, 0x1));
    
    //anRestart
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口设置的master或slave
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         force           强制配置
  * @param[out]         pre             偏向配置
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetMasterSlaveMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t *force, 
    xgphy_04_port_master_mode_t *pre)
{
    uint16_t force_mode, prefer_mode;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0020, 14, 2, &force_mode));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0020, 13, 1, &prefer_mode));
    
    if(force_mode & 0x2)
        *force = (xgphy_04_port_master_mode_t) (force_mode & 0x1);
    else
        *force = XGPHY_04_PORT_MS_AUTO_MODE;
        
    *pre = (xgphy_04_port_master_mode_t) prefer_mode;
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口协商的master或slave
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         mode            协商状态
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetResolutionMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_master_mode_t *mode)
{
    uint16_t speed, resolution_mode;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 14, 2, &speed));
    
    //above 1G
    if(speed == 3)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0021, 14, 1, &resolution_mode));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x8001, 14, 1, &resolution_mode));
    
    *mode = (xgphy_04_port_master_mode_t) resolution_mode;
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置端口为mdi或mdix模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          mdix            mdix或mdi模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetMdix(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_mdix_mode_t mdix)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8000, 5, 2, mdix));
    
    XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_PMASoftwareReset(chip_id, port, 1000));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口协商和设置的mdix或mdi模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         set             设置的模式
  * @param[out]         res             协商的模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetMdix(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_mdix_mode_t *set, 
    xgphy_04_port_mdix_mode_t *res)
{
    uint16_t mode;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8000, 5, 2, &mode));
    
    *set = (xgphy_04_port_mdix_mode_t) mode;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 6, 1, &mode));
    
    *res = (xgphy_04_port_mdix_mode_t) mode;
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_pma_software_reset(uint32_t chip_id, xgphy_04_port_t port, uint16_t timeoutMs)
{
    uint16_t counter = 0;
    xgphy_04_bool_t phyReady = XGPHY_04_FALSE;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 15, 1, 0x1));

    if (timeoutMs) {
        counter = 0;
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_IsPhyReadyAfterReset(chip_id, port, &phyReady));
        while (phyReady == XGPHY_04_FALSE && counter <= timeoutMs) {
            XGPHY_04_DELAY_MS(1);
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_IsPhyReadyAfterReset(chip_id, port, &phyReady));
            counter++;
        }

        if (counter < timeoutMs) {
            return XGPHY_04_ERR_OK;
        } else {
            return XGPHY_04_ERR_TIMEOUT;
        }
    } else {
        return XGPHY_04_ERR_OK;
    }
}

/** @brief                                  获取端口设置的mac侧模式
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[out]         mode                设置的模式
  * @param[out]         macIfPowerDown      mac侧是否power down
  * @param[out]         macLinkDownSpeed    link down后端口的速率
  * @param[out]         macMaxIfSpeed       serdes速率
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetMacMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_macmode_t *mode, 
        xgphy_04_bool_t *macIfPowerDown, uint16_t *macLinkDownSpeed, uint16_t *macMaxIfSpeed)
{
    uint16_t temp = 0;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf007, 2, 2, macMaxIfSpeed));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf001, 0, 3, &temp));

    *mode = (xgphy_04_port_macmode_t)temp;

    if (*mode == XGPHY_04_PORT_MACMODE_DXGMII) {
        if (*macMaxIfSpeed == XGPHY_04_MAX_MAC_SPEED_20G) {
            /* 20G_DXGMII */
            *mode = XGPHY_04_PORT_MACMODE_20G_DXGMII;
        }
    }

    if (*mode == XGPHY_04_PORT_MACMODE_QXGMII) {
        if (*macMaxIfSpeed == XGPHY_04_MAX_MAC_SPEED_20G) {
            /* 20G_QXGMII */
            *mode = XGPHY_04_PORT_MACMODE_20G_QXGMII;
        } else {
            /* 10G_QXGMII */
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, 0xF0AC, 13, 1, &temp));
            if (temp == 1) {
                *mode = XGPHY_04_PORT_MACMODE_OXGMII_PARTNER;
            }
        }
    }

    if (*mode == XGPHY_04_PORT_MACMODE_10GR) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf007, 7, 1, &temp));
        if (temp == 1) {
            *mode = XGPHY_04_PORT_MACMODE_10GR_RM_AMD_ON;
        }
    }

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf000, 3, 1, &temp));
    *macIfPowerDown = (xgphy_04_bool_t)temp;

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf000, 6, 2, macLinkDownSpeed));

    return XGPHY_04_ERR_OK;
}

/** @brief                              设置端口mac侧模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          mode            设置的模式
  * @return             XGPHY_04_xxx
  * @note               -OXGMII/QXGMII模式输入的端口号必须是phy的lane 0的端口,
  *                      DXGMII模式输入的端口号必须是phy的lane 0或lane 2的端口.
  *                      这三种模式下调用此接口后, 此phy剩下的相关的端口都会设置成对应的模式,
  *                      无需再次调用此接口设置相关的端口.
  */
int32_t xgphy_04_SetMacMode(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_macmode_t mode)
{
    uint16_t                prevMacLinkDownSpeed = 0;
    uint16_t                prevMacMaxIfSpeed = 0;
    xgphy_04_port_macmode_t prevMacType;
    xgphy_04_bool_t         prevMacIfPowerDown;
    uint16_t                cunitPortCtrl;
    uint16_t                groupedPortNum = 0;
    uint16_t                portIndex = 0;
    uint16_t                firstPortInQuad = 0;
    uint16_t                macMaxIfSpeed = 0;
    uint16_t                macIfPowerDown = 1;
    uint16_t                cunit_port_ctrl2_rd_val; /* temp variable to hold the changes to 31.F007 */

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 31, 0xf007, &cunit_port_ctrl2_rd_val));

    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetMacMode(chip_id, port, &prevMacType, &prevMacIfPowerDown, &prevMacLinkDownSpeed,
                                                   &prevMacMaxIfSpeed));

    if (mode == XGPHY_04_PORT_MACMODE_SXGMII || mode == XGPHY_04_PORT_MACMODE_DXGMII || mode == XGPHY_04_PORT_MACMODE_20G_DXGMII || mode == XGPHY_04_PORT_MACMODE_QXGMII || mode == XGPHY_04_PORT_MACMODE_20G_QXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
        /* Must pass in the first(Master) port to config DXGMII/QXGMII/OXGMII modes */
        if ((mode == XGPHY_04_PORT_MACMODE_DXGMII || mode == XGPHY_04_PORT_MACMODE_20G_DXGMII) && ((port - XGPHY_04_PORT_START) % 2 != 0)) {
            XGPHY_04_PRINT("Must pass in the Master(first) port of the port group (P0/P2 for DXGMII)\n");
            return XGPHY_04_ERR_INPUT;
        }

        if ((mode == XGPHY_04_PORT_MACMODE_QXGMII || mode == XGPHY_04_PORT_MACMODE_20G_QXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) && ((port - XGPHY_04_PORT_START) % 4 != 0)) {
            XGPHY_04_PRINT("Must pass in the first port of the port group (P0 for P0-3) for QXGMII/OXGMII\n");
            return XGPHY_04_ERR_INPUT;
        }
    }

    /* Disable OXGMII_PARTNER Mode */
    if (prevMacType == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER && mode != XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
        /* Setting any port on a chip from XGPHY_04_PORT_MACMODE_OXGMII_PARTNER to not
           XGPHY_04_PORT_MACMODE_OXGMII_PARTNER, clear all of the OXGMII partner bits
           on that quad (chip or upper/lower for 8-port device) */
        firstPortInQuad = (((port - XGPHY_04_PORT_START) / 4) * 4) + XGPHY_04_PORT_START;
        for (portIndex = firstPortInQuad; portIndex < (firstPortInQuad + 4); portIndex++) {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, portIndex, 4, 0xF0AC, 13, 1, 0x0));
        }
    }

    if (mode == XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
        /* OXGMII Partner is running 10G QXGMII Mode with additional configuration bits set */
        mode = XGPHY_04_PORT_MACMODE_QXGMII;

        if (prevMacType != XGPHY_04_PORT_MACMODE_OXGMII_PARTNER) {
            /* This is actually guaranteed to be first port due to error check above */
            firstPortInQuad = (((port - XGPHY_04_PORT_START) / 4) * 4) + XGPHY_04_PORT_START;
            /* First port is on 0/4/8... boundary checked above, port == firstPortInQuad in this case */
            for (portIndex = firstPortInQuad; portIndex < (firstPortInQuad + 4); portIndex++) {
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, portIndex, 4, 0xF0AC, 13, 1, 0x1));
            }
        }
    }

    /* Disable AP AN */
    if (prevMacType == XGPHY_04_PORT_MACMODE_10GKR && mode != XGPHY_04_PORT_MACMODE_10GKR) {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x1000, 12, 1, 0x0));
        /* Disable KR Training */
        _xgphy_04_SetRegFieldToWord(cunit_port_ctrl2_rd_val, 0x0, 11, 1, &cunit_port_ctrl2_rd_val);
    }

    /* Enable AP AN */
    if (mode == XGPHY_04_PORT_MACMODE_10GKR) {
        /* Enable AP AN */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x1000, 12, 1, 0x1));
        /* Enable KR Training */
        _xgphy_04_SetRegFieldToWord(cunit_port_ctrl2_rd_val, 0x1, 11, 1, &cunit_port_ctrl2_rd_val);
    }

    /* Turn AMD Off */
    if (prevMacType == XGPHY_04_PORT_MACMODE_10GR_RM_AMD_ON && mode != XGPHY_04_PORT_MACMODE_10GR_RM_AMD_ON) {
        _xgphy_04_SetRegFieldToWord(cunit_port_ctrl2_rd_val, 0x0, 7, 1, &cunit_port_ctrl2_rd_val);
    }

    if (mode == XGPHY_04_PORT_MACMODE_10GR_RM_AMD_ON) {
        _xgphy_04_SetRegFieldToWord(cunit_port_ctrl2_rd_val, 0x1, 7, 1, &cunit_port_ctrl2_rd_val);
    }

    /* Set macIfPowerDown */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf000, 3, 1, (uint16_t)macIfPowerDown));

    if (mode == XGPHY_04_PORT_MACMODE_DXGMII || mode == XGPHY_04_PORT_MACMODE_20G_DXGMII) {
        groupedPortNum = 2; /* set 2 of grouped port */
    } else if (mode == XGPHY_04_PORT_MACMODE_QXGMII || mode == XGPHY_04_PORT_MACMODE_20G_QXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII) {
        groupedPortNum = 4; /* set 4 of grouped port */
    } else {                /* All other modes */
        groupedPortNum = 1; /* Set each port individually */
    }

    /* Set each port individually for other modes */
    portIndex = port + groupedPortNum;
    do {
        portIndex--;

        /* Get Port Control Register */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, portIndex, 31, 0xf001, &cunitPortCtrl));

        /* Set Mac Type with a sw reset */
        _xgphy_04_SetRegFieldToWord(cunitPortCtrl, (mode & 0x7), 0, 3, &cunitPortCtrl); /* Use lower 3 bit to set mode in hardware */
        _xgphy_04_SetRegFieldToWord(cunitPortCtrl, 0x1, 15, 1, &cunitPortCtrl);         /* including C Unit soft reset */

        /* Master and Slave ports all need to be set to 10G/20G */
        if (mode == XGPHY_04_PORT_MACMODE_20G_DXGMII || mode == XGPHY_04_PORT_MACMODE_20G_QXGMII || mode == XGPHY_04_PORT_MACMODE_OXGMII) {
            macMaxIfSpeed = XGPHY_04_MAX_MAC_SPEED_20G;
        } else {
            macMaxIfSpeed = XGPHY_04_MAX_MAC_SPEED_10G;
        }

        /* Readback of 31.F007 is not what was written until after sw reset */
        /* Write accumulate value, then write entire accumulated value to the register without reading it */
        _xgphy_04_SetRegFieldToWord(cunit_port_ctrl2_rd_val, macMaxIfSpeed, 2, 2, &cunit_port_ctrl2_rd_val); /* XGPHY_04_CUNIT_PORT_CTRL2 accumulate */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, portIndex, 31, 0xf007, cunit_port_ctrl2_rd_val));

        /* Apply sw reset to make mode change and to take speed change for DXGMII/QXGMII/OXGMII */
        /* Going in reverse order makes master port be last in the reset chain */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, portIndex, 31, 0xf001, cunitPortCtrl));

        /* Let the T unit firmware pick up any changes to mactypes */
        /* The firmware will do a C unit software reset if this bit is set when it configures the MP-USXGMII modes */
        /* host will see all links go down when this happens in MP-USXGMII mode changes to/from these modes */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, portIndex, 7, 0x800F, 14, 1, 1)); /* Bit self clears by the firmware */
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_pma_software_reset(chip_id, portIndex, 1000));
    } while (portIndex > port);

    return XGPHY_04_ERR_OK;
}

/** @brief                              设置端口的回环模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          speed           速率
  * @param[in]          mode            回环模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetLoopBack(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_port_loopback_t mode)
{
    uint8_t issetloopback = 0;
    
    if(mode.mac_shallow)
        issetloopback = 1;
        
    if(mode.line_shallow)
    {
        if(issetloopback == 1)
            return XGPHY_04_ERR_INPUT;
        else
            issetloopback = 1;
    }
    
    if(mode.mac_deep)
    {
        if(issetloopback == 1)
            return XGPHY_04_ERR_INPUT;
        else
            issetloopback = 1;
    }
    
    if(mode.line_deep)
    {
        if(issetloopback == 1)
            return XGPHY_04_ERR_INPUT;
        else
            issetloopback = 1;
    }
    
    //close all loopback
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x0000, 14, 1, 0x0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, 0xf003, 12, 1, 0x0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc000, 11, 1, 0x0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, 0x1000, 14, 1, 0x0));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8002, 5, 1, 0x0));
    
    if(mode.mac_deep)
    {
        if(speed >= XGPHY_04_PORT_SPEED_2P5G)
        {
            switch(speed)
            {
                case XGPHY_04_PORT_SPEED_10G:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x0));
                    break;
                case XGPHY_04_PORT_SPEED_5G:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x7));
                    break;
                case XGPHY_04_PORT_SPEED_2P5G:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x6));
                    break;
                default:
                    return XGPHY_04_ERR_INPUT;
            }
        }
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x0000, 14, 1, mode.mac_deep));
    }
    
    if(mode.mac_shallow)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, 0xf003, 12, 1, mode.mac_shallow));
    }
    
    if(mode.line_shallow)
    {
        if(speed >= XGPHY_04_PORT_SPEED_2P5G)
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc000, 11, 1, mode.line_shallow));
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8002, 5, 1, mode.line_shallow));
    }
    
    if(mode.line_deep)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, 0x1000, 14, 1, mode.line_deep));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 4, 0xf062, 0, 2, 
            (mode.line_deep == XGPHY_04_ENABLE_ENABLED)?0x3:0x0));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口的回环模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         mode            回环模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetLoopBack(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_loopback_t *mode)
{
    uint16_t val;
    xgphy_04_port_status_t status;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x0000, 14, 1, &val));
    if(val)
        mode->mac_deep = XGPHY_04_ENABLE_ENABLED;
    else
        mode->mac_deep = XGPHY_04_ENABLE_DISABLED;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, 0xf003, 12, 1, &val));
    if(val)
        mode->mac_shallow = XGPHY_04_ENABLE_ENABLED;
    else
        mode->mac_shallow = XGPHY_04_ENABLE_DISABLED;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPortStatus(chip_id, port, &status));
    if(status.speed >= XGPHY_04_PORT_SPEED_2P5G)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 1, 0xc000, 11, 1, &val));
        if(val)
            mode->line_shallow = XGPHY_04_ENABLE_ENABLED;
        else
            mode->line_shallow = XGPHY_04_ENABLE_DISABLED;
            
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, 0x1000, 14, 1, &val));
        if(val)
            mode->line_deep = XGPHY_04_ENABLE_ENABLED;
        else
            mode->line_deep = XGPHY_04_ENABLE_DISABLED;
    }
    else
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8002, 5, 1, &val));
        if(val)
            mode->line_shallow = XGPHY_04_ENABLE_ENABLED;
        else
            mode->line_shallow = XGPHY_04_ENABLE_DISABLED;
            
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 4, 0x2000, 14, 1, &val));
        if(val)
            mode->line_deep = XGPHY_04_ENABLE_ENABLED;
        else
            mode->line_deep = XGPHY_04_ENABLE_DISABLED;
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置sgmii模式下的速率
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          status          各种配置
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetSgmii_1000basex(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_status_t status)
{
    uint16_t bit6, bit13, val, temp = 0;
    
    if(status.speed >= XGPHY_04_PORT_SPEED_2P5G)
        return XGPHY_04_ERR_INPUT;
        
    switch(status.speed)
    {
        case XGPHY_04_PORT_SPEED_10M:
            bit6 = bit13 = 0;
            break;
            
        case XGPHY_04_PORT_SPEED_100M:
            bit6 = 0;
            bit13 = 1;
            break;
            
        case XGPHY_04_PORT_SPEED_1G:
            bit6 = 1;
            bit13 = 0;
            break;
            
        default:
            return XGPHY_04_ERR_INPUT;
    }
    
    if(status.speed <= XGPHY_04_PORT_SPEED_100M)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf001, 0, 3, &val));
        
        if(val == 5)
            return XGPHY_04_ERR_WRONG_RESULT;
    }
    
    _xgphy_04_SetRegFieldFromWord(temp, bit6, 6, 1, &temp);
    _xgphy_04_SetRegFieldFromWord(temp, bit13, 13, 1, &temp);
    
    if(status.duplex)
        _xgphy_04_SetRegFieldFromWord(temp, 1, 8, 1, &temp);
    else
        _xgphy_04_SetRegFieldFromWord(temp, 0, 8, 1, &temp);
        
    //自协商
    if(status.an)
    {
        _xgphy_04_SetRegFieldFromWord(temp, 1, 12, 1, &temp);
        _xgphy_04_SetRegFieldFromWord(temp, 1, 9, 1, &temp);
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 4, 0x2000, temp));
    
    return XGPHY_04_ERR_OK;    
}

/** @brief                              获取sgmii模式下的状态
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         status          各种配置
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetSgmii_1000basex(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_status_t *status)
{
    uint16_t temp = 0;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, 0x2001, &temp));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, 0x2001, &temp));
    
    if(temp & 0x4)
        status->link = XGPHY_04_PORT_LINKUP;
    else
        status->link = XGPHY_04_PORT_LINKDOWN;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 4, 0x2000, &temp));
    
    if(temp & 0x1000)
        status->an = XGPHY_04_PORT_AN_ENABLE;
    else
        status->an = XGPHY_04_PORT_AN_DISABLE;
        
    if(temp & 0x100)
        status->duplex = XGPHY_04_PORT_DUPLEX_FULL;
    else
        status->duplex = XGPHY_04_PORT_DUPLEX_HALF;
        
    if((temp & 0x2040) == 0x40)
        status->speed = XGPHY_04_PORT_SPEED_1G;
    else if((temp & 0x2040) == 0x2000)
        status->speed = XGPHY_04_PORT_SPEED_100M;
    else
        status->speed = XGPHY_04_PORT_SPEED_10M;
        
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取counter
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          speed           接口工作速率
  * @param[in]          whichCounter    counter类型
  * @param[out]         Count           数量
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetCounter(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, xgphy_04_port_counter_t whichCounter, 
    uint64_t *Count)
{
    uint16_t temp;
    uint16_t index = 0;
    
    *Count = 0;
    
    if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
    {
        switch(whichCounter)
        {
            case XGPHY_04_PORT_COUNTER_TX_PACKET:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR1, &temp));
                *Count = temp;
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR2, &temp));
                *Count |= (((uint64_t)temp)<<16);
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXPKTCTR3, &temp));
                *Count |= (((uint64_t)temp)<<32);
                break;
                
            case XGPHY_04_PORT_COUNTER_TX_BYTE:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR1, &temp));
                *Count = temp;
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR2, &temp));
                *Count |= (((uint64_t)temp)<<16);
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_TXBYTCTR3, &temp));
                *Count |= (((uint64_t)temp)<<32);
                break;
                
            case XGPHY_04_PORT_COUNTER_RX_PACKET:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR1, &temp));
                *Count = temp;
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR2, &temp));
                *Count |= (((uint64_t)temp)<<16);
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXPKTCTR3, &temp));
                *Count |= (((uint64_t)temp)<<32);
                break;
                
            case XGPHY_04_PORT_COUNTER_RX_BYTE:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR1, &temp));
                *Count = temp;
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR2, &temp));
                *Count |= (((uint64_t)temp)<<16);
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_RXBYTCTR3, &temp));
                *Count |= (((uint64_t)temp)<<32);
                break;
                
            case XGPHY_04_PORT_COUNTER_RX_ERROR_PACKET:
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR1, &temp));
                *Count = temp;
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR2, &temp));
                *Count |= (((uint64_t)temp)<<16);
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_10G_PKTGEN_ERRCTR3, &temp));
                *Count |= (((uint64_t)temp)<<32);
                break;
                
            default:
                return XGPHY_04_ERR_INPUT;
        }
    }
    else
    {
        //if speed == 10M, need to read counter twice
        if(speed == XGPHY_04_PORT_SPEED_10M)
            index = 0;
        else
            index = 1;
        
        for(; index < 2; index++)
        {
            switch(whichCounter)
            {
                case XGPHY_04_PORT_COUNTER_TX_PACKET:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_TXPKTCTR1, &temp));
                    *Count = temp;
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_TXPKTCTR2, &temp));
                    *Count |= (((uint64_t)temp)<<16);
                    break;
                    
                case XGPHY_04_PORT_COUNTER_TX_BYTE:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_TXBYTCTR1, &temp));
                    *Count = temp;
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_TXBYTCTR2, &temp));
                    *Count |= (((uint64_t)temp)<<16);
                    break;
                    
                case XGPHY_04_PORT_COUNTER_RX_PACKET:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_RXPKTCTR1, &temp));
                    *Count = temp;
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_RXPKTCTR2, &temp));
                    *Count |= (((uint64_t)temp)<<16);
                    break;
                    
                case XGPHY_04_PORT_COUNTER_RX_BYTE:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_RXBYTCTR1, &temp));
                    *Count = temp;
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_RXBYTCTR2, &temp));
                    *Count |= (((uint64_t)temp)<<16);
                    break;
                    
                case XGPHY_04_PORT_COUNTER_RX_ERROR_PACKET:
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_ERRCTR1, &temp));
                    *Count = temp;
                    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, XGPHY_04_TUNIT_PKTGEN_ERRCTR2, &temp));
                    *Count |= (((uint64_t)temp)<<16);
                    break;
                    
                default:
                    return XGPHY_04_ERR_INPUT;
            }
        }
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              清零counter
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          speed           接口工作速率
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_ClearCounter(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed)
{
    uint16_t temp = 0;
    uint16_t temp1 = 0;
    
    if(speed >= XGPHY_04_PORT_SPEED_2P5G)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0xdc90, 1, 1, &temp));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8030, 2, 1, &temp));
        
    //if packet generator is on, can no clear counter
    if(temp)
        return XGPHY_04_ERR_WRONG_RESULT;
        
    if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0xdc90, 4, 1, &temp));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0xdca0, 2, 1, &temp1));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 4, 3, 0x6));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 4, 3, 0x0));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 2, 2, 0x2));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 2, 2, 0x0));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 4, 1, temp));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 2, 1, temp1));
    }
    else
    {
        if(speed == XGPHY_04_PORT_SPEED_10M)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 1, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 0, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 0, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 1, 1, 0x1));
        }
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 0, 1, 0x1));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置led和gpio复用状态
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          led             led编号
  * @param[in]          mode            复用模式
  * @return             XGPHY_04_xxx
  * @note   led 0-2分别只对应1个引脚，led 3有两个引脚，当复用为led模式时，不关心gpio模式设置
  */
int32_t xgphy_04_LedGpioSet(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, 
    xgphy_04_led_gpio_mode_t mode)
{
    uint16_t temp;
    
    temp = mode.led_gpio_mode;
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf015, 3+led*4, 1, temp));
    
    temp = mode.gpio0_mode;
    if(mode.led_gpio_mode == XGPHY_04_GPIO_MODE)
    {
        if(led == XGPHY_04_LED_3)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf014, 7, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf013, 0, 1, temp));
            temp = mode.gpio1_mode;
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf013, 1, 1, temp));
        }
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf013, 8+led, 1, temp));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取设置的led和gpio复用状态
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          led             led编号
  * @param[out]         mode            复用模式
  * @return             XGPHY_04_xxx
  * @note   led 0-2分别只对应1个引脚，led 3有两个引脚，当复用为led模式时，不关心gpio模式设置
  */
int32_t xgphy_04_LedGpioGet(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, 
    xgphy_04_led_gpio_mode_t *mode)
{
    uint16_t temp;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf015, 3+led*4, 1, &temp));
    mode->led_gpio_mode = (xgphy_04_mux_mode_t)temp;
    
    if(temp == 1)
    {
        if(led == XGPHY_04_LED_3)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf013, 1, 1, &temp));
            mode->gpio1_mode = (xgphy_04_gpio_mode_t)temp;
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf013, 0, 1, &temp));
        }
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf013, 8+led, 1, &temp));
            
        mode->gpio0_mode = (xgphy_04_gpio_mode_t)temp;
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              设置或获取gpio状态
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          led             led编号
  * @param[in]          gpio            设置或获取的gpio
  * @param[in]          mode            设置或获取
  * @param[in or out]   data            设置或获取的gpio值
  * @return             XGPHY_04_xxx
  * @note   led 0-2分别只对应1个引脚，led 3有两个引脚。
  *         只有当传入的led编号是3时，gpio参数才起作用。
  *         当gpio为1时，表示设置或获取的是gpio0，当gpio为2时，表示设置或获取的是gpio1，当gpio为3时，表示同时设置或获取gpio0和1。
  *         data的bit 0表示gpio0的值，bit 1表示 gpio1的值。
  */
int32_t xgphy_04_Gpio_Set_Get(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, uint8_t gpio, 
    xgphy_04_gpio_mode_t mode, uint16_t *data)
{
    uint16_t temp;
    
    if(mode == XGPHY_04_GPIO_INPUT)
    {
        if(led == XGPHY_04_LED_3)
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf012, 0, 2, &temp));
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 31, 0xf012, 8+led, 1, &temp));
            
        *data = temp;
    }
    else
    {
        if(led == XGPHY_04_LED_3)
        {
            if(gpio == 1)//set led 3 gpio0 only
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf012, 0, 1, *data));
            else if(gpio == 2)//set led 3 gpio1 only
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf012, 1, 1, *data));
            else if(gpio == 3)//set led 3 gpio0 and gpio1 both
            {
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf012, 0, 1, (*data)&0x1));
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf012, 1, 1, (*data)>>1));
            }
            else
                return XGPHY_04_ERR_INPUT;
        }
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf012, 8+led, 1, *data));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              获取端口设置的mac侧模式
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[out]         mode            设置的模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_LedModeSet(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_led_t led, 
    xgphy_04_led_blink_mode_t blink_mode, xgphy_04_led_solid_mode_t solid_mode)
{
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf020 + led, 8, 5, blink_mode));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xf020 + led, 3, 5, solid_mode));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                              网线长度探测
  * @param[in]          chip_id         芯片编号
  * @param[in]          port            端口号
  * @param[in]          break_link      探测时是否断开up连接
  * @param[out]         terminationCode 探测结果
  * @param[out]         length          探测长度  
  * @return             XGPHY_04_xxx
  * @note   terminationCode[]
  *         0x0 - invalid or incomplete test
  *         0x1 - pair okay, no fault
  *         0x2 - pair open
  *         0x3 - intra pair short
  *         ox4 - inter pair short
  *         0x5 - 0xF - reserved
  */
int32_t xgphy_04_GetCable(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_bool_t break_link, 
    uint8_t terminationCode[], uint8_t length[])
{
    uint16_t regVal,i,mask,regVal2;
    uint16_t timeout = 0;
    
    if(break_link == XGPHY_04_FALSE)
        regVal = (1<<15);
    else
        regVal = ((1<<15) | (1<<12));
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xC00D, regVal));    
    
    while(1)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC00D, &regVal));    
        
        if((regVal & (1<<11)) == 0)
            break;
            
        XGPHY_04_DELAY_MS(10);
        timeout++;
        if(timeout == 200)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xC00D, 0x0));
            return XGPHY_04_ERR_TIMEOUT;
        }
    }
    
    /* finished, so get results */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC00E, &regVal));
    
    for(i = 0, mask = 0x000F; i < 4; i++)
    {
        terminationCode[i] = (uint8_t)((regVal & mask)>>(4*i));
        mask <<= 4;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC00F, &regVal));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC010, &regVal2));
    
    for(i = 0, mask = 0x00FF; i < 2; i++)
    {
        length[i] = (uint8_t)((regVal & mask)>>(8*i));
        length[i+2] = (uint8_t)((regVal2 & mask)>>(8*i)); 
        mask <<= 8;
    }
    
    /* return PHY to normal operating mode */
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xC00D, 0x0));        
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  自协商降档设置
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          downshiftThreshold  开启降档设置后的尝试次数  
  * @param[in]          noEnergyReset       当MDI检测不到能量时，重新启用所有速度
  * @param[in]          downshiftEnable     降档使能
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetDownshift(uint32_t chip_id, xgphy_04_port_t port, uint16_t downshiftThreshold, 
    xgphy_04_bool_t noEnergyReset, xgphy_04_bool_t downshiftEnable)
{
    uint16_t temp;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC034, &temp));
    _xgphy_04_SetRegFieldToWord(temp, (uint16_t)downshiftEnable, 4, 1, &temp);
    _xgphy_04_SetRegFieldToWord(temp, (uint16_t)noEnergyReset, 5, 1, &temp);
    _xgphy_04_SetRegFieldToWord(temp, downshiftThreshold, 0, 4, &temp);
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0xC034, temp));
    
    //enable auto
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, 0x1));
    
    //anRestart
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  获取自协商降档设置
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[out]         downshiftThreshold  开启降档设置后的尝试次数  
  * @param[out]         noEnergyReset       当MDI检测不到能量时，重新启用所有速度
  * @param[out]         downshiftEnable     降档使能
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetDownshift(uint32_t chip_id, xgphy_04_port_t port, uint16_t *downshiftThreshold, 
    xgphy_04_bool_t *noEnergyReset, xgphy_04_bool_t *downshiftEnable)
{
    uint16_t temp;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xC034, &temp));
    
    *downshiftThreshold = temp&0xF;
    
    if(temp & 0x20)
        *noEnergyReset = XGPHY_04_TRUE;
    else
        *noEnergyReset = XGPHY_04_FALSE;
        
    if(temp & 0x10)
        *downshiftEnable = XGPHY_04_TRUE;
    else
        *downshiftEnable = XGPHY_04_FALSE;
        
    return XGPHY_04_ERR_OK;
}

/** @brief                                  获取snr
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[out]         operating           SNR operating margin  
  * @param[out]         minimum             SNR minimum margin
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetSnr(uint32_t chip_id, xgphy_04_port_t port, float operating[], float minimum[])
{
    uint16_t index;
    uint16_t cuLinkStatus, cuSpeed;
    uint16_t op[4] = {0}, min[4] = {0};
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 10, 1, &cuLinkStatus));
    
    if(!cuLinkStatus)
        return XGPHY_04_ERR_WRONG_RESULT;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 3, 0x8008, 14, 2, &cuSpeed));
    if(cuSpeed != 3)
        return XGPHY_04_ERR_WRONG_RESULT;
        
    for(index = 0; index < 4; index++)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0x85+index, op+index));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0x89+index, min+index));
        
        operating[index] = (float) op[index] - 0x8000;
        operating[index] /= 10;
        
        minimum[index] = (float) min[index] - 0x8000;
        minimum[index] /= 10;
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_TunitConfigurePktGeneratorChecker(uint32_t chip_id, xgphy_04_port_t port, 
    xgphy_04_port_speed_t speed, xgphy_04_bool_t readToClear, uint16_t pktPatternControl, xgphy_04_bool_t generateCRCoff,
    uint32_t initialPayload, uint16_t  frameLengthControl, uint16_t numPktsToSend, xgphy_04_bool_t randomIPG, 
    uint16_t ipgDuration, xgphy_04_bool_t clearInitCounters)
{
    if(pktPatternControl > 11 || pktPatternControl == 1)
    {
        XGPHY_04_PRINT("_xgphy_04_TunitConfigurePktGeneratorChecker: incorrect pktPatternControl: %u\n", pktPatternControl);
        return XGPHY_04_ERR_INPUT;
    }
    
    if(frameLengthControl == 6 || frameLengthControl == 7)
    {
        XGPHY_04_PRINT("_xgphy_04_TunitConfigurePktGeneratorChecker: incorrect frameLengthControl: %u\n", frameLengthControl);
        return XGPHY_04_ERR_INPUT;
    }
    
    if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
    {
        if(clearInitCounters)
        {
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc95,0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc90, 0x0103));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc90, 0x0163));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc90, 0x0103));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc90, 0x0100));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdca0, 0x0103));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdca0, 0x010B));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdca0, 0x0103));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdca0, 0x0100));
        }
        
        /* default generator/checker mux control */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc00b, 3, 3, (0x2|0x0)));
        
        /* Disable Packet Generator */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 0, 2, 0x0));
        
        /* Disable Packet Checker */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 0, 2, 0x0));
        
        /* Generator counters ReadToClear */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 4, 1, readToClear));
        
        /* Checker counters ReadToClear   */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 2, 1, readToClear));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc91, 4, 4, (uint16_t)pktPatternControl));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc91, 3, 1, (uint16_t)generateCRCoff));
        
        /* load up initial payload */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc92, (uint16_t)initialPayload));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc93, (uint16_t)(initialPayload>>16)));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc94, frameLengthControl));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc95, numPktsToSend));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc96, 15, 1, randomIPG));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc96, 0, 15, ipgDuration));
    }
    else
    {
        if(clearInitCounters)
        {
            /* clear both generator and checker counters */
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8034, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 1, 2, 0x3));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 0, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 1, 2, 0x0));
        }
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 4, 4, pktPatternControl));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 3, 1, generateCRCoff));
        
        /* load up initial payload */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8031, (uint16_t)initialPayload));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8032, (uint16_t)(initialPayload>>16)));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8033, frameLengthControl));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8034, numPktsToSend));
        
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8035, 15, 1, randomIPG));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8035, 0, 15, ipgDuration));
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_TunitEnablePktGeneratorChecker(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, 
    xgphy_04_bool_t enableGenerator, xgphy_04_bool_t enableChecker)
{
    uint16_t temp = 0;
    
    if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
    {
        if(enableGenerator)
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 0, 2, 0x3));
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdc90, 0, 2, 0x0));
            
        if(enableChecker)
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 0, 2, 0x3));
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0xdca0, 0, 2, 0x0));
    }
    else
    {
        if(enableGenerator)
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc00b, 3, 3, (0x0|0x2)));
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xc00b, 3, 3, 0x0));
            
        temp = (enableGenerator<<1) | enableChecker;
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 3, 0x8030, 1, 2, temp));
    }
    
    return XGPHY_04_ERR_OK;
}

static int32_t _xgphy_04_TunitStartStopPktGenTraffic(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, 
    uint16_t numPktsToSend)
{
    if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0xdc95, numPktsToSend));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 3, 0x8034, numPktsToSend));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  发包
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          speed               速率
  * @param[in]          pkt_len             发送包长
  *                     0000 = 随机包长64-1518 bytes
  *                     0001 = 随机包长64-0x0FFF bytes
  *                     0002 = 随机包长64-0x1FFF bytes 
  *                     0003 = 随机包长64-0x3FFF bytes
  *                     0004 = 随机包长64-0x7FFF bytes
  *                     0005 = 随机包长64-0xFFFF bytes
  *                     0006 to 0007 = 固定64 bytes
                        0008 to FFFF = 固定设置的包长
  * @param[in]          payload             发送报文内容，报文重复32bit内容
  * @param[in]          num                 发送报文数量
                        -0xffff             一直发送
  * @param[in]          enableGenerator     发送使能
  * @param[in]          enableChecker       计数使能
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_Packet_Generate(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, 
    uint16_t pkt_len, uint32_t payload, uint16_t num, xgphy_04_bool_t enableGenerator, xgphy_04_bool_t enableChecker)
{
    xgphy_04_bool_t readToClear = XGPHY_04_FALSE;
    uint16_t  pktPatternControl = 0;
    xgphy_04_bool_t generateCRCoff = XGPHY_04_FALSE;
    uint32_t  initialPayload = payload;
    uint16_t  numPktsToSend;
    xgphy_04_bool_t randomIPG = XGPHY_04_FALSE;
    uint16_t  ipgDuration = 0x1;
    xgphy_04_bool_t clearInitCounters = XGPHY_04_FALSE;
    uint16_t  generatorControl;
    uint16_t  checkerControl;
    uint16_t temp = 1, count = 0;
    
    if(enableGenerator == XGPHY_04_TRUE)
    {
        if((speed == XGPHY_04_PORT_SPEED_10G) || (speed == XGPHY_04_PORT_SPEED_5G) || (speed == XGPHY_04_PORT_SPEED_2P5G))
        {
            numPktsToSend = 0;
            
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitConfigurePktGeneratorChecker(chip_id, port, speed, readToClear, pktPatternControl,
                generateCRCoff, initialPayload, pkt_len, numPktsToSend, randomIPG, ipgDuration, clearInitCounters));
                
            generatorControl = 2;
            checkerControl = 0;
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,  port, 1, 0xc00b, 3, 3, (generatorControl|checkerControl)));   
            
            XGPHY_04_DELAY_MS(1000);
            
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitEnablePktGeneratorChecker(chip_id, port, speed, XGPHY_04_TRUE, enableChecker));
            
            numPktsToSend = 0;
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitStartStopPktGenTraffic(chip_id, port, speed, numPktsToSend));
            numPktsToSend = num;
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitStartStopPktGenTraffic(chip_id, port, speed, numPktsToSend));
        }
        else
        {
            //
            if(xgphy_04_pkt_gen_flag[port] == 0)
            {
                numPktsToSend = 0;
                
                XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitConfigurePktGeneratorChecker(chip_id, port, speed, readToClear, pktPatternControl,
                    generateCRCoff, initialPayload, pkt_len, numPktsToSend, randomIPG, ipgDuration, clearInitCounters));
                    
                XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitEnablePktGeneratorChecker(chip_id, port, speed, XGPHY_04_TRUE, enableChecker));
                
                XGPHY_04_DELAY_MS(100);
                
                xgphy_04_pkt_gen_flag[port] = 1;
            }
            
            generatorControl = 2;
            checkerControl = 0;
            
            XGPHY_04_DELAY_MS(1000);
            
            numPktsToSend = 0;
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitStartStopPktGenTraffic(chip_id, port, speed, numPktsToSend));
            numPktsToSend = num;
            XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitStartStopPktGenTraffic(chip_id, port, speed, numPktsToSend));
            
            while(temp != 0)
            {
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 3, 0x8034, &temp));
                XGPHY_04_DELAY_MS(10);
                count++;
                
                if(count == 100)
                {
                    break;
                }
            }
        }
    }
    else
    {
        xgphy_04_pkt_gen_flag[port] = 0;
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitStartStopPktGenTraffic(chip_id, port, speed, 0));
        XGPHY_04_E_IF_ERROR_RETURN(_xgphy_04_TunitEnablePktGeneratorChecker(chip_id, port, speed, XGPHY_04_FALSE, enableChecker));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  设置信号一致性模式
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          speed               速率
  * @param[in]          testMode            测试模式
  * @param[in]          testFrequency       发送端频率
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetPMATestModes(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed, 
    xgphy_04_test_mode_t testMode, xgphy_04_test_mode_fre_t testFrequency)
{
    uint16_t temp = testMode;
    
    switch(speed)
    {
        case XGPHY_04_PORT_SPEED_1G:
            break; 
        case XGPHY_04_PORT_SPEED_2P5G:
        case XGPHY_04_PORT_SPEED_5G:
        case XGPHY_04_PORT_SPEED_10G:
            if(testMode == XGPHY_04_TESTMODE_OFF || speed == XGPHY_04_PORT_SPEED_10G)
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x0));
            else if (speed == XGPHY_04_PORT_SPEED_2P5G)
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x6));                
            else
                XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, 0x7)); 
                
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 15, 1, 1));
            
            break;
            
        default:
            return XGPHY_04_ERR_INPUT;
    }
    
    XGPHY_04_DELAY_MS(1000);
    
    if(speed == XGPHY_04_PORT_SPEED_1G)
    {
        if(testMode > XGPHY_04_TESTMODE_4)
            return XGPHY_04_ERR_INPUT;
            
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0x0084, 0));
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x8000, 13, 3, testMode));
    }
    else
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 7, 0x8000, 0));
        
        //only XG test mode 4 has testFrequency function
        if(testMode == XGPHY_04_TESTMODE_4)
        {
            temp = testMode<<13;
            temp |= (testFrequency << 10);
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0x0084, temp));
        }
        else
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 1, 0x0084, testMode<<13));
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  设置信号一致性模式
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[out]         speed               速率
  * @param[out]         testMode            测试模式
  * @param[out]         testFrequency       发送端频率
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetPMATestModes(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t *speed, 
    xgphy_04_test_mode_t *testMode, xgphy_04_test_mode_fre_t *testFrequency)
{
    uint16_t valRead;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0x0084, &valRead));
    *testMode = (xgphy_04_test_mode_t)(valRead & 0xE000)>>13;
    *testFrequency = (xgphy_04_test_mode_fre_t)(valRead & 0x1C00)>>10;
    *speed = XGPHY_04_PORT_SPEED_10M;
    
    if(*testMode == XGPHY_04_TESTMODE_OFF)
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x8000, 13, 3, &valRead));
        
        if(valRead != XGPHY_04_TESTMODE_OFF)
        {
            *testMode = (xgphy_04_test_mode_t)valRead;
            *speed = XGPHY_04_PORT_SPEED_1G;
        }
    }
    else
    {
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, XGPHY_04_TUNIT_PMA_PMD_CONTROL, 2, 4, &valRead));
        
        switch(valRead)
        {
            case 0:
                *speed = XGPHY_04_PORT_SPEED_10G;
                break;
                
            case 7:
                *speed = XGPHY_04_PORT_SPEED_2P5G;
                break;
                
            case 6:
                *speed = XGPHY_04_PORT_SPEED_5G;
                break;
                
            default:
                return XGPHY_04_ERR_WRONG_RESULT;
        }
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  设置端口fast retrain模式
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          mode                fast retrain模式
  *                     -NFR(10G/5G/2.5G)
  *                     -10GBASE_T(10G)
  *                     -5GBASE_T(5G)
  *                     -2P5GBASE_T(2.5G)
  * @param[in]          type                信号类型
  * @param[in]          thp_enable          5GBASE-T/10GBSE-T THP Bypass Request使能
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_SetFastRetrain(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_fast_retrain_mode_t mode, 
    xgphy_04_signal_type_t type, uint16_t thp_enable)
{
    uint16_t val;
    val = type;
    
    switch(mode)
    {
        case XGPHY_04_FAST_RETRAIN_MODE_DISABLE:
            //nfr
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x800C, 0, 1, 0x0));
            
            //10g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 1, 1, 0x0));
            //5g 2.5g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 5, 2, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0x0093, 0, 1, 0x0));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0x0093, 1, 2, val));
            
            break;
            
        case XGPHY_04_FAST_RETRAIN_MODE_10GBASE_T:
            //nfr
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x800C, 0, 1, 0x0));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0x0093, 1, 2, val));
            
            //10g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 1, 1, 0x1));
            
            //5g 2.5g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 5, 2, 0x3));
            
            break;
            
        case XGPHY_04_FAST_RETRAIN_MODE_NFR:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, 1, 0x0093, 1, 2,val));
            
            //10g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, 7, 0x0020, 1, 1, 0x0));
            //5g 2.5g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, 7, 0x0020, 5, 2, 0x0));
            //ngbase
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, 1, 0x0093, 0, 1, 0x0));
            
            //nfr
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id,port, 7, 0x800C, 0, 1, 0x1));
            
            break;
            
        case XGPHY_04_FAST_RETRAIN_MODE_BOTH:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0x0093, 1, 2, val));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0x0093, 0, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x800C, 0, 1, 0x1));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 1, 1, 0x1));
            
            //5g 2.5g
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0020, 5, 2, 0x3));
            break;
            
        default:
            return XGPHY_04_ERR_INPUT;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0040, 3, 1, thp_enable));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0040, 2, 1, thp_enable));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 12, 1, 0x1));
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  获取fast retrain状态
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          speed               速率
  * @param[out]         mode                fast retrain模式
  * @param[out]         type                信号类型
  * @param[out]         ld_thp_enable       本端是否支持5GBASE-T/10GBSE-T THP Bypass Request
  * @param[out]         lp_thp_enable       对端是否支持5GBASE-T/10GBSE-T THP Bypass Request
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_GetFastRetrainResolution(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_speed_t speed,
    xgphy_04_fast_retrain_mode_t *mode, xgphy_04_signal_type_t *type, uint16_t *ld_thp_enable, uint16_t *lp_thp_enable)
{
    uint16_t tempResolution;
    uint16_t frResolved;
    uint16_t ld, lp, ldThp, lpThp;
    uint16_t temptype;
    
    *mode= XGPHY_04_FAST_RETRAIN_MODE_DISABLE;
    
    switch(speed)
    {
        case XGPHY_04_PORT_SPEED_10G:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x800d, 10, 3, &tempResolution));
            *mode = (xgphy_04_fast_retrain_mode_t) tempResolution;
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 1, 0x0093, 1, 2, &temptype));
            *type = (xgphy_04_signal_type_t) temptype;
            
            return XGPHY_04_ERR_OK;
            
        case XGPHY_04_PORT_SPEED_2P5G:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0020, 5, 1, &ld));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0021, 3, 1, &lp));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0040, 3, 1, &ldThp));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0041, 3, 1, &lpThp));
            
            *ld_thp_enable = ldThp;
            *lp_thp_enable = lpThp;
            
            frResolved = (ld && lp);
            
            if(frResolved)
                *mode = XGPHY_04_FAST_RETRAIN_MODE_2P5GBASE_T;
            break;
            
        case XGPHY_04_PORT_SPEED_5G:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0020, 6, 1, &ld));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0021, 4, 1, &lp));
            
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0040, 2, 1, &ldThp));
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x0041, 2, 1, &lpThp));
            
            *ld_thp_enable = ldThp;
            *lp_thp_enable = lpThp;
            
            frResolved = (ld && lp);
            
            if(frResolved)
                *mode = XGPHY_04_FAST_RETRAIN_MODE_5GBASE_T;
            break;
            
        default:
            return XGPHY_04_ERR_INPUT;
    }
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 7, 0x800d, 10, 3, &tempResolution));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 1, 0x0093, 1, 2, &temptype));
    *type = (xgphy_04_signal_type_t) temptype;
    
    if((*mode == XGPHY_04_FAST_RETRAIN_MODE_DISABLE) && (tempResolution == XGPHY_04_FAST_RETRAIN_MODE_NFR))
        *mode = XGPHY_04_FAST_RETRAIN_MODE_NFR;
        
    return XGPHY_04_ERR_OK;
}

/** @brief                                  设置端口eee能力
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[in]          speed               支持的速率能力
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_Set_EEE(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t speed)
{
    uint16_t EEE_support_bits = 0;
    
    if(speed.Full_10G == XGPHY_04_TRUE)
        EEE_support_bits |= 0x8;
        
    if(speed.Full_1G == XGPHY_04_TRUE)
        EEE_support_bits |= 0x4;
        
    if(speed.Full_100M == XGPHY_04_TRUE)
        EEE_support_bits |= 0x2;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 7, 0x003C, EEE_support_bits));
    
    EEE_support_bits = 0;
    
    if(speed.Full_5G == XGPHY_04_TRUE)
        EEE_support_bits |= 0x2;
        
    if(speed.Full_2P5G == XGPHY_04_TRUE)
        EEE_support_bits |= 0x1;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_write(chip_id, port, 7, 0x003E, EEE_support_bits));
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 7, 0x0000, 9, 1, 0x1));
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                      设置端口eee参数
  * @param[in]          chip_id                 芯片编号
  * @param[in]          port                    端口号
  * @param[in]          EEE_Mode_Control        eee使能模式
  *                     -XGPHY_04_EEE_MODE_DISABLE 关闭eee功能
  *                     -XGPHY_04_EEE_MODE_ENABLE_NO_LEGACY, 用于能够产生LPI的mac
  *                     -XGPHY_04_EEE_MODE_ENABLE_WITH_LEGACY, 用于不能产生LPI的mac
  *                     
  * @param[in]          XGMII_Enter_Timeout
  *                     - 设置在10G模式下，从开始idle到buffer开始发送低功耗idle的延迟，以微秒为单位. 默认26us.
  *                     设置此值为0或26为默认
  *                     
  * @param[in]          GMII_Enter_Timeou
  *                     -设置在1G模式下，从开始idle到buffer开始发送低功耗idle的延迟，以微秒为单位. 默认18us.
  *                     设置此值为0或18为默认
  *                     
  * @param[in]          MII_Enter_Timeout
  *                     -设置在100M模式下，从开始idle到buffer开始发送低功耗idle的延迟，以微秒为单位. 默认32us.
  *                     设置此值为0或32为默认
  *                     
  * @param[in]          XGMII_Exit_Timeout
  *                     -设置在10G模式下，从接收到的第一帧到buffer发送此帧的延迟，以微秒为单位. 默认8us.
  *                     设置此值为0或8为默认
  *                     如果Use0p5usecResolution作为0.5微秒的timer设置 and that
  *                     10G exit timer为7.5 usec，2.5G exit timer为29.5 usec.
  *                     
  * @param[in]          GMII_Exit_Timeout
  *                     -设置在1G模式下，从接收到的第一帧到buffer发送此帧的延迟，以微秒为单位. 默认18us.
  *                     设置此值为0或18为默认
  *                     
  * @param[in]          MII_Exit_Timeout
  *                     -设置在100M模式下，从接收到的第一帧到buffer发送此帧的延迟，以微秒为单位. 默认32us.
  *                     设置此值为0或32为默认
  *                     
  * @param[in]          IPG_Length
  *                     -当buffer被清空时，帧之间发送的IPG的字节数. 默认为12.
  *                     设置此值为0或12为默认
  *                     
  * @param[in]          Use0p5usecResolution
  *                     -XGPHY_04_FALSE - eee使用1微秒timer的解决方案
  *                     -XGPHY_04_TURE - eee使用0.5微秒timer的解决方案
  *                     指定此参数将在启用EEE时略微降低10G和2.5G速度的延迟.
  *                     当设置此标志时，则将硬件配置为使用此值，
  *                     在这种情况下，10G的XGMII Exit timer将为7.5 usec, 
  *                     2.5G的XGMIIExit timer将为29.5 usec.
  *                     
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_EEEBufferCfg(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_eee_mode_t EEE_Mode_Control,
    uint8_t XGMII_Enter_Timeout, uint8_t GMII_Enter_Timeout, uint8_t MII_Enter_Timeout, uint8_t XGMII_Exit_Timeout, 
    uint8_t GMII_Exit_Timeout, uint8_t MII_Exit_Timeout, uint8_t IPG_Length, xgphy_04_bool_t Use0p5usecResolution)
{
    uint16_t temp, multiplier=1;
    xgphy_04_bool_t lowResSupported = XGPHY_04_FALSE;
    
    if(Use0p5usecResolution == XGPHY_04_FALSE)
        lowResSupported = XGPHY_04_FALSE;
    else
    {
        /* check if this feature is supported */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_GetPhyRegField(chip_id, port, 1, 0xC033, 2, 1, &temp));
        
        if(temp)
        {
            lowResSupported = XGPHY_04_TRUE;
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 3, 1, 1)); /* enable the feature*/            
            multiplier = 2;
        }
    }
    
    if(lowResSupported)
    {
        /* do range checking on all the input parameters to make sure none are too large/will overflow */
        if (XGMII_Enter_Timeout > 127 || 
            GMII_Enter_Timeout > 127 || 
            MII_Enter_Timeout > 127 || 
            XGMII_Exit_Timeout > 127 || 
            GMII_Exit_Timeout > 127 || 
            MII_Exit_Timeout > 127)
        {
            /* the timer value is going to overflow, need to return an error. caller must use 1 usec resolution */
            /* for timer values bigger than 127 */
            return XGPHY_04_ERR_INPUT;
        }
    }
    
    if(XGMII_Enter_Timeout)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 8, 8, ((uint16_t)XGMII_Enter_Timeout)*multiplier));
    else
    {
        /* it was 0, so set it to default */
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 8, 8, 0x1A*multiplier));
    }
    
    if(GMII_Enter_Timeout)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF004, 0, 8, ((uint16_t)GMII_Enter_Timeout)*multiplier));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF004, 0, 8, 0x12*multiplier));
        
    if(GMII_Exit_Timeout)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF006, 0, 8, ((uint16_t)GMII_Exit_Timeout)*multiplier));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF006, 0, 8, 0x12*multiplier));
        
    if(MII_Enter_Timeout)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF004, 8, 8, ((uint16_t)MII_Enter_Timeout)*multiplier));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF004, 8, 8, 0x20*multiplier));
        
    if(MII_Exit_Timeout)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF006, 8, 8, ((uint16_t)MII_Exit_Timeout)*multiplier));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF006, 8, 8, 0x20*multiplier));
        
    if(IPG_Length)
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF005, 0, 8, IPG_Length));
    else
        XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 31, 0xF005, 0, 8, 0xc));
        
    switch(EEE_Mode_Control)
    {
        case XGPHY_04_EEE_MODE_DISABLE:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 0, 2, 0x0));
            break;
            
        case XGPHY_04_EEE_MODE_ENABLE_NO_LEGACY:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 0, 2, 0x2));
            break;
            
        case XGPHY_04_EEE_MODE_ENABLE_WITH_LEGACY:
            XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_SetPhyRegField(chip_id, port, 1, 0xC033, 0, 2, 0x3));
            break;
            
        default:
            return XGPHY_04_ERR_INPUT;
    }
    
    return XGPHY_04_ERR_OK;
}

/** @brief                                  获取端口eee状态
  * @param[in]          chip_id             芯片编号
  * @param[in]          port                端口号
  * @param[out]         speed               本端支持的速率能力
  * @param[out]         lp_speed            对端支持的速率能力
  * @param[out]         enable              eee是否使能
  * @param[out]         mode                eee协商后的模式
  * @return             XGPHY_04_xxx
  * @note   
  */
int32_t xgphy_04_Get_EEE(uint32_t chip_id, xgphy_04_port_t port, xgphy_04_port_phy_ability_t *speed, 
    xgphy_04_port_phy_ability_t *lp_speed, xgphy_04_enable_t *enable, xgphy_04_eee_mode_t *mode)
{
    uint16_t EEE_support_bits = 0;
    uint16_t lp_EEE_support_bits = 0;
    uint16_t val;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 7, 0x003C, &EEE_support_bits));
    
    if(EEE_support_bits & 0x8)
        speed->Full_10G = XGPHY_04_TRUE;
    else
        speed->Full_10G = XGPHY_04_FALSE;
        
    if(EEE_support_bits & 0x4)
        speed->Full_1G = XGPHY_04_TRUE;
    else
        speed->Full_1G = XGPHY_04_FALSE;
        
    if(EEE_support_bits & 0x2)
        speed->Full_100M = XGPHY_04_TRUE;
    else
        speed->Full_100M = XGPHY_04_FALSE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 7, 0x003E, &EEE_support_bits));
    
    if(EEE_support_bits & 0x2)
        speed->Full_5G = XGPHY_04_TRUE;
    else
        speed->Full_5G = XGPHY_04_FALSE;
        
    if(EEE_support_bits & 0x1)
        speed->Full_2P5G = XGPHY_04_TRUE;
    else
        speed->Full_2P5G = XGPHY_04_FALSE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 7, 0x003D, &lp_EEE_support_bits));
    
    if(lp_EEE_support_bits & 0x8)
        lp_speed->Full_10G = XGPHY_04_TRUE;
    else
        lp_speed->Full_10G = XGPHY_04_FALSE;
        
    if(lp_EEE_support_bits & 0x4)
        lp_speed->Full_1G = XGPHY_04_TRUE;
    else
        lp_speed->Full_1G = XGPHY_04_FALSE;
        
    if(lp_EEE_support_bits & 0x2)
        lp_speed->Full_100M = XGPHY_04_TRUE;
    else
        lp_speed->Full_100M = XGPHY_04_FALSE;
        
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 7, 0x003F, &lp_EEE_support_bits));
    
    if(lp_EEE_support_bits & 0x2)
        lp_speed->Full_5G = XGPHY_04_TRUE;
    else
        lp_speed->Full_5G = XGPHY_04_FALSE;
        
    if(lp_EEE_support_bits & 0x1)
        lp_speed->Full_2P5G = XGPHY_04_TRUE;
    else
        lp_speed->Full_2P5G = XGPHY_04_FALSE;
    
    XGPHY_04_E_IF_ERROR_RETURN(xgphy_04_port_register_read(chip_id, port, 1, 0xc033, &val));
    
    if(val & 0x1)
        *mode = XGPHY_04_EEE_MODE_ENABLE_WITH_LEGACY;
    else
        *mode = XGPHY_04_EEE_MODE_ENABLE_NO_LEGACY;
        
    if(val & 0x2)
        *enable = XGPHY_04_ENABLE_ENABLED;
    else
        *enable = XGPHY_04_ENABLE_DISABLED;
        
    return XGPHY_04_ERR_OK;
}

void xgphy_04_SetRegFieldToWord(uint16_t regData, uint16_t bitFieldData, uint8_t fieldOffset, uint8_t fieldLength,
                                        uint16_t *data)
{
    _xgphy_04_SetRegFieldToWord(regData, bitFieldData, fieldOffset, fieldLength, data);
}

void xgphy_04_GetRegFieldFromWord(uint16_t regData, uint8_t fieldOffset, uint8_t fieldLength, uint16_t *data)
{
    _xgphy_04_GetRegFieldFromWord(regData, fieldOffset, fieldLength, data);
}

