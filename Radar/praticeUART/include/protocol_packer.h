#ifndef PROTOCOL_PACKER_H
#define PROTOCOL_PACKER_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>

/**
 * @brief 练习3：协议帧组包
 *
 * 裁判系统数据帧格式（与 UART 模块一致）：
 * ┌─────────┬────────┬──────────┬──────┬───────┬──────────┬────────┐
 * │ SOF(1)  │ LEN(2) │ RES(1)  │ CRC8 │ CMD  │ DATA(N)  │ CRC16 │
 * │  0xA5   │小端长度 │  0x00   │头校验│ 小端  │  数据体  │整帧校验│
 * └─────────┴────────┴──────────┴──────┴───────┴──────────┴────────┘
 *  字节偏移: 0        1-2       3      4      5-6        7..6+N   7+N..8+N
 *
 * 帧头固定 7 字节，尾部 CRC16 固定 2 字节。
 * CRC8 覆盖 SOF+LEN+RES 共 4 字节。
 * CRC16 覆盖 帧头+DATA 共 7+N 字节。
 */

// 常用命令码
namespace CmdID {
    constexpr uint16_t GAME_STATUS    = 0x0001;   // 比赛状态
    constexpr uint16_t GAME_RESULT    = 0x0002;   // 比赛结果
    constexpr uint16_t ROBOT_HP       = 0x0003;   // 机器人血量
    constexpr uint16_t EVENT_DATA     = 0x0101;   // 场地事件
    constexpr uint16_t WARNING        = 0x0104;   // 裁判警告
    constexpr uint16_t DART_STATUS    = 0x0105;   // 飞镖状态
    constexpr uint16_t RADAR_POSITION = 0x0201;   // 雷达位置 (自定义)
    constexpr uint16_t WARNING_INFO   = 0x0202;   // 预警信息 (自定义)
}

/// 打包完成的帧，buffer 包含完整数据（含帧头和 CRC16）
struct Packet {
    std::vector<uint8_t> buffer;

    /** @brief 以 hex 字符串形式打印整帧 */
    std::string toHexString() const;

    /** @brief 获取帧总长度 */
    size_t totalLen() const { return buffer.size(); }

    /** @brief 获取数据体长度（不含帧头 7B 和尾部 CRC16 2B） */
    size_t payloadLen() const { return totalLen() > 9 ? totalLen() - 9 : 0; }
};

class ProtocolPacker {
public:
    /**
     * @brief 通用组包函数
     * @param cmd_id    命令码
     * @param payload   数据体指针
     * @param payload_len 数据体长度
     * @return 完整的数据帧
     *
     * 步骤：
     *  1. 分配缓冲区 (7 + payload_len + 2) 字节
     *  2. 填入 SOF(0xA5), LEN, RES(0x00)
     *  3. 计算并填入 CRC8（覆盖前 4 字节）
     *  4. 填入 CMD
     *  5. 填入 DATA
     *  6. 计算并填入 CRC16（覆盖 帧头+DATA）
     */
    static Packet pack(uint16_t cmd_id,
                       const uint8_t* payload,
                       uint16_t payload_len);

    // ---------- 便捷打包函数 ----------

    /** @brief 比赛状态: stage(1B) + remain_time(2B) = 3B */
    static Packet packGameStatus(uint8_t stage, uint16_t remain_time);

    /** @brief 机器人血量: hp[16] × uint16_t = 32B */
    static Packet packRobotHP(const uint16_t hp[16]);

    /** @brief 裁判警告: level(1B) + robot_id(1B) = 2B */
    static Packet packWarning(uint8_t level, uint8_t robot_id);

    /** @brief 雷达位置: 6 个机器人 × (x,y) float × 4B = 48B */
    static Packet packRadarPosition(const float positions[6][2]);
};

#endif // PROTOCOL_PACKER_H
