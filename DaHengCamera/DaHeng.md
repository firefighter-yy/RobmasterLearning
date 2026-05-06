# 大恒相机学习

**创建时间**：2026.1.4

**最近更新时间**:2026.1.6

## 学习内容
- 学习标准流程(9步):1.初始化SDK  2.枚举设备  3.打开设备  4.设置参数  5.开始采集  6.获得图像  7停止采集  8.关闭设备  9.释放SDK

- 学习关键**API**:
1. `GXInitLib()`——初始化SDK  `GXInitLib()`——释放SDK；
2. `GXUpdateDeviceList()`——设备发现;
3. `GXOpenDevice()`——连接设备 `GXCloseDevice()`——断开连接；
4. `GXSetFloat()`——设置数值参数(浮点参数)  `GXSetEnum()`——设置选项参数
5. `GXStreamOn`——开始采集  `GXStreamOff()`——停止采集
6. `GXDQBuf()`——图像获取（借缓冲区）   `GXQBuf()`——归还缓冲区

- 编写基本处理流程于**learn1.cpp**
- 理解关于报错需要进行进制转化（将十进制转换为十六进制后进行调试，再将十六进制转换回十进制）
- 需要注意关于每一步的**错误检测**
- 如何采集图像
- 建立编译脚本，提高编译运行效率，简化操作

---
**大致处理流程**
```c++
//1.初始化SDK(打开大门)
GXInitLib();

//2.找到相机(看看有哪些相机)
uint32_t device_count = 0;      //记录找到的相机数量
GXUpdateDeviceList(&device_count, 1000);        //用1秒扫描后将结果输入device_count中

// 3. 连接相机（插上USB线）
GX_DEV_HANDLE camera = nullptr;     //创建一个相机句柄变量并初始化为空(1.防止误用，2.方便检查状体，3.防止重复连接)
GX_OPEN_PARAM open_param = {GX_ACCESS_EXCLUSIVE, GX_OPEN_INDEX, "1"}; //准备“打开方式“(独占访问(控制相机),按序号打开,打开第一个相机(用字符串))
GXOpenDevice(&open_param, &camera);     //执行打开操作(怎么打开(即上行函数)，结果放在哪（本段开头的函数）)

//4.设置参数(调整相机设置)
GXSetEnum(camera,GX_ENUM_ACQUISITION_MODE,GX_ACQ_MODE_CONTINUOUS); //连续模式 (哪个相机，设置什么模式，设置成什么值)
GXSetFloat(camera,GX_FLOAT_EXPOSURE_TIME,10000.0)  //10ms曝光(哪个相机，曝光时间，依据光照设置)
GXSetFloat(camera,GX_FLOAT_GAIN,5.0);  //5dB增益(哪个相机，设置增益，设置增益值)

//5.开始采集(按下录像按钮）
GXStreamOn(camera);

//6.获得图像(读取图像)
GX_FRAME_DATA frame{};        //创建数据结构
frame.pImgBuf= new unsigned char[buffer_size];      //分配图像缓冲区(动态分配)
GXDQBuf(camera,&frame,1000);  //获得一帧图像(哪个相机，帧数据，超时时间(毫秒))，借缓冲区

//处理图像...
//display_image(frame);

GXQBuf(camera,&frame)   //还缓冲区

//7.停止采集(停止录像)
GXStreamOff(camera);

//8.断开连接(拔掉USB线)
GXCloseDevice(camera);

//9.释放SDK(关闭工厂大门)
GXCloseLib();
```
---
#### 常用API参数

**初始化/释放**
- `GX_STATUS GXInitLib()` - 初始化SDK
- `GX_STATUS GXCloseLib()` - 释放SDK

**设备管理**
- `GX_STATUS GXUpdateDeviceList(uint32_t* pnDeviceNum, uint32_t nTimeout)` - 枚举设备
- `GX_STATUS GXOpenDevice(GX_OPEN_PARAM* pOpenParam, GX_DEV_HANDLE* phDevice)` - 打开设备
- `GX_STATUS GXCloseDevice(GX_DEV_HANDLE hDevice)` - 关闭设备

**参数设置**
- `GX_STATUS GXSetEnum(GX_DEV_HANDLE hDevice, GX_FEATURE_ID featureID, int64_t value)` - 设置枚举
- `GX_STATUS GXSetFloat(GX_DEV_HANDLE hDevice, GX_FEATURE_ID featureID, double value)` - 设置浮点
- `GX_STATUS GXSetInt(GX_DEV_HANDLE hDevice, GX_FEATURE_ID featureID, int64_t value)` - 设置整数

**图像采集**
- `GX_STATUS GXStreamOn(GX_DEV_HANDLE hDevice)` - 开始采集
- `GX_STATUS GXStreamOff(GX_DEV_HANDLE hDevice)` - 停止采集
- `GX_STATUS GXDQBuf(GX_DEV_HANDLE hDevice, GX_FRAME_DATA* pFrameData, uint32_t nTimeout)` - 获取图像
- `GX_STATUS GXQBuf(GX_DEV_HANDLE hDevice, GX_FRAME_DATA* pFrameData)` - 归还缓冲区

**常用参数ID**
- `GX_ENUM_ACQUISITION_MODE` - 采集模式
- `GX_FLOAT_EXPOSURE_TIME` - 曝光时间
- `GX_FLOAT_GAIN` - 增益
- `GX_ENUM_TRIGGER_MODE` - 触发模式
---
#### 遇到的困难及解决方法
1. 寻找API（找GXIAPI.h）
2. 启动相机，SDK一直初始化失败 (更改CMake，直接链接SDK原始位置)

##### 使用相机信息
型号: MER-139-210U3C

厂商: Daheng Imaging (大恒图像)

接口: USB3.0