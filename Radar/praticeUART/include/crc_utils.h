#ifndef CRC_UTILS_H
#define CRC_UTILS_H

#include <cstdint>
#include <cstddef>

/**
 * @brief CRC8 校验类 (多项式 0x31, 初始值 0xFF)
 *
 * 用于裁判系统帧头校验，覆盖 SOF + LEN + RESERVED 共 4 字节。
 * 算法：查表法，poly = x^8 + x^5 + x^4 + 1
 */
class CRC8Utils {
public:
    /**
     * @brief 计算 CRC8
     * @param data  数据指针
     * @param len   数据长度
     * @param init  初始值 (默认 0xFF)
     * @return      8 位 CRC 值
     */
    static uint8_t calculate(const uint8_t* data, size_t len, uint8_t init = 0xFF);

    /**
     * @brief 验证 CRC8（data 的最后一字节为 CRC，覆盖前 len-1 字节）
     */
    static bool verify(const uint8_t* data, size_t len, uint8_t init = 0xFF);

    /**
     * @brief 添加 CRC8（在 data[len-1] 处写入校验值）
     */
    static void append(uint8_t* data, size_t len, uint8_t init = 0xFF);

private:
    static uint8_t table_[256];
    static bool table_inited_;
    static void initTable();
};

/**
 * @brief CRC16 校验类 (多项式 0x1021, 初始值 0x0000)
 *
 * 用于裁判系统整帧校验，覆盖帧头到数据体的全部字节。
 * 算法：查表法，poly = x^16 + x^12 + x^5 + 1
 */
class CRC16Utils {
public:
    static uint16_t calculate(const uint8_t* data, size_t len, uint16_t init = 0x0000);
    static bool verify(const uint8_t* data, size_t len, uint16_t init = 0x0000);
    static void append(uint8_t* data, size_t len, uint16_t init = 0x0000);

private:
    static uint16_t table_[256];
    static bool table_inited_;
    static void initTable();
};

#endif // CRC_UTILS_H
