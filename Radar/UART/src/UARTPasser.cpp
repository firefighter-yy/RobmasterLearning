#include "../include/UARTPasser.h"

UARTPasser::UARTPasser()
{
}

UARTPasser::~UARTPasser()
{
}

int UARTPasser::bytes2Int(unsigned char a, unsigned char b)
{
    return (0x0000 | a) | (b << 8);
}

float UARTPasser::bytesToFloat(unsigned char bytes[])
{
    return *((float *)bytes);
}

void UARTPasser::push_loc(vector<vector<float>> &location)        //传输位置信息
{
    this->_robot_location.swap(location);   //使用swap交换内部指针，不拷贝数据
}

void UARTPasser::push_warning(unsigned char flag)                 //传输预警信息
{
    this->warning_flag = flag;
}

vector<vector<float>> UARTPasser::get_position()                   //获取位置信息
{
    return this->_robot_location;
}

unsigned char UARTPasser::get_warning()                            //获取预警数据
{
    return this->warning_flag;
}

void UARTPasser::Referee_Update_GameData(unsigned char *buffer)    //比赛状态数据
{
    if (this->_Now_stage < 2 && ((buffer[7] >> 4) == 2 || (buffer[7] >> 4) == 3 || (buffer[7] >> 4) == 4))
    {
        this->_Game_Start_Flag = true;
        this->_set_max_flag = true;
        this->Remain_time = 420;
        this->logger->critical("GAME START !");
    }
    if (this->_Now_stage < 5 && (buffer[7] >> 4) == 5)
    {
        this->_Game_End_Flag = true;
        this->logger->critical("GAME FINISH !");
        for (int i = 0; i < 12; ++i)
        {
            this->_max_hp[i] = this->_init_hp[i];
        }
        this->Remain_time = 0;
    }
    this->_Now_stage = buffer[7] >> 4;
}

void UARTPasser::Referee_Robot_HP(unsigned char *buffer)           //机器人血量数据
{
    for (int i = 0; i < 16; ++i)
    {
        this->_HP[i] = this->bytes2Int(buffer[(i + 4) * 2 - 1], buffer[(i + 4) * 2]);
    }
}

BOData UARTPasser::One_compete_end()                               //比赛结束(未启用)
{
    BOData temp;
    if (this->_Game_End_Flag)
    {
        this->_Game_End_Flag = false;
        ++this->_BO;
        temp.GameEndFlag = true;
        temp.remainBO = this->_BO - MAXBO;
    }
    return temp;
}

bool UARTPasser::One_compete_start()                               //比赛开始(未启用)
{
    if (this->_Game_Start_Flag)
    {
        this->_Game_Start_Flag = false;
        return true;
    }
    else
        return false;
}

void UARTPasser::Receive_Robot_Data(unsigned char *buffer)         //机器人间交互信息
{
    if ((0x0000 | buffer[7]) | ((buffer[8] << 8) == 0x0200))
        this->logger->debug("Receive_Robot_Data");
}

float UARTPasser::boomerang_target_value(unsigned char *buffer)    //获取飞镖目标数据
{
    this->boomerang_target = buffer[8] % 4;
    return boomerang_target;
}

int UARTPasser::vulnerable_opprtunity(unsigned char *buffer)      //判断该状态是否可以施加易伤buff
{
    this->vulnerable_opprtunity_data = buffer[7];
    this->vulnerable_remaining_time = vulnerable_opprtunity_data % 4;
    this->vulnerable_state = (vulnerable_opprtunity_data - vulnerable_remaining_time) / 4;
    if (vulnerable_state == 0 && vulnerable_remaining_time >= 1)
        return vulnerable_remaining_time;
    else
        return 0;
}