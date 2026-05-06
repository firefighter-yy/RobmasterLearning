#ifndef __CAMERA_H
#define __CAMERA_H

#include "../../Common/include/public.h"
#include "CameraApi.h"

#ifndef UsingVideo
/**
 * @brief 相机驱动类
 * 迈德威视驱动程序，提供格式化的OpenCV Mat图像
 */
class MV_Camera
{
public:
    typedef std::shared_ptr<MV_Camera> Ptr; //智能指针类型别名，方便管理相机对象

private:
    int iCameraCounts = 1;                   //相机数量
    int iStatus = -1;                       //状态标识，-1标识没有初始化
    tSdkCameraDevInfo tCameraEnumList[2];   //相机设备列表，最多为两台
    int hCamera = -1;                       //相机句柄
    tSdkCameraCapbility tCapability;        //相机能力描述(分辨率，像素格式等)
    tSdkFrameHead sFrameInfo;               //帧头信息(时间戳，宽高等)
    unsigned char *pFrameBuffer;            //图像数据缓冲区
    unsigned char *pRawDataBuffer;          //原始RAW数据缓冲区

    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");    //spdlog日志记录器
    string CameraConfigPath;                //相机配置文件路径

public:
    bool _openflag = false;                 //相机打开状态

public:
    MV_Camera();                                    //默认构造函数
    MV_Camera(bool Is_init, string config_path);    //带初始化参数的构造函数
    ~MV_Camera();                                   //析构函数，释放资源

    FrameBag read();                //读取一帧图像
    void uninit();                  //反初始化，释放相机资源

    void setExposureTime(int ex = 30);                  //设置曝光时间为30ms
    void setGain(int gain);                             //设置模拟增益
    void saveParam(const char tCameraConfigPath[23]);   //保存相机参数到配置文件
    void disableAutoEx();                               //关闭自动曝光
    int getExposureTime();                              //获得当前曝光时间
    int getAnalogGain();                                //获得当前模拟增益值
};
#endif

/**
 * @brief 相机线程内部类
 * 单独驱动的相机线程内部类，提供接口以获取图像
 */
class CameraThread
{
public:
    typedef std::shared_ptr<CameraThread> Ptr;      //智能指针类型别名

private:
    bool _open = false;                             //相机是否打开
    bool _alive = true;                             //线程是否存活

#ifdef UsingVideo                                   //使用视频文件
    VideoCapture _cap;                              //opencv视频捕获对象
    int frame_counter = 0;                          //帧计数器
    string TestVideoPath;                           //测试视频路径
#else
    MV_Camera::Ptr _cap;                            //迈德威视相机智能指针
#endif

    bool _is_init = false;                          //初始化
    string CameraConfigPath;                        //相机配置文件路径
    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");    //日志记录器

public:
#ifndef UsingVideo
    void openCamera(bool is_init);                  //初始化并打开相机
    void adjustExposure();                          //调整曝光参数
#endif

#ifdef UsingVideo
    CameraThread(string config_path, string video_path);    //相机线程
#else
    CameraThread(string config_path);
#endif

    ~CameraThread();
    void open();                //打开相机
    bool is_open();             //判断是否打开相机
    FrameBag read();            //读取一帧图像
    void release();             //释放相机资源
    void start();               //启动相机线程
    void stop();                //停止相机线程
};

#endif