#include "../include/UART.h"

UART::UART(int ENEMY)
{
    this->ENEMY = ENEMY;
}

UART::~UART()
{
}

void UART::Judge_Refresh_Result()
{
    this->logger->debug("Judge_Refresh_Result");
}

void UART::Referee_Game_Result()                                //读取比赛结果
{
    this->Game_result.winner = this->buffer[7];
}

void UART::Referee_event_data()                                 //场地信息读取分割
{
    this->Game_event_data.event_type[0] = this->buffer[7];
    this->Game_event_data.event_type[1] = this->buffer[8];
    this->Game_event_data.event_type[2] = this->buffer[9];
    this->Game_event_data.event_type[3] = this->buffer[10];
}

void UART::Refree_Warning()                                     //裁判系统警告接受功能
{
    this->Game_refree_warning.level = this->buffer[7];
    this->Game_refree_warning.foul_robot_id = this->buffer[8];
}

void UART::Referee_Transmit_BetweenCar(unsigned int dataID, unsigned char ReceiverId, unsigned char data[48], MySerial::Ptr ser)  //给哨兵发送雷达识别的位置信息
{
    unsigned char local_buffer[200];
    local_buffer[0] = 0xA5;             //帧头
    local_buffer[1] = (54) & 0x00ff; // 数据帧中 data 的长度
    local_buffer[2] = ((54) & 0xff00) >> 8;     //数据长度高于8位
    local_buffer[3] = 0;             //保留字段
    local_buffer[4] = this->myHandler.Get_CRC8_Check_Sum(local_buffer, 5 - 1, 0xff);    //CRC8检验
    local_buffer[5] = 0x01;          //命令码低字节
    local_buffer[6] = 0x03;          //命令码高字节

    local_buffer[7] = dataID & 0x00ff;
    local_buffer[8] = (dataID & 0xff00) >> 8;
    if (this->ENEMY)
        local_buffer[9] = 9;
    else
        local_buffer[9] = 109;
    local_buffer[10] = 0;
    local_buffer[11] = ReceiverId;
    local_buffer[12] = 0;
    local_buffer[13] = data[0];
    local_buffer[14] = data[1];
    local_buffer[15] = data[2];
    local_buffer[16] = data[3];
    local_buffer[17] = data[4];
    local_buffer[18] = data[5];
    local_buffer[19] = data[6];
    local_buffer[20] = data[7];
    local_buffer[21] = data[8];
    local_buffer[22] = data[9];
    local_buffer[23] = data[10];
    local_buffer[24] = data[11];
    local_buffer[25] = data[12];
    local_buffer[26] = data[13];
    local_buffer[27] = data[14];
    local_buffer[28] = data[15];
    local_buffer[29] = data[16];
    local_buffer[30] = data[17];
    local_buffer[31] = data[18];
    local_buffer[32] = data[19];
    local_buffer[33] = data[20];
    local_buffer[34] = data[21];
    local_buffer[35] = data[22];
    local_buffer[36] = data[23];
    local_buffer[37] = data[24];
    local_buffer[38] = data[25];
    local_buffer[39] = data[26];
    local_buffer[40] = data[27];
    local_buffer[41] = data[28];
    local_buffer[42] = data[29];
    local_buffer[43] = data[30];
    local_buffer[44] = data[31];
    local_buffer[45] = data[32];
    local_buffer[46] = data[33];
    local_buffer[47] = data[34];
    local_buffer[48] = data[35];
    local_buffer[49] = data[36];
    local_buffer[50] = data[37];
    local_buffer[51] = data[38];
    local_buffer[52] = data[39];
    local_buffer[53] = data[40];
    local_buffer[54] = data[41];
    local_buffer[55] = data[42];
    local_buffer[56] = data[43];
    local_buffer[57] = data[44];
    local_buffer[58] = data[45];
    local_buffer[59] = data[46];
    local_buffer[60] = data[47];
    myHandler.Append_CRC16_Check_Sum(local_buffer, 54 + 9);     //对整个63字节数据包计算并添加CRC16
    unsigned char buffer_tmp_array[54 + 9];
    for (int i = 0; i < 54 + 9; ++i)
        buffer_tmp_array[i] = local_buffer[i];      //复制数据
    ser->mswrite(buffer_tmp_array, 54 + 9);
}

