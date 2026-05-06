#ifndef SERIAL_H
#define SERIAL_H

#include "../../Common/include/public.h"

/**
 * @brief 串口类
 * 用于串口通讯
 */
class MySerial
{
public:
    typedef std::shared_ptr<MySerial> Ptr;

    int fd = -1;                                                            //串口文件描述符
    int flag;                                                              
    int wr_num = 0;
    int rr_num = 0;
    struct termios options, newstate;                                       //串口配置参数
    speed_t baud_rate_i, baud_rate_o;                                       //输入输出波频率
    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");

public:
    MySerial();
    ~MySerial();

    void initSerial(std::string sername, std::string password);             //初始化串口
    bool _is_open();

    void msread(unsigned char buffer[], size_t size);                       //读取数据
    void mswrite(unsigned char buffer[], size_t size);                      //写入数据
};

#endif