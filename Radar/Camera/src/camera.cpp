#include "../include/camera.h"

// 使用相机
#ifndef UsingVideo
// unsigned char camera_match_index = (char)0;                  //相机索引号

MV_Camera::MV_Camera()
{
}

MV_Camera::MV_Camera(bool Is_init, string config_path)
{
    //1. 相机配置文件路径
    this->CameraConfigPath = config_path;

    //2. 相机初始化                   
    CameraSdkInit(1);                                       
    
    //3. 枚举相机设备
    this->iStatus = CameraEnumerateDevice(
        this->tCameraEnumList,                              //输出参数：存储枚举到的相机列表 
        &this->iCameraCounts                                //输出参数：存储找到的相机数量
    );

    //4. 检查是否找到相机
    if (this->iCameraCounts == 0)                           
    {
        this->logger->error("No camera found!");            //格式化字符串的日志输出语句
        sleep(1);                                           //等待1秒，避免快速失败重试
        return;
    }

    //5. 尝试初始化相机
    try                                                     
    {
        this->iStatus = CameraInit(
            &this->tCameraEnumList[0],                      //使用第一个找到的相机 
            -1, -1,                                         //使用默认参数
            &this->hCamera                                  //输出参数：相机句柄
        );
        this->logger->info("CameraIniting ...Process");
    }

    catch (const std::exception &e)                         //捕捉初始化过程中的异常
    {
        this->logger->error("CameraInitERROR!{}", e.what());
        sleep(1);
        return;
    }

    //6. 检查初始化是否成功
    if (this->iStatus != CAMERA_STATUS_SUCCESS)             
    {
        this->logger->error("CameraInit Failed!{}", this->iStatus);
        sleep(1);
        return;
    }
    else
    {
        this->logger->info("CameraIniting ...Done");
    }

    //7. 获取相机能力信息
    CameraGetCapability(
        this->hCamera,                          //相机句柄 
        &this->tCapability                      //输出参数：相机能力结构体
    );
    if (!tCapability.sIspCapacity.bMonoSensor)  //如果不是单色传感器
        CameraSetIspOutFormat(
            this->hCamera, 
            CAMERA_MEDIA_TYPE_BGR8              //设置为BGR8格式，Opencv常用格式
        );
    else
    {
        this->logger->error("None suitable camera!");
    }

    //9. 设置触发模式
    CameraSetTriggerMode(
        this->hCamera, 
        0               //0表示连续采集模式
    );

    //10. 加载相机参数配置
    if (Is_init || access(CameraConfigPath.c_str(), F_OK) == 0)         //条件语句：如果是初始化模式或者配置文件存在
        CameraReadParameterFromFile(
            this->hCamera, 
            const_cast<char *>(CameraConfigPath.c_str())                //读取配置文件
        );

    //11. 关闭自动曝光
    CameraSetAeState(
        this->hCamera, 
        0                   //0表示关闭自动曝光
    );

    //12. 开始视频采集
    CameraPlay(this->hCamera);  //让相机开始采集

    //13. 分配图像缓冲区
    int frameBufferSize = this->tCapability.sResolutionRange.iWidthMax 
                        * this->tCapability.sResolutionRange.iHeightMax 
                        * 3;        //宽 * 高 * 3通道(RGB)
                         
    this->pFrameBuffer = CameraAlignMalloc(
        frameBufferSize,            //缓冲区大小
        16                          //16字节对齐，提高内存访问效率
    );

    //14. 初始化完成
    this->logger->info("Camera setup complete");
}

MV_Camera::~MV_Camera()
{
}