void UART::Referee_Transmit_Map(vector<vector<float>> location, MySerial::Ptr ser)  //向选手小地图发送雷达数据
{
    float x[6], y[6];
    uint16_t x_cm[6], y_cm[6]; 
    for (int ind = 0; ind < 6; ++ind)
    {
        x[ind] = location[ind][0] * 100;        //转换成厘米
        y[ind] = location[ind][1] * 100;
        x_cm[ind] = static_cast<uint16_t>(x[ind]);
        y_cm[ind] = static_cast<uint16_t>(y[ind]);
    }

    unsigned char local_buffer[200];
    local_buffer[0] = 0xA5;  // 同步头（固定起始标志）
    local_buffer[1] = (24) & 0x00ff;  // 数据长度低8位（24字节）
    local_buffer[2] = ((24) & 0xff00) >> 8;  // 数据长度高8位
    local_buffer[3] = 0;  // 保留字段
    local_buffer[4] = this->myHandler.Get_CRC8_Check_Sum(local_buffer, 5 - 1, 0xff);  // CRC8校验和（前5字节）
    local_buffer[5] = 0x05;  // 命令码：雷达发送小地图数据
    local_buffer[6] = 0x03;  // 功能码/版本号（固定）

    local_buffer[7] = x_cm[0] & 0x00ff;   //英雄
    local_buffer[8] = (x_cm[0] & 0xff00) >> 8;
    local_buffer[9] = y_cm[0] & 0x00ff;
    local_buffer[10] = (y_cm[0] & 0xff00) >> 8;

    local_buffer[11] = x_cm[1] & 0x00ff;;  //工程
    local_buffer[12] = (x_cm[1] & 0xff00) >> 8;
    local_buffer[13] = y_cm[1] & 0x00ff;
    local_buffer[14] = (y_cm[1] & 0xff00) >> 8;

    local_buffer[15] = x_cm[2] & 0x00ff;;  //3号步兵
    local_buffer[16] = (x_cm[2] & 0xff00) >> 8;
    local_buffer[17] = y_cm[2] & 0x00ff;
    local_buffer[18] = (y_cm[2] & 0xff00) >> 8;

    local_buffer[19] = x_cm[3] & 0x00ff;;  //4号步兵
    local_buffer[20] = (x_cm[3] & 0xff00) >> 8;
    local_buffer[21] = y_cm[3] & 0x00ff;
    local_buffer[22] = (y_cm[3] & 0xff00) >> 8;

    local_buffer[23] = x_cm[4] & 0x00ff;;  //5号步兵
    local_buffer[24] = (x_cm[4] & 0xff00) >> 8;
    local_buffer[25] = y_cm[4] & 0x00ff;
    local_buffer[26] = (y_cm[4] & 0xff00) >> 8;

    local_buffer[27] = x_cm[5] & 0x00ff;;  //哨兵
    local_buffer[28] = (x_cm[5] & 0xff00) >> 8;
    local_buffer[29] = y_cm[5] & 0x00ff;
    local_buffer[30] = (y_cm[5] & 0xff00) >> 8;

    myHandler.Append_CRC16_Check_Sum(local_buffer, 24 + 9);
    unsigned char buffer_tmp_array[24 + 9];
    for (int i = 0; i < 24 + 9; ++i)
        buffer_tmp_array[i] = local_buffer[i];
    ser->mswrite(buffer_tmp_array, 24 + 9);

    // 调试输出打包后的数据*******************************************************
    // 输出打包后的数据
    for (int i = 0; i < 24 + 9; ++i) {
        printf("0x%02X ", local_buffer[i]);
    }
    printf("\n");
    // 调试输出打包后的数据*******************************************************



}

void UART::Referee_vulnerable_opprtunity(unsigned int judgeID, unsigned int vulnerable_count, MySerial::Ptr ser)  //释放双倍易伤串口信息
{
    unsigned char local_buffer[200];
    local_buffer[0] = 0xA5;
    local_buffer[1] = (7) & 0x00ff; // 数据帧中 data 的长度
    local_buffer[2] = ((7) & 0xff00) >> 8;
    local_buffer[3] = 0;
    local_buffer[4] = this->myHandler.Get_CRC8_Check_Sum(local_buffer, 5 - 1, 0xff);
    local_buffer[5] = 0x01;                      //机器人间交互命令码0x0301
    local_buffer[6] = 0x03;

    local_buffer[7] = 0x21;                      //雷达自主决策指令码0x0121
    local_buffer[8] = 0x01;
    if (this->ENEMY)
        local_buffer[9] = 9;
    else
        local_buffer[9] = 109;
    local_buffer[10] = 0;
    local_buffer[11] = judgeID & 0x00ff;
    local_buffer[12] = (judgeID & 0xff00) >> 8;
    local_buffer[13] = vulnerable_count;         //雷达确认双倍易伤记录点

    myHandler.Append_CRC16_Check_Sum(local_buffer, 7 + 9);
    unsigned char buffer_tmp_array[7 + 9];
    for (int i = 0; i < 7 + 9; ++i)
        buffer_tmp_array[i] = local_buffer[i];
    ser->mswrite(buffer_tmp_array, 7 + 9);
}

