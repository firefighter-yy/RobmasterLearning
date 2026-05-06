#ifndef __GAMEDATA_H
#define __GAMEDATA_H

#include "../../Common/include/public.h"

/**
 * @brief 比赛数据类
 * 官方裁判系统Demo的C++版本
 */
class game_state
{
public:
    unsigned char game_type = 4;                        //比赛类型
    unsigned char game_progress = 4;                    //比赛阶段
    unsigned char stage_remain_time[2] = {0U, 0U};      //阶段剩余时间
};

class game_result       //比赛结果
{
public:
    unsigned char winner = 0U;
};

class game_robot_HP     //机器人血量
{
public:
    unsigned char red_1_robot_HP[2] = {0U, 0U};
    unsigned char red_2_robot_HP[2] = {0U, 0U};
    unsigned char red_3_robot_HP[2] = {0U, 0U};
    unsigned char red_4_robot_HP[2] = {0U, 0U};
    unsigned char red_5_robot_HP[2] = {0U, 0U};
    unsigned char red_7_robot_HP[2] = {0U, 0U};
    unsigned char red_outpost_HP[2] = {0U, 0U};
    unsigned char red_base_HP[2] = {0U, 0U};
    unsigned char blue_1_robot_HP[2] = {0U, 0U};
    unsigned char blue_2_robot_HP[2] = {0U, 0U};
    unsigned char blue_3_robot_HP[2] = {0U, 0U};
    unsigned char blue_4_robot_HP[2] = {0U, 0U};
    unsigned char blue_5_robot_HP[2] = {0U, 0U};
    unsigned char blue_7_robot_HP[2] = {0U, 0U};
    unsigned char blue_outpost_HP[2] = {0U, 0U};
    unsigned char blue_base_HP[2] = {0U, 0U};
};

class dart_status       //飞镖状态
{
public:
    unsigned char dart_belong = 0U;     //飞镖归属
    unsigned char stage_remaining_time[2] = {0U, 0U};       //剩余冷却时间
};

class event_data        //比赛信息
{
public:
    unsigned char event_type[4] = {0U, 0U, 0U, 0U};
};

class supply_projectile_action      //补给弹药
{
public:
    unsigned char supply_projectile_id = 0U;        //补给点
    unsigned char supply_robot_id = 0U;             //补给机器人ID
    unsigned char supply_projectile_step = 0U;      //补给步骤
    unsigned char supply_projectile_num = 0U;       //补给数量
};

class refree_warning    //裁判警告
{
public:
    unsigned char level = 0U;               //警告等级
    unsigned char foul_robot_id = 0U;
};

class dart_remaining_time           //飞镖剩余时间
{
public:
    unsigned char time = 0U;        //飞镖发射倒计时
};

class custom_data0U                 //自定义数据
{
public:
    unsigned char data1[4] = {0U, 0U, 0U, 0U};
    unsigned char data2[4] = {0U, 0U, 0U, 0U};
    unsigned char data3[4] = {0U, 0U, 0U, 0U};
    unsigned char masks = 0U;       //掩码，表示哪些数据有效
};

class graphic_data_struct           //图形数据结构
{
public:
    vector<unsigned char> data;     //图形数据
    int datalength = 0U;            //数据长度
    unsigned char graphic_name[4] = {0U, 0U, 0U, 0U};   //图形名字
    unsigned char operate_tpye[4] = {0U, 0U, 0U, 0U};   //操作类型
    unsigned char graphic_tpye[4] = {0U, 0U, 0U, 0U};   //图形类型
    unsigned char layer[4] = {0U, 0U, 0U, 0U};          //图层
    unsigned char color[4] = {0U, 0U, 0U, 0U};          //颜色
    unsigned char start_angle[4] = {0U, 0U, 0U, 0U};    //起始角度
    unsigned char end_angle[4] = {0U, 0U, 0U, 0U};      //结束角度
    unsigned char width[4] = {0U, 0U, 0U, 0U};          //宽度
    unsigned char start_x[4] = {0U, 0U, 0U, 0U};        //起始X坐标
    unsigned char start_y[4] = {0U, 0U, 0U, 0U};        //起始Y坐标
    unsigned char radius[4] = {0U, 0U, 0U, 0U};         //半径
    unsigned char end_x[4] = {0U, 0U, 0U, 0U};          //终点X坐标
    unsigned char end_y[4] = {0U, 0U, 0U, 0U};          //终点Y坐标

public:
    void Add()
    {
        vector<unsigned char> temp;
        this->data.swap(temp);
        this->datalength = 15;
    };
};

class robot_location        //机器人位置
{
public:
    vector<vector<float>> loc;      //存储位置坐标

public:
    robot_location()
    {
        vector<vector<float>> temp(2, vector<float>(5, 0.f));
        this->loc.swap(temp);
    };

    void push(vector<vector<float>> loc)
    {
        this->loc.swap(loc);
    };
};

#endif