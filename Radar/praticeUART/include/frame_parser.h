#ifndef FRAME_PARSER_H
#define FRAME_PARSER_H

#include <cstdint>
#include <cstddef>
#include <vector>
#include <functional>
#include <string>

/**
 * @brief 练习4：有限状态机数据解析器
 *
 * 模拟 UART::read() 的解析逻辑，但用状态机替代 counter + if 链。
 *
 * 状态流转图：
 *
 *   WAIT_HEAD ──(byte == 0xA5)──→ LEN_LOW
 *      ↑                              ↓
 *      │                          LEN_HIGH
 *      │                              ↓
 *      │                          RESERVED
 *      │                              ↓
 *      │                         HEADER_CRC8 ──(失败)──→ WAIT_HEAD
 *      │                              ↓ (成功)
 *      │                          CMD_LOW
 *      │                              ↓
 *      │                          CMD_HIGH
 *      │                              ↓
 *      │                          PAYLOAD ←──(反复读 N 字节)
 *      │                              ↓ (读完)
 *      │                         CRC16_LOW
 *      │                              ↓
 *      │                         CRC16_HIGH
 *      │                              ↓
 *      │                    ┌─(CRC16 失败)──→ WAIT_HEAD
 *      │                    │
 *      │              ┌─dispatch──→ WAIT_HEAD
 *      │              │  (CRC16 成功)
 *      └──────────────┘
 *
 * 每个 feedByte() 调用只处理 1 字节，模拟串口逐字节到达。
 */

struct ParsedFrame {
    uint16_t cmd_id = 0;                // 命令码
    std::vector<uint8_t> payload;       // 数据体
    std::vector<uint8_t> raw_buffer;    // 完整原始帧（含帧头）

    bool valid = false;
    std::string error_msg;

    /** @brief 以 hex 打印原始帧 */
    std::string toString();
};

/// 帧解析完成时的回调类型
using FrameCallback = std::function<void(const ParsedFrame&)>;

class FrameParser {
public:
    FrameParser();

    /**
     * @brief 喂入 1 字节，驱动状态机前进
     * @param byte  从串口读取的原始字节
     *
     * 当一帧解析完成且 CRC 校验通过，会调用 onFrame 注册的回调。
     */
    void feedByte(uint8_t byte);

    /** @brief 喂入一段缓冲区（逐个字节送入 feedByte） */
    void feedBuffer(const uint8_t* data, size_t len);

    /** @brief 注册帧回调 */
    void onFrame(FrameCallback cb) { callback_ = std::move(cb); }

    /** @brief 重置解析器状态 */
    void reset();

    /** @brief 获取当前状态名（调试用） */
    std::string stateName() const;

    /** @brief 统计信息 */
    struct Stats {
        int total_frames = 0;       // 成功解析的帧数
        int crc8_errors = 0;        // CRC8 错误次数
        int crc16_errors = 0;       // CRC16 错误次数
        int frame_errors = 0;       // 其他错误
    };
    const Stats& stats() const { return stats_; }

private:
    // ---- 状态枚举 ----
    enum class State : uint8_t {
        WAIT_HEAD,      // 等待帧头 0xA5
        LEN_LOW,        // 读长度低字节
        LEN_HIGH,       // 读长度高字节
        RESERVED,       // 读保留字节
        HEADER_CRC8,    // 读并验证头部 CRC8
        CMD_LOW,        // 读命令码低字节
        CMD_HIGH,       // 读命令码高字节
        PAYLOAD,        // 读数据体
        CRC16_LOW,      // 读 CRC16 低字节
        CRC16_HIGH,     // 读 CRC16 高字节
    };

    State state_;
    std::vector<uint8_t> buffer_;   // 当前帧的累积字节
    uint16_t expected_payload_len_; // 从帧头解出的数据体长度
    uint16_t payload_read_;         // 已读取的数据体字节数
    uint16_t cmd_id_;               // 当前帧的命令码

    FrameCallback callback_;
    Stats stats_;

    void transitionTo(State s);
    void resetBuffer();
    void dispatchFrame();
};

#endif // FRAME_PARSER_H
