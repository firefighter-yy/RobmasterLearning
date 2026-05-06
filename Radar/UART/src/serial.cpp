#include "../include/serial.h"

MySerial::MySerial()
{
}

MySerial::~MySerial()
{
}

void MySerial::initSerial(std::string sername, std::string password)
{
    //1. 检查串口是否打开
    if (this->fd != -1)         
        return;

    //2. 检查串口设备是否存在
    if (access(sername.c_str(), F_OK) == -1)
    {
        this->logger->warn("Serial :Serial Port Not Found !");
        sleep(1);
        return;
    }

    //3. 获得串口权限
    if (system(("echo " + password + " | sudo -S chmod a+rw " + sername).c_str()) != 0)
    {
        this->logger->error("Serial :Failed to get permission!");
        sleep(1);
        return;
    }

    //4. 打开串口
    this->fd = open(sername.c_str(), O_RDWR | O_NONBLOCK | O_NOCTTY);       //读写模式 | 非阻塞模式 |不将此设备设为控制终端

    //5. 检查是否初始化
    if (this->fd == -1)
    {
        this->logger->error("Serial init failed");
        sleep(1);
        return;
    }

    //6. 设置文件描述符标志
    //       串口的文件描述符   设置文件状态标志       非阻塞模式标志
    if (fcntl(this->fd,         F_SETFL,           FNDELAY) < 0)      //操作文件描述符的属性
        this->logger->error("fcntl failed");
    else
        this->logger->info("fcntl={}", fcntl(this->fd, F_SETFL, FNDELAY));

    //7. 配置串口参数
    tcgetattr(this->fd, &this->options);        //获得当前配置

    // 设置波特率(通信速度)
    cfsetispeed(&this->options, B115200);
    cfsetospeed(&this->options, B115200);

    tcgetattr(this->fd, &this->newstate);       //获取新的配置

    //读取波特率
    this->baud_rate_i = cfgetispeed(&this->newstate);       
    this->baud_rate_o = cfgetospeed(&this->newstate);
    
    //                      忽略调制解调器控制线     使能接受器
    this->options.c_cflag |= (    CLOCAL        |   CREAD);  //控制模式标志
    
    //                      无奇偶校验使能
    this->options.c_cflag &= ~PARENB;       //清除校验使能位

    //INPCK：使能输入奇偶校验
    this->options.c_iflag &= ~INPCK;        //禁用输入奇偶校验检查

    //                      CSTOPB：2位停止位
    this->options.c_cflag &= ~CSTOPB;       //1位停止位

    //CSIZE：数据位掩码。CS5、CS6、CS7、CS8分别代表5-8位数据。先清除掩码，再设置具体值
    this->options.c_cflag &= ~CSIZE;        //清除数据位设置
    this->options.c_cflag |= CS8;           //设置为8位数据

    //c_cc：控制字符
    this->options.c_cc[VTIME] = 150;        //超时时间
    this->options.c_cc[VMIN] = 0;           //最少读取字节数

    /*
    BRKINT：收到BREAK时产生中断信号；
    ICRNL:将回车符(CR)转换为换行符(NL);
    ISTRIP:去除输入字符的第8位(只保留7位);
    IXON:使能软件流控(XON/XOFF)
    */
    this->options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);   //原始数据模式，不进行任何转换

    /*
    ICANON：规范模式（行缓冲）
        清除 = 非规范模式（原始数据模式），立即读取每个字符
    ECHO：回显输入字符
        清除 = 不回显（串口通信不需要回显）
    ECHOE：退格时擦除字符
        规范模式下有用，原始模式不需要
    ISIG：使能信号字符（如Ctrl+C）
        清除 = 不处理信号字符
    */
    this->options.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);     //设置为原始输入模式，适合二进制数据传输
    this->options.c_iflag &= ~(ICRNL | IGNCR);
    
    //OPOST：使能输出模式
    this->options.c_oflag &= ~OPOST;        //输出模式标志：换为原始输出模式

    tcflush(this->fd, TCIOFLUSH);           //清空输入输出缓冲区
    tcsetattr(this->fd, TCSANOW, &this->options);   //立即应用设置
}

bool MySerial::_is_open()
{
    return this->fd != -1;
}

void MySerial::msread(unsigned char buffer[], size_t size)
{
    if(this->_is_open())
        this->rr_num = read(this->fd, buffer, size);
}

void MySerial::mswrite(unsigned char buffer[], size_t size)
{
    if (this->_is_open())
    {
        this->wr_num = write(fd, buffer, size);
        if (this->wr_num < 0)
        {
            this->logger->error("Failed to write to serial port.");
        }
        else
        {
            this->logger->info("Successfully wrote data to serial port.");
            this->logger->info(fd);
            this->logger->info(buffer);
            this->logger->info(size);
        }
    }
    else
    {
        this->logger->error("Serial port is not open.");
    }
}