FrameBag MV_Camera::read()
{
    //1. 创建返回对象
    FrameBag framebag;

    //2. 检查相机是否已初始化
    if (this->hCamera == -1)
    {
        this->logger->error("No handled camera found!");
        sleep(1);
        return framebag;
    }

    //3. 获得原始图像数据
    CameraGetImageBuffer(this->hCamera,         //相机句柄
        &this->sFrameInfo,                      //输出：图像信息
        &this->pRawDataBuffer,                  //输出：原始数据缓冲区的指针
        200                                     //超出时间
    );
    if (CameraImageProcess(this->hCamera, 
        this->pRawDataBuffer,                   //输入原始数据
        this->pFrameBuffer,                     //输出处理后的数据
        &this->sFrameInfo)                      //图像信息
        != CAMERA_STATUS_SUCCESS)               //检查图像是否处理成功
    {
        this->logger->error("Can not process Image!");
        sleep(1);
        return framebag;                        //返回空的FrameBag
    }

    //5. 创建Opencv Mat对象
    framebag.frame = cv::Mat(
        Size(this->sFrameInfo.iWidth, this->sFrameInfo.iHeight),    //图像尺寸
        CV_8UC3,                                                    //数据类型：8位无符号整型，3通道
        this->pFrameBuffer);                                        //图像数据指针

    //6. 释放图像缓冲区
    CameraReleaseImageBuffer(this->hCamera, this->pRawDataBuffer);
    
    //7. 设置成功标志并返回
    framebag.flag = true;
    return framebag;
}

// 反初始化
void MV_Camera::uninit()
{
    CameraUnInit(this->hCamera);
}

// 曝光时间
void MV_Camera::setExposureTime(int ex)
{
    if (this->hCamera == -1)
        return;
    CameraSetExposureTime(this->hCamera, ex);
}

// 设置增益
void MV_Camera::setGain(int gain)
{
    if (this->hCamera == -1)
        return;
    CameraSetAnalogGain(this->hCamera, gain);
}

// 防止配置文件被意外覆盖
void MV_Camera::saveParam(const char *tCameraConfigPath)
{
    if (access(tCameraConfigPath, F_OK) == 0)
        return;
    if (this->hCamera == -1)
        return;
    CameraSaveParameterToFile(this->hCamera, const_cast<char *>(tCameraConfigPath));
}

// 关闭自动曝光
void MV_Camera::disableAutoEx()
{
    if (this->hCamera == -1)
        return;
    CameraSetAeState(this->hCamera, 0);
}

// 获得曝光时间
int MV_Camera::getExposureTime()
{
    if (this->hCamera == -1)
        return -1;
    double ex;
    CameraGetExposureTime(this->hCamera, &ex);
    return int(ex);
}

// 获得增益值
int MV_Camera::getAnalogGain()
{
    if (this->hCamera == -1)
        return -1;
    int gain;
    CameraGetAnalogGain(this->hCamera, &gain);
    return gain;
}
#endif

// 使用视频
#ifdef UsingVideo
CameraThread::CameraThread(string config_path, string video_path)
{
    this->CameraConfigPath = config_path;
    this->TestVideoPath = video_path;
}
#else
CameraThread::CameraThread(string config_path)
{
    this->CameraConfigPath = config_path;
}
#endif
CameraThread::~CameraThread()
{
}

void CameraThread::start()
{
    while (!this->_open)
    {
        this->open();
    }
}

void CameraThread::stop()
{
    this->_is_init = false;     //标记未初始化
    this->_open = false;        //标记已关闭
    this->_alive = false;       //标记线程结束
    this->release();            //释放资源
}

#ifndef UsingVideo
void CameraThread::openCamera(bool is_init)
{
    bool initFlag = false;
    try
    {
        this->logger->info("Camera opening ...Process");
        this->_cap = std::make_shared<MV_Camera>(is_init, this->CameraConfigPath);
        FrameBag framebag = this->_cap->read();
        if (!framebag.flag)
        {
            this->logger->warn("Camera not inited");
            return;
        }
        framebag = this->_cap->read();      //再读一帧用于预览
        if (!is_init && framebag.flag)
        {
            namedWindow("PREVIEW", WINDOW_NORMAL);
            resizeWindow("PREVIEW", Size(840, 640));
            setWindowProperty("PREVIEW", WND_PROP_TOPMOST, 1);      //窗口置顶
            moveWindow("PREVIEW", 100, 100);                        //窗口位置
            imshow("PREVIEW", framebag.frame);
            int key = waitKey(0);                                   //等待用户按键
            destroyWindow("PREVIEW");
            this->_cap->disableAutoEx();
            if (key == 84 || key == 116)                            //按't'或'T'
                this->adjustExposure();                             //进入曝光调整模式
            this->_cap->saveParam(this->CameraConfigPath.c_str());  //保存参数
        }
        initFlag = true;
        this->logger->info("Camera opening ...Done");
    }
    catch (const std::exception &e)     //捕捉异常
    {
        this->logger->error("CameraThread::openCamera(){}", e.what());
        sleep(1);
        return;
    }
    this->_cap->_openflag = initFlag;
}

