#ifndef UART_H
#define UART_H

#include "../../Common/include/public.h"
#include "../include/offical_Judge_Handler.h"
#include "../include/GameData.h"
#include "../include/serial.h"
#include "../include/UARTPasser.h"

/**
 * @brief UART
 * 官方裁判系统Demo的C++版本
 */

class UART 
{
public:
    typedef std::shared_ptr<UART> Ptr;

    int ENEMY;

    int buffercnt = 0;
    unsigned char buffer[1000] = {0U};      //接受缓冲区
    unsigned int cmdID = 0;                 //当前命令ID
    int indecode = 0;                       //
    int vulnerable_count = 0;               //易伤计数
    int opprtunity = 0;                     //机会窗口
    int boomerang_target_new = -1;          //新目标ID
    int boomerang_target_before = 0;        //前一帧目标ID
    bool double_flag = false;          //触发双倍易伤标志位
    unsigned char warning_flag;        //预警数据
    UARTPasser myUARTPasser;            //数据传递器
    Offical_Judge_Handler myHandler;    //数据解析器
    game_state Game_state;
    game_result Game_result;
    game_robot_HP Game_robot_HP;
    dart_status Game_dart_status;
    event_data Game_event_data;
    supply_projectile_action Game_supply_projectile_action;
    refree_warning Game_refree_warning;
    dart_remaining_time Game_dart_remaining_time;
    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");

private:
    //浮点转字节
    union FloatAndByte
    {
        float union_float;              //浮点数解释
        unsigned char union_byte[4];    //字节数组解释
    } FAB;

    void FloatToBytes(unsigned char *data, float float_to_byte)
    {
        FAB.union_float = float_to_byte;    //存入浮点数
        for (int i = 0; i < 4; i++)
        {
            data[i] = FAB.union_byte[i];    //取出4个字节
        }
    }

    void Judge_Refresh_Result();        //刷新裁判结果
    void Referee_Game_Result();         //处理比赛结果
    void Referee_event_data();          //处理事件数据
    void Refree_Warning();              //处理警告

    void Referee_Transmit_BetweenCar(unsigned int dataID, unsigned char ReceiverId, unsigned char data[48], MySerial::Ptr ser);     //车辆通信
    void Referee_Transmit_Map(vector<vector<float>> location, MySerial::Ptr ser);                                                   //地图数据
    void Referee_vulnerable_opprtunity(unsigned int judgeID, unsigned int vulnerable_count, MySerial::Ptr ser);                     //发送双倍易伤
    void Referee_Transmit_Warning(unsigned int target, unsigned char warning_flag, MySerial::Ptr ser);                              //发送预警
    void Referee_Transmit_Double(unsigned int target, unsigned int vulnerable_opprtunity_data, MySerial::Ptr ser);                  //易伤机会
    void Warning_Transmit_Robot(MySerial::Ptr ser);           //发送预警

public:
    UART(int ENEMY);
    ~UART();

    void read(MySerial::Ptr ser);       //读取数据
    void write(MySerial::Ptr ser);      //写入数据
};

#endif