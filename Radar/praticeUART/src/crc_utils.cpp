#include "crc_utils.h"
#include <cstring>

/* ======================== CRC8 ======================== */

uint8_t CRC8Utils::table_[256];
bool CRC8Utils::table_inited_ = false;

void CRC8Utils::initTable() {
    // 生成 CRC8 查找表
    // 多项式 0x31 = x^8 + x^5 + x^4 + 1
    for (int i = 0; i < 256; ++i) {
        uint8_t crc = static_cast<uint8_t>(i);
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x80)
                crc = static_cast<uint8_t>((crc << 1) ^ 0x31);
            else
                crc = static_cast<uint8_t>(crc << 1);
        }
        table_[i] = crc;
    }
    table_inited_ = true;
}

uint8_t CRC8Utils::calculate(const uint8_t* data, size_t len, uint8_t init) {
    if (!table_inited_) initTable();
    uint8_t crc = init;
    for (size_t i = 0; i < len; ++i) {
        crc = table_[crc ^ data[i]];
    }
    return crc;
}

bool CRC8Utils::verify(const uint8_t* data, size_t len, uint8_t init) {
    // 最后一字节是存着的 CRC8，覆盖前 len-1 字节
    if (len < 2) return false;
    uint8_t expected = calculate(data, len - 1, init);
    return expected == data[len - 1];
}

void CRC8Utils::append(uint8_t* data, size_t len, uint8_t init) {
    if (len < 2) return;
    data[len - 1] = calculate(data, len - 1, init);
}

/* ======================== CRC16 ======================== */

uint16_t CRC16Utils::table_[256];
bool CRC16Utils::table_inited_ = false;

void CRC16Utils::initTable() {
    // 生成 CRC16 查找表
    // 多项式 0x1021 = x^16 + x^12 + x^5 + 1
    for (int i = 0; i < 256; ++i) {
        uint16_t crc = static_cast<uint16_t>(i << 8);
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x8000)
                crc = static_cast<uint16_t>((crc << 1) ^ 0x1021);
            else
                crc = static_cast<uint16_t>(crc << 1);
        }
        table_[i] = crc;
    }
    table_inited_ = true;
}

uint16_t CRC16Utils::calculate(const uint8_t* data, size_t len, uint16_t init) {
    if (!table_inited_) initTable();
    uint16_t crc = init;
    for (size_t i = 0; i < len; ++i) {
        uint8_t idx = static_cast<uint8_t>((crc >> 8) ^ data[i]);
        crc = static_cast<uint16_t>((crc << 8) ^ table_[idx]);
    }
    return crc;
}

bool CRC16Utils::verify(const uint8_t* data, size_t len, uint16_t init) {
    // 最后 2 字节是 CRC16
    if (len < 3) return false;
    uint16_t expected = calculate(data, len - 2, init);
    uint16_t stored = static_cast<uint16_t>(data[len - 2])
                    | static_cast<uint16_t>(data[len - 1]) << 8;
    return expected == stored;
}

void CRC16Utils::append(uint8_t* data, size_t len, uint16_t init) {
    if (len < 3) return;
    uint16_t crc = calculate(data, len - 2, init);
    data[len - 2] = static_cast<uint8_t>(crc & 0xFF);
    data[len - 1] = static_cast<uint8_t>((crc >> 8) & 0xFF);
}