void UART::Referee_Transmit_Warning(unsigned int target, unsigned char warning_flag, MySerial::Ptr ser)  //释放预警信息
{
    unsigned char local_buffer[200];
    local_buffer[0] = 0xA5;
    local_buffer[1] = (7) & 0x00ff; // 数据帧中 data 的长度
    local_buffer[2] = ((7) & 0xff00) >> 8;
    local_buffer[3] = 0;
    local_buffer[4] = this->myHandler.Get_CRC8_Check_Sum(local_buffer, 5 - 1, 0xff);
    local_buffer[5] = 0x01;                      //机器人间交互命令码0x0301
    local_buffer[6] = 0x03;

    local_buffer[7] = 0x10;                      //预警通讯指令码0x0210(自定，非裁判系统规定)
    local_buffer[8] = 0x02;
    if (this->ENEMY)
        local_buffer[9] = 9;
    else
        local_buffer[9] = 109;
    local_buffer[10] = 0;
    local_buffer[11] = target & 0x00ff;
    local_buffer[12] = (target & 0xff00) >> 8;
    local_buffer[13] = warning_flag;             //预警信息标志位

    myHandler.Append_CRC16_Check_Sum(local_buffer, 7 + 9);
    unsigned char buffer_tmp_array[7 + 9];
    for (int i = 0; i < 7 + 9; ++i)
        buffer_tmp_array[i] = local_buffer[i];
    ser->mswrite(buffer_tmp_array, 7 + 9);
}

void UART::Referee_Transmit_Double(unsigned int target, unsigned int vulnerable_opprtunity_data, MySerial::Ptr ser)  //释放双倍信息
{
    unsigned char local_buffer[200];
    local_buffer[0] = 0xA5;
    local_buffer[1] = (7) & 0x00ff; // 数据帧中 data 的长度
    local_buffer[2] = ((7) & 0xff00) >> 8;
    local_buffer[3] = 0;
    local_buffer[4] = this->myHandler.Get_CRC8_Check_Sum(local_buffer, 5 - 1, 0xff);
    local_buffer[5] = 0x01;                      //机器人间交互命令码0x0301
    local_buffer[6] = 0x03;

    local_buffer[7] = 0x11;                      //双倍通讯指令码0x0211(自定，非裁判系统规定)
    local_buffer[8] = 0x02;
    if (this->ENEMY)
        local_buffer[9] = 9;
    else
        local_buffer[9] = 109;
    local_buffer[10] = 0;
    local_buffer[11] = target & 0x00ff;
    local_buffer[12] = (target & 0xff00) >> 8;
    local_buffer[13] = vulnerable_opprtunity_data;             //双倍信息标志位 

    myHandler.Append_CRC16_Check_Sum(local_buffer, 7 + 9);
    unsigned char buffer_tmp_array[7 + 9];
    for (int i = 0; i < 7 + 9; ++i)
        buffer_tmp_array[i] = local_buffer[i];
    ser->mswrite(buffer_tmp_array, 7 + 9);
}

