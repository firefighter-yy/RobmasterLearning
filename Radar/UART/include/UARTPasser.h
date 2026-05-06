#ifndef UARTPASSER_H
#define UARTPASSER_H

#include "../../Common/include/public.h"

/**
 * @brief UART传递
 * 官方裁判系统Demo的C++版本
 * 负责处理裁判系统数据
 */
class UARTPasser
{
private:
    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");

public:
    int _hp_up[9] = {100, 150, 200, 250, 300, 350, 400, 450, 500};
    int _init_hp[12] = {500};           //初始血量
    int _last_hp[12] = {500};           //上一帧血量
    int _HP[16] = {500};                //当前血量
    int _max_hp[12] = {500};            //最大血量
    bool _set_max_flag = false;
    vector<vector<float>> _robot_location = vector<vector<float>>(6, vector<float>(2, 0.f));        //机器人位置(6个索引表示6个机器人)
    unsigned char warning_flag ;
    int _BO = 0;
    vector<string> _stage = {"NOT START", "PREPARING", "CHECKING", "5S", "PLAYING", "END"};
    int _Now_stage = 0;
    bool _Game_Start_Flag = false;
    bool _Game_End_Flag = false;
    int Remain_time = 1;
    int _HP_thres = 10;
    float _prevent_time[6] = {2.f, 2.f, 2.f, 2.f, 2.f, 2.f};
    float _event_prevent[6] = {0.f};
    int loop_send = 0;
    int vulnerable_opprtunity_data = 0;
    int vulnerable_state = 0;
    int vulnerable_remaining_time = 0;
    int boomerang_target = -1;

public:
    UARTPasser();
    ~UARTPasser();

    int bytes2Int(unsigned char a, unsigned char b);
    float bytesToFloat(unsigned char bytes[]);

    void push_loc(vector<vector<float>> &location);         //储存位置数据
    void push_warning(unsigned char flag);
    vector<vector<float>> get_position();
    unsigned char get_warning();
    void Referee_Update_GameData(unsigned char *buffer);
    void Referee_Robot_HP(unsigned char *buffer);
    BOData One_compete_end();
    bool One_compete_start();
    void Receive_Robot_Data(unsigned char *buffer);
    // void mark_progress(unsigned char *buffer);
    float boomerang_target_value(unsigned char *buffer);
    int vulnerable_opprtunity(unsigned char *buffer);
};

#endif