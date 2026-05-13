/**
 * @file main.cpp
 * @brief 练习5：综合串口调试终端
 *
 * 模拟环境演示：
 *   1. ProtocolPacker 生成裁判系统协议帧
 *   2. FrameParser 用有限状态机逐字节解析
 *   3. 多线程生产-消费模型（模拟串口通信）
 *   4. 实时回调显示解析结果
 *   5. 偶尔注入错误字节，测试状态机恢复能力
 *
 * 编译: g++ -std=c++11 -pthread -o uart_terminal *.cpp
 * 运行: ./uart_terminal
 */

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <csignal>

#include "crc_utils.h"
#include "protocol_packer.h"
#include "frame_parser.h"

// ============================================================
// 1. 线程安全字节队列（模拟串口环形缓冲区）
// ============================================================
class SafeByteQueue {
    std::queue<uint8_t> queue_;
    std::mutex mtx_;
    std::condition_variable cv_;
    std::atomic<bool> stop_{false};

public:
    void push(uint8_t byte) {
        std::lock_guard<std::mutex> lock(mtx_);
        queue_.push(byte);
        cv_.notify_one();
    }

    void push(const uint8_t* data, size_t len) {
        std::lock_guard<std::mutex> lock(mtx_);
        for (size_t i = 0; i < len; ++i)
            queue_.push(data[i]);
        cv_.notify_all();
    }

    uint8_t pop() {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this]{ return !queue_.empty() || stop_.load(); });
        if (stop_.load() && queue_.empty())
            return 0;
        uint8_t byte = queue_.front();
        queue_.pop();
        return byte;
    }

    void stop() { stop_ = true; cv_.notify_all(); }
    bool empty() const { return queue_.empty(); }
};

// ============================================================
// 2. 全局状态
// ============================================================
static SafeByteQueue byte_queue;
static std::atomic<bool> running{true};
static int gen_count = 0;
static int par_ok = 0;
static std::mutex print_mtx;

static void handleSignal(int) {
    running = false;
    byte_queue.stop();
}

// ============================================================
// 3. 帧解释器：将解析后的载荷转成可读字符串
// ============================================================
static std::string interpretPayload(uint16_t cmd_id,
                                     const uint8_t* p, size_t len) {
    std::ostringstream oss;

    switch (cmd_id) {
    case CmdID::GAME_STATUS: {
        if (len < 3) break;
        static const char* stage_names[] = {
            "NOT_START", "PREPARING", "CHECKING", "5S", "PLAYING", "END"
        };
        int s = p[0];
        uint16_t t = static_cast<uint16_t>(p[1])
                   | (static_cast<uint16_t>(p[2]) << 8);
        oss << "stage=" << (s < 6 ? stage_names[s] : "?")
            << "  remain=" << t << "s";
        break;
    }
    case CmdID::ROBOT_HP: {
        if (len < 8) break;
        oss << "HP[";
        for (int i = 0; i < 4; ++i) {
            uint16_t hp = static_cast<uint16_t>(p[i*2])
                        | (static_cast<uint16_t>(p[i*2+1]) << 8);
            oss << hp << (i < 3 ? "," : "");
        }
        oss << "...]";
        break;
    }
    case CmdID::WARNING: {
        if (len < 2) break;
        static const char* lv[] = {"FREE", "WARN", "FOUL"};
        int l = p[0];
        oss << "level=" << (l < 3 ? lv[l] : "?")
            << "  robot_id=" << static_cast<int>(p[1]);
        break;
    }
    case CmdID::RADAR_POSITION: {
        if (len < 48) break;
        oss << "pos[";
        for (int i = 0; i < 3; ++i) {
            float x, y; uint32_t xb, yb;
            int off = i * 8;
            xb = (uint32_t)p[off]     | (uint32_t)p[off+1] << 8
               | (uint32_t)p[off+2] << 16 | (uint32_t)p[off+3] << 24;
            yb = (uint32_t)p[off+4]   | (uint32_t)p[off+5] << 8
               | (uint32_t)p[off+6] << 16 | (uint32_t)p[off+7] << 24;
            memcpy(&x, &xb, 4); memcpy(&y, &yb, 4);
            oss << "(" << std::fixed << std::setprecision(1)
                << x << "," << y << ") ";
        }
        oss << "...]";
        break;
    }
    default:
        break;
    }
    return oss.str();
}

static const char* cmdName(uint16_t id) {
    switch (id) {
    case CmdID::GAME_STATUS:    return "GAME_STATUS";
    case CmdID::GAME_RESULT:    return "GAME_RESULT";
    case CmdID::ROBOT_HP:       return "ROBOT_HP";
    case CmdID::EVENT_DATA:     return "EVENT_DATA";
    case CmdID::WARNING:        return "WARNING";
    case CmdID::DART_STATUS:    return "DART_STATUS";
    case CmdID::RADAR_POSITION: return "RADAR_POSITION";
    case CmdID::WARNING_INFO:   return "WARNING_INFO";
    default:                    return "UNKNOWN";
    }
}