void UART::read(MySerial::Ptr ser)                                      //接受信息函数
{
    //逐字节读取
    unsigned char tempBuffer[1];
    ser->msread(tempBuffer, 1);         //一次读1字节
    
    //存入缓冲区
    int s = (int)tempBuffer[0];
    if (this->buffercnt > 50)
        this->buffercnt = 0;
    this->buffer[this->buffercnt] = s;

    //检查帧头
    if (this->buffercnt == 0)
    {
        if (this->buffer[this->buffercnt] != 0xa5)
        {
            this->buffercnt = 0;
            return;
        }
    }
    
    //在第5字节时检验
    if (this->buffercnt == 5)
    {
        if (myHandler.Verify_CRC8_Check_Sum(this->buffer, 5) == 0)
        {
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                buffercnt = 1;
            return;
        }
    }

    //在第7字节时获得命令ID
    if (this->buffercnt == 7)
    {
        this->cmdID = (0x0000 | buffer[5]) | (buffer[6] << 8);        
    }
    if (this->buffercnt == 20 && this->cmdID == 0x0001)      //接收比赛状态
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 20))
        {
            this->myUARTPasser.Referee_Update_GameData(this->buffer);
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;    //重置缓冲区
            return;
        }
    }
    if (this->buffercnt == 10 && this->cmdID == 0x0002)      //接收比赛结果
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 10))
        {
            this->Referee_Game_Result();
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 41 && this->cmdID == 0x0003)      //接收机器人血量
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 41))
        {
            this->myUARTPasser.Referee_Robot_HP(this->buffer);
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 13 && this->cmdID == 0x0101)      //接收场地信息
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 13))
        {
            this->Referee_event_data();
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 12 && this->cmdID == 0x0104)      //接收裁判系统警告信息
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 12))
        {
            this->Refree_Warning();
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 12 && this->cmdID == 0x0105)      //飞镖转换目标触发双倍易伤
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 12))
        {
            
            this->boomerang_target_new = this->myUARTPasser.boomerang_target_value(this->buffer);  //获得飞镖最新目标
            if(this->boomerang_target_new != this->boomerang_target_before)
            {
                this->double_flag = true;                    //双倍易伤标志位
                this->logger->info("Request radar to trigger buff");
                this->boomerang_target_before = this->boomerang_target_new;   //更新本地记录的飞镖目标
            }
            else
            {
                this->double_flag = false;
            }
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 10 && this->cmdID == 0x020C)      //用于雷达标记进度数据
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 15))
        {
            // this->myUARTPasser.mark_progress(this->buffer);
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 10 && this->cmdID == 0x020E)      //雷达资助决策信息同步（易伤）
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 10))
        {
            this->opprtunity = this->myUARTPasser.vulnerable_opprtunity(this->buffer);
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    if (this->buffercnt == 17 && this->cmdID == 0x0301)      //机器人间交互通讯
    {
        if (myHandler.Verify_CRC16_Check_Sum(this->buffer, 17))
        {
            this->myUARTPasser.Receive_Robot_Data(this->buffer);
            this->buffercnt = 0;
            if (this->buffer[this->buffercnt] == 0xa5)
                this->buffercnt = 1;
            return;
        }
    }
    ++this->buffercnt;
}

void UART::write(MySerial::Ptr ser)                                     //发送信息函数
{
    vector<vector<float>> location = myUARTPasser.get_position();
    Referee_Transmit_Map(location, ser);

    unsigned int dataID = 0x0200 + (1 & 0xFF);                          //发送信息至哨兵
    unsigned char receiverId;
    if (this->ENEMY)
        receiverId = 7;      //红方
    else
        receiverId = 107;    //蓝方
    unsigned char data[48];
    vector<vector<float>> positions = myUARTPasser.get_position();
    for (int i = 0; i < 6; ++i)
    {
        unsigned char t_x[4], t_y[4];
        this->FloatToBytes(t_x, positions[i][0]);
        this->FloatToBytes(t_y, positions[i][1]);
        int data_p = i * 8;
        data[data_p + 0] = t_x[0];
        data[data_p + 1] = t_x[1];
        data[data_p + 2] = t_x[2];
        data[data_p + 3] = t_x[3];
        data[data_p + 4] = t_y[0];
        data[data_p + 5] = t_y[1];
        data[data_p + 6] = t_y[2];
        data[data_p + 7] = t_y[3];
    }
    Referee_Transmit_BetweenCar(dataID, receiverId, data, ser);

    unsigned int judgeID = 0x8080;                                     //雷达主动决策(双倍易伤)
    // if (this->double_flag && this->opprtunity > 0)
    // {
    ++this->vulnerable_count;        //雷达确认双倍易伤记录点
    if (this->vulnerable_count >= 3)
    {
        this->vulnerable_count = 1;
    }
    this->Referee_vulnerable_opprtunity(judgeID, this->vulnerable_count, ser);
    // }

    unsigned int target_3;                                            //发送预警信息至操作手
    if (this->ENEMY)
        target_3 = 0x0103;       //红方步兵3
    else
        target_3 = 0x0167;       //蓝方步兵3
    this->warning_flag = myUARTPasser.get_warning();
    Referee_Transmit_Warning(target_3, this->warning_flag, ser);
    
    Referee_Transmit_Double(target_3, this->opprtunity, ser);

    usleep(10000);

}