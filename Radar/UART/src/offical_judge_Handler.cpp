#include "../include/offical_Judge_Handler.h"

Offical_Judge_Handler::Offical_Judge_Handler()
{
}

Offical_Judge_Handler::~Offical_Judge_Handler()
{
}

unsigned char Offical_Judge_Handler::Get_CRC8_Check_Sum(unsigned char *pchMessage, unsigned int dwLength, unsigned char ucCRC8)
{
    unsigned char ucIndex;
    while (dwLength--)
    {
        //查表法
        ucIndex = ucCRC8 ^ (*pchMessage++);     //异或当前字节
        ucCRC8 = CRC8_TAB[ucIndex];             //查表得到新CRC
    }
    return (ucCRC8);
}

bool Offical_Judge_Handler::Verify_CRC8_Check_Sum(unsigned char *pchMessage, unsigned int dwLength)
{
    unsigned char ucExpected = 0;
    //如果指针为空或者数据长度太短就返回错误
    if ((pchMessage == 0) || (dwLength <= 2))   
        return 0;
    //重新计算CRC(除去最后一个字节)
    ucExpected = Get_CRC8_Check_Sum(pchMessage, dwLength - 1, CRC8_INIT);
    //比较计算出CRC和数据包中的CRC
    return (ucExpected == pchMessage[dwLength - 1]);
}

void Offical_Judge_Handler::Append_CRC8_Check_Sum(unsigned char *pchMessage, unsigned int dwLength)
{
    unsigned char ucCRC = 0;
    if ((pchMessage == 0) || (dwLength <= 2))
        return;
    ucCRC = Get_CRC8_Check_Sum((unsigned char *)pchMessage, dwLength - 1, CRC8_INIT);
    pchMessage[dwLength - 1] = ucCRC;
}

uint16_t Offical_Judge_Handler::Get_CRC16_Check_Sum(uint8_t *pchMessage, uint32_t dwLength, uint16_t wCRC)
{
    uint8_t chData;
    if (pchMessage == NULL)
    {
        return 0xFFFF;
    }
    while (dwLength--)
    {
        chData = *pchMessage++;
        (wCRC) = ((uint16_t)(wCRC) >> 8) ^              //高8位右移，异或查表值
                    wCRC_Table[((uint16_t)(wCRC) ^          //从与计算表中获取值
                        (uint16_t)(chData)) & 0x00ff];      //作为查表索引
    }
    return wCRC;
}

uint32_t Offical_Judge_Handler::Verify_CRC16_Check_Sum(uint8_t *pchMessage, uint32_t dwLength)
{
    uint16_t wExpected = 0;
    if ((pchMessage == NULL) || (dwLength <= 2))
    {
        return false;
    }
    wExpected = Get_CRC16_Check_Sum(pchMessage, dwLength - 2, CRC16_INIT);
    return ((wExpected & 0xff) == pchMessage[dwLength - 2] &&       //低字节匹配
            ((wExpected >> 8) & 0xff) ==pchMessage[dwLength - 1]);  //高字节匹配
}

void Offical_Judge_Handler::Append_CRC16_Check_Sum(uint8_t *pchMessage, uint32_t dwLength)
{
    uint16_t wCRC = 0;
    if ((pchMessage == NULL) || (dwLength <= 2))
    {
        return;
    }
    wCRC = Get_CRC16_Check_Sum((uint8_t *)pchMessage, dwLength - 2, CRC16_INIT);
    pchMessage[dwLength - 2] = (uint8_t)(wCRC & 0x00ff);
    pchMessage[dwLength - 1] = (uint8_t)((wCRC >> 8) & 0x00ff);
}