// ============================================================
// 4. 生成线程：模拟裁判系统，发送各种帧
// ============================================================
static void generatorLoop() {
    uint8_t stage = 0;
    uint16_t remain_time = 300;
    uint16_t hp[16];
    for (int i = 0; i < 16; ++i) hp[i] = 500;

    while (running) {
        Packet pkt;
        int type = rand() % 4;

        switch (type) {
        case 0: {
            stage = static_cast<uint8_t>(rand() % 6);
            if (remain_time > 5) remain_time -= static_cast<uint16_t>(rand() % 5);
            pkt = ProtocolPacker::packGameStatus(stage, remain_time);
            break;
        }
        case 1: {
            for (int i = 0; i < 4; ++i)
                if (hp[i] > 20) hp[i] -= static_cast<uint16_t>(rand() % 25);
            pkt = ProtocolPacker::packRobotHP(hp);
            break;
        }
        case 2: {
            uint8_t lv = static_cast<uint8_t>(rand() % 3);
            uint8_t rid = static_cast<uint8_t>(rand() % 6 + 1);
            pkt = ProtocolPacker::packWarning(lv, rid);
            break;
        }
        case 3: {
            float pos[6][2];
            for (int i = 0; i < 6; ++i) {
                pos[i][0] = static_cast<float>(rand() % 800) / 100.0f;
                pos[i][1] = static_cast<float>(rand() % 600) / 100.0f;
            }
            pkt = ProtocolPacker::packRadarPosition(pos);
            break;
        }
        }

        // 从 buffer 中提取 cmd_id
        uint16_t cmd_id = 0;
        if (pkt.buffer.size() >= 7) {
            cmd_id = static_cast<uint16_t>(pkt.buffer[5])
                   | (static_cast<uint16_t>(pkt.buffer[6]) << 8);
        }

        {
            std::lock_guard<std::mutex> lk(print_mtx);
            std::cout << "\033[32m[GEN " << std::setw(2) << ++gen_count
                      << "]\033[0m 0x" << std::hex << std::uppercase
                      << std::setfill('0') << std::setw(4) << cmd_id << std::dec
                      << " " << cmdName(cmd_id)
                      << "  " << pkt.buffer.size() << "B"
                      << "  " << pkt.toHexString().substr(0, 40) << "..."
                      << std::endl;
        }

        // 偶而注入错误字节（测试状态机恢复）
        bool inject_error = (rand() % 10 == 0);   // 10% 概率
        if (inject_error) {
            uint8_t bad = static_cast<uint8_t>(rand());
            byte_queue.push(bad);  // 注入随机字节
            {
                std::lock_guard<std::mutex> lk(print_mtx);
                std::cout << "\033[31m[INJ] 注入错误字节 0x"
                          << std::hex << std::uppercase << std::setfill('0')
                          << std::setw(2) << static_cast<int>(bad)
                          << "\033[0m" << std::endl;
            }
        }

        // 正常帧全部推入队列
        byte_queue.push(pkt.buffer.data(), pkt.buffer.size());

        std::this_thread::sleep_for(
            std::chrono::milliseconds(80 + rand() % 220));
    }
}

// ============================================================
// 5. 解析线程：从队列读取字节，送入状态机
// ============================================================
static void parserLoop() {
    FrameParser parser;

    parser.onFrame([&](const ParsedFrame& f) {
        std::lock_guard<std::mutex> lk(print_mtx);
        std::string desc = interpretPayload(f.cmd_id,
                                            f.payload.data(), f.payload.size());
        std::cout << "\033[34m[PAR " << std::setw(2) << ++par_ok
                  << "]\033[0m ✓ 0x" << std::hex << std::uppercase
                  << std::setfill('0') << std::setw(4) << f.cmd_id << std::dec
                  << " " << cmdName(f.cmd_id)
                  << "  " << f.payload.size() << "B"
                  << (desc.empty() ? "" : "  |  ")
                  << desc
                  << std::endl;
    });

    while (running) {
        uint8_t byte = byte_queue.pop();
        if (!running) break;
        parser.feedByte(byte);
    }

    // 打印最终统计
    const auto& s = parser.stats();
    std::lock_guard<std::mutex> lk(print_mtx);
    std::cout << "\n========== Parser 统计 ==========\n"
              << "  成功帧:    " << s.total_frames << "\n"
              << "  CRC8 错误: " << s.crc8_errors << "\n"
              << "  CRC16 错误:" << s.crc16_errors << "\n"
              << "  帧错误:    " << s.frame_errors << "\n"
              << "================================\n"
              << std::endl;
}

// ============================================================
// 6. 主函数
// ============================================================
int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    std::signal(SIGINT, handleSignal);

    std::cout << "\n============================================\n"
              << "  串口调试终端 — 协议组包 + 状态机解析\n"
              << "============================================\n"
              << "  模拟裁判系统数据收发，Ctrl+C 结束\n"
              << "  偶发注入错误字节以测试状态机恢复\n"
              << "============================================\n"
              << std::endl;

    // 绿色 = 生成/注入  蓝色 = 解析成功  红色 = 错误注入
    std::cout << "  图例: \033[32m[GEN]\033[0m 生成帧  "
              << "\033[34m[PAR]\033[0m 解析帧  "
              << "\033[31m[INJ]\033[0m 错误注入\n"
              << std::endl;

    std::thread gen_th(generatorLoop);
    std::thread par_th(parserLoop);

    gen_th.join();
    byte_queue.stop();  // 确保解析线程退出
    par_th.join();

    std::cout << "\n程序结束。共生成 " << gen_count
              << " 帧，成功解析 " << par_ok << " 帧。\n" << std::endl;
    return 0;
}