void CameraThread::adjustExposure()
{
    namedWindow("EXPOSURE Press Q to Exit", WINDOW_NORMAL);
    resizeWindow("EXPOSURE Press Q to Exit", 1280, 960);
    moveWindow("EXPOSURE Press Q to Exit", 200, 200);
    setWindowProperty("EXPOSURE Press Q to Exit", WND_PROP_TOPMOST, 1);           //置顶
        
    //滑动条1：曝光时间
    createTrackbar("ex", "EXPOSURE Press Q to Exit", 0, 30000);
    setTrackbarPos("ex", "EXPOSURE Press Q to Exit", this->_cap->getExposureTime() != -1 ? this->_cap->getExposureTime() : 0);
    
    //滑动条2：增益
    createTrackbar("gain", "EXPOSURE Press Q to Exit", 0, 256);
    setTrackbarPos("gain", "EXPOSURE Press Q to Exit", this->_cap->getAnalogGain() != -1 ? this->_cap->getAnalogGain() : 0);
    
    //滑动条3：退出控制
    createTrackbar("Quit", "EXPOSURE Press Q to Exit", 0, 1);
    setTrackbarPos("Quit", "EXPOSURE Press Q to Exit", 0);
    
    FrameBag framebag = this->_cap->read();             //获得第一帧
    
    while (framebag.flag &&         //图像有效
           waitKey(1) != 81 &&      //没按'Q'
           waitKey(1) != 113 &&     //没按'q' 
           getTrackbarPos("Quit", "EXPOSURE Press Q to Exit") == 0)     //退出滑动条为0
    {
        // 读取当前滑动条位置并设置到相机
        this->_cap->setExposureTime(getTrackbarPos("ex", "EXPOSURE Press Q to Exit"));
        this->_cap->setGain(getTrackbarPos("gain", "EXPOSURE Press Q to Exit"));
        
        //显示当前帧
        imshow("EXPOSURE Press Q to Exit", framebag.frame);
        
        //获得下一帧
        framebag = this->_cap->read();
        
        //短暂延时
        waitKey(1);
    }
    int ex = this->_cap->getExposureTime();
    int gain = this->_cap->getAnalogGain();
    this->logger->info("Setting Expoure Time {}us", ex);
    this->logger->info("Setting analog gain {}", gain);
    destroyWindow("EXPOSURE Press Q to Exit");
}
#endif

void CameraThread::open()
{
#ifdef UsingVideo
    if (!this->_open)
    {
        if (access(TestVideoPath.c_str(), F_OK) != 0)
        {
            this->logger->error("No video file : {}", TestVideoPath);
            sleep(1);
            return;
        }
        this->_cap = VideoCapture(TestVideoPath);
        this->_open = true;
        if (!this->_is_init && this->_open)
            this->_is_init = true;
    }
#else
    if (!this->_open && this->_alive)
    {
        this->openCamera(this->_is_init);
        this->_open = this->_cap->_openflag;
        if (!this->_is_init && this->_open)
            this->_is_init = true;
    }
#endif
}

bool CameraThread::is_open()
{
    return this->_open;
}

FrameBag CameraThread::read()
{
    FrameBag framebag;
    if (this->_open && this->_alive)
    {
#ifdef UsingVideo
        this->frame_counter += 1;
        if (this->frame_counter == int(_cap.get(cv::CAP_PROP_FRAME_COUNT)))
        {
            this->frame_counter = 0;
            _cap.set(cv::CAP_PROP_POS_FRAMES, 0);
        }
        this->_cap.read(framebag.frame);
        framebag.flag = !framebag.frame.empty();
#else
        framebag = this->_cap->read();
#endif
    }
    else if (this->_alive)
    {
        this->logger->warn("Camera closed !");
    }
    if (!framebag.flag && this->_alive)
    {
        this->logger->error("Failed to get frame!");
    }
    return framebag;
}

void CameraThread::release()
{
#ifndef UsingVideo
    this->_cap->uninit();
#endif
    this->_open = false;
}