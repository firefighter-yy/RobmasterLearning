#include "frame_parser.h"
#include "crc_utils.h"
#include <sstream>
#include <iomanip>
#include <cstring>

/* ==================== ParsedFrame ==================== */

std::string ParsedFrame::toString() {
    std::ostringstream oss;
    oss << "ParsedFrame{cmd=0x" << std::hex << std::uppercase << std::setfill('0')
        << std::setw(4) << cmd_id << std::dec
        << ", len=" << payload.size()
        << ", valid=" << (valid ? "true" : "false");
    if (!error_msg.empty())
        oss << ", error=" << error_msg;
    oss << ", raw=";
    for (size_t i = 0; i < raw_buffer.size() && i < 16; ++i)
        oss << std::hex << std::setfill('0') << std::setw(2)
            << static_cast<int>(raw_buffer[i]) << " ";
    oss << "}";
    return oss.str();
}

/* ==================== FrameParser ==================== */

FrameParser::FrameParser()
    : state_(State::WAIT_HEAD)
    , expected_payload_len_(0)
    , payload_read_(0)
    , cmd_id_(0) {
}

void FrameParser::reset() {
    state_ = State::WAIT_HEAD;
    resetBuffer();
}

void FrameParser::resetBuffer() {
    buffer_.clear();
    expected_payload_len_ = 0;
    payload_read_ = 0;
    cmd_id_ = 0;
}

void FrameParser::transitionTo(State s) {
    state_ = s;
}

void FrameParser::feedByte(uint8_t byte) {
    switch (state_) {

    // ======== WAIT_HEAD: 等待 0xA5 ========
    case State::WAIT_HEAD:
        if (byte == 0xA5) {
            resetBuffer();
            buffer_.push_back(byte);
            transitionTo(State::LEN_LOW);
        }
        // 非 0xA5 直接丢弃
        break;

    // ======== LEN_LOW: 读长度低字节 ========
    case State::LEN_LOW:
        buffer_.push_back(byte);
        expected_payload_len_ = byte;  // 暂存低字节
        transitionTo(State::LEN_HIGH);
        break;

    // ======== LEN_HIGH: 读长度高字节 ========
    case State::LEN_HIGH:
        buffer_.push_back(byte);
        expected_payload_len_ |= static_cast<uint16_t>(byte) << 8;
        transitionTo(State::RESERVED);
        break;

    // ======== RESERVED: 读保留字节 ========
    case State::RESERVED:
        buffer_.push_back(byte);
        transitionTo(State::HEADER_CRC8);
        break;

    // ======== HEADER_CRC8: 验证头部 ========
    case State::HEADER_CRC8:
        buffer_.push_back(byte);
        // CRC8 覆盖前 4 字节，当前 byte 是存着的 CRC8
        if (CRC8Utils::verify(buffer_.data(), buffer_.size(), 0xFF)) {
            transitionTo(State::CMD_LOW);
        } else {
            ++stats_.crc8_errors;
            reset();  // CRC8 失败，回到起始
        }
        break;

    // ======== CMD_LOW: 读命令码低字节 ========
    case State::CMD_LOW:
        buffer_.push_back(byte);
        cmd_id_ = byte;
        transitionTo(State::CMD_HIGH);
        break;

    // ======== CMD_HIGH: 读命令码高字节 ========
    case State::CMD_HIGH:
        buffer_.push_back(byte);
        cmd_id_ |= static_cast<uint16_t>(byte) << 8;

        if (expected_payload_len_ > 0) {
            payload_read_ = 0;
            transitionTo(State::PAYLOAD);
        } else {
            // 无数据体，直接跳到 CRC16
            transitionTo(State::CRC16_LOW);
        }
        break;

    // ======== PAYLOAD: 累积数据体 ========
    case State::PAYLOAD:
        buffer_.push_back(byte);
        ++payload_read_;
        if (payload_read_ >= expected_payload_len_) {
            transitionTo(State::CRC16_LOW);
        }
        break;

    // ======== CRC16_LOW: 读 CRC16 低字节 ========
    case State::CRC16_LOW:
        buffer_.push_back(byte);
        transitionTo(State::CRC16_HIGH);
        break;

    // ======== CRC16_HIGH: 验证并交付 ========
    case State::CRC16_HIGH:
        buffer_.push_back(byte);

        if (CRC16Utils::verify(buffer_.data(), buffer_.size(), 0x0000)) {
            dispatchFrame();
        } else {
            ++stats_.crc16_errors;
        }
        reset();
        break;
    }
}

void FrameParser::feedBuffer(const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        feedByte(data[i]);
    }
}

void FrameParser::dispatchFrame() {
    // 从 buffer 中提取数据体
    // 帧结构: SOF(1) + LEN(2) + RES(1) + CRC8(1) + CMD(2) + DATA(N) + CRC16(2)
    const size_t header_size = 7;  // 前 7 字节是帧头

    ParsedFrame frame;
    frame.cmd_id = cmd_id_;
    frame.valid = true;
    frame.raw_buffer = buffer_;

    if (buffer_.size() > header_size + 2) {
        size_t payload_len = buffer_.size() - header_size - 2;
        frame.payload.assign(buffer_.begin() + header_size,
                             buffer_.begin() + header_size + payload_len);
    }

    ++stats_.total_frames;

    if (callback_) {
        callback_(frame);
    }
}

std::string FrameParser::stateName() const {
    static const char* names[] = {
        "WAIT_HEAD", "LEN_LOW", "LEN_HIGH", "RESERVED",
        "HEADER_CRC8", "CMD_LOW", "CMD_HIGH",
        "PAYLOAD", "CRC16_LOW", "CRC16_HIGH"
    };
    size_t idx = static_cast<size_t>(state_);
    if (idx < sizeof(names) / sizeof(names[0]))
        return names[idx];
    return "UNKNOWN";
}
