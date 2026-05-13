#include "protocol_packer.h"
#include "crc_utils.h"
#include <sstream>
#include <iomanip>
#include <cstring>

/* ======================== Packet ======================== */

std::string Packet::toHexString() const {
    std::ostringstream oss;
    oss << std::hex << std::uppercase << std::setfill('0');
    for (size_t i = 0; i < buffer.size(); ++i) {
        oss << std::setw(2) << static_cast<int>(buffer[i]) << " ";
    }
    return oss.str();
}

/* ======================== ProtocolPacker ======================== */

Packet ProtocolPacker::pack(uint16_t cmd_id,
                            const uint8_t* payload,
                            uint16_t payload_len) {
    const size_t header_size = 7;  // SOF + LEN(2) + RES + CRC8 + CMD(2)
    const size_t total_size = header_size + payload_len + 2;  // + CRC16

    Packet pkt;
    pkt.buffer.resize(total_size, 0);

    uint8_t* buf = pkt.buffer.data();

    // 1. SOF
    buf[0] = 0xA5;

    // 2. LEN (小端)
    buf[1] = static_cast<uint8_t>(payload_len & 0xFF);
    buf[2] = static_cast<uint8_t>((payload_len >> 8) & 0xFF);

    // 3. RESERVED
    buf[3] = 0x00;

    // 4. CRC8 — 覆盖 SOF(1) + LEN(2) + RES(1) 共 4 字节
    //    CRC8 存于 buf[4]，所以前 5 字节传入 append
    CRC8Utils::append(buf, 5, 0xFF);

    // 5. CMD (小端)
    buf[5] = static_cast<uint8_t>(cmd_id & 0xFF);
    buf[6] = static_cast<uint8_t>((cmd_id >> 8) & 0xFF);

    // 6. DATA
    if (payload && payload_len > 0) {
        std::memcpy(buf + 7, payload, payload_len);
    }

    // 7. CRC16 — 覆盖整帧 (不含 CRC16 自身)
    //    total 字节中，前 total-2 字节参与计算，后 2 字节存结果
    CRC16Utils::append(buf, total_size, 0x0000);

    return pkt;
}

/* ==================== 便捷打包 ==================== */

Packet ProtocolPacker::packGameStatus(uint8_t stage, uint16_t remain_time) {
    uint8_t payload[3];
    payload[0] = stage;
    payload[1] = static_cast<uint8_t>(remain_time & 0xFF);
    payload[2] = static_cast<uint8_t>((remain_time >> 8) & 0xFF);
    return pack(CmdID::GAME_STATUS, payload, 3);
}

Packet ProtocolPacker::packRobotHP(const uint16_t hp[16]) {
    uint8_t payload[32];
    for (int i = 0; i < 16; ++i) {
        payload[i * 2]     = static_cast<uint8_t>(hp[i] & 0xFF);
        payload[i * 2 + 1] = static_cast<uint8_t>((hp[i] >> 8) & 0xFF);
    }
    return pack(CmdID::ROBOT_HP, payload, 32);
}

Packet ProtocolPacker::packWarning(uint8_t level, uint8_t robot_id) {
    uint8_t payload[2] = {level, robot_id};
    return pack(CmdID::WARNING, payload, 2);
}

Packet ProtocolPacker::packRadarPosition(const float positions[6][2]) {
    uint8_t payload[48];
    for (int i = 0; i < 6; ++i) {
        // 将 float 按 4 字节小端存入
        uint32_t x_bits, y_bits;
        std::memcpy(&x_bits, &positions[i][0], sizeof(float));
        std::memcpy(&y_bits, &positions[i][1], sizeof(float));
        int off = i * 8;
        payload[off + 0] = static_cast<uint8_t>(x_bits & 0xFF);
        payload[off + 1] = static_cast<uint8_t>((x_bits >> 8) & 0xFF);
        payload[off + 2] = static_cast<uint8_t>((x_bits >> 16) & 0xFF);
        payload[off + 3] = static_cast<uint8_t>((x_bits >> 24) & 0xFF);
        payload[off + 4] = static_cast<uint8_t>(y_bits & 0xFF);
        payload[off + 5] = static_cast<uint8_t>((y_bits >> 8) & 0xFF);
        payload[off + 6] = static_cast<uint8_t>((y_bits >> 16) & 0xFF);
        payload[off + 7] = static_cast<uint8_t>((y_bits >> 24) & 0xFF);
    }
    return pack(CmdID::RADAR_POSITION, payload, 48);
}
