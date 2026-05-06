# 海康相机学习

**建立时间**    2026.1.10


**最近更新时间**    2026.10

## 学习内容
- 学习标准流程(9步):1.初始化SDK  2.枚举设备  3.打开设备  4.设置参数  5.开始采集  6.获得图像  7停止采集  8.关闭设备  9.释放SDK
- 关键`API`：
1. `MV_CC_Initialize()`——初始化SDK；`MV_CC_Finalize()——释放SDK`
2. `MV_CC_EnumDevices()`——枚举设备
3. `MV_CC_OpenDevice()`——打开设备;`MV_CC_CloseDevice()`——关闭设备
4. `MV_CC_SetFloatValue()`——设置参数
5. `MV_CC_StartGrabbing()`——开始采集;`MV_CC_StopGrabbing()`——停止采集
6. `MV_CC_GetImageBuffer()`——获取图像

```c++
//1.初始化SDK
MV_CC_Initialize();

//2.枚举设备
MV_CC_DEVICE_INFO_LIST device_list={0};         //记录找到的相机信息
MV_CC_EnumDevice(MV_GIGE_DEVICE|MV_USB_DEVICE,&device_list);    //扫描GigE和USB设备

//3.连接相机并打开
MV_CC_DEV_HANDLE camera_handle=nullptr;         //创建相机权柄并初始化为空：1.防止被误用；2.方便检查状态；3.防止重复连接
MV_CC_CreateHandle(&camera_handle,device_list.pDeviceInfo[0]);      //创建第一个相机句柄
MV_CC_OpenDevice(camera_handle);        //打开设备

//4.设置参数
//设置为连续采集
MV_CC_SetEnumValue(camera_handle,"TriggerMod",0);       //0=off(连续模式)
//设置曝光时间为10ms
MV_CC_SetFloatValue(camera_handle,"ExposureTime",10000.0);
//设置增益5dB
MV_cc_SetFloatValue(camera_handle,"Gain",5.0);
//设置采集帧率30fps
MV_CC_SetFloatValue(camera_handle,"AcquisitionFrameRate",30.0);

//5.开始采集
MV_CC_StarGrabbing(camera_handle);

//6.获得图像
MV_FRAME_OUT frame_data={0};        //创建帧数据结构
MV_CC_GetImageBuffer(camera_handle,&frame_data,1000);       //获取一帧图像；同时借缓冲区(与大恒相机不同，但是也能手动借用缓冲区。具体原因看下面的注释)

//处理图像
//display_image(frame_data.pBufAddr,frame_data.stFrameInfo);

MV_CC_FreeImageBuffer(camera_handle,&frame_data);       //还缓冲区

//7.停止采集
MV_CC_StopGrabbing(camera_handle);

//8.断开连接
MV_CC_CloseDevice(camera_handle);       //关闭设备
MV_CC_DestroyHandle(camera_handel);     //销毁句柄

//9.释放SDK
MV_CC_Finalize();

/*
注释:
 SDK内部大致是这样的结构（简化示意）：
class BufferPool {
    FrameBuffer pool[MAX_BUFFER_COUNT];           // 预分配的缓冲区池
    int available_count;                        // 可用缓冲区计数
    
    FrameBuffer* borrowBuffer() {
        if (available_count > 0) {
            available_count--;
            return &pool[available_count];
        }
        return nullptr;                         // 缓冲区已耗尽
    }
    
    void returnBuffer(FrameBuffer* buffer) {
        available_count++;                      // 归还到池中
    }
};
*/
```
### 常用API参数

1. 采集控制参数:
        
        |参数名|                        |类型|               |说明|             |常用值|
        |TriggerMod|                   |枚举|               |触发模式|          |0：Off(连续采集)；1：On(触发采集)|
        |TriggerSource|                |枚举|               |触发源|           |0：Line0;1：Line1；7：Software|
        |AcquisitionMode|               |枚举|               |采集模式|        |0:Continuous1:SingleFrame;2:MultiFrame|
        |AcquisitionFrameRate|          |浮点|              |采集帧率|         |1.0-100.0fps|
        |AcquisitionFrameRateEnable|   |布尔|                |帧率使能|        |true:启用；false：禁用|

2. 曝光相关参数：

        参数名	        类型	       说明	             范围
        ExposureTime	浮点	       曝光时间	        通常 10-1000000 µs
        ExposureAuto	枚举	       自动曝光	        0: Off；1: Once；2: Continuous
        ExposureMode	枚举	       曝光模式	        0: Timed；1: TriggerWidth

3. 增益相关参数：

        参数名	        类型	        说明	        范围
        Gain	        浮点	        增益值	    通常 0-20 dB
        GainAuto	    枚举	        自动增益	    0: Off；1: Once；2: Continuous
        GainSelector	枚举	        增益选择	    0: All；1: Digital；2: Analog

4. 白平衡参数

        参数名	                类型	        说明	            常用值
        BalanceWhiteAuto	    枚举	        自动白平衡	    0: Off；1: Once；2: Continuous
        BalanceRatio	        浮点	        白平衡比例	    0.1-10.0
        BalanceRatioSelector	枚举	        白平衡通道	    0: Red；1: Green；2: Blue

5. 图像格式参数

        参数名	            类型	    说明	                常用值
        PixelFormat	    枚举	    像素格式	        见下面详细列表
        Width	            整型	    图像宽度	        相机支持的分辨率
        Height	            整型	    图像高度	        相机支持的分辨率
        OffsetX	        整型    	X偏移	        0-(最大宽度)
        OffsetY	        整型    	Y偏移	        0-(最大高度)

6. 图像处理参数

        参数名	            类型	    说明	            范围
        Gamma	            浮点	    Gamma值	        0.1-4.0
        GammaEnable	    布尔	    Gamma使能	    true/false
        Sharpness	        浮点	    锐度	            0-10
        SharpnessEnable	布尔	    锐度使能	        true/false
        Contrast	        整型	    对比度	        -1000-1000

7. 像素格式枚举值

        // 常用像素格式（在 CameraParams.h 中定义）
        PixelType_Gvsp_Mono8        = 0x01080001  // 8位灰度
        PixelType_Gvsp_Mono10       = 0x01100003  // 10位灰度
        PixelType_Gvsp_Mono12       = 0x01100005  // 12位灰度

        // Bayer格式（彩色相机原始数据）
        PixelType_Gvsp_BayerGR8     = 0x01080008  // Bayer GR 8位
        PixelType_Gvsp_BayerRG8     = 0x01080009  // Bayer RG 8位
        PixelType_Gvsp_BayerGB8     = 0x0108000a  // Bayer GB 8位（你的相机格式）
        PixelType_Gvsp_BayerBG8     = 0x0108000b  // Bayer BG 8位

        // RGB/BGR彩色格式
        PixelType_Gvsp_RGB8_Packed  = 0x02180014  // RGB 8位
        PixelType_Gvsp_BGR8_Packed  = 0x02180015  // BGR 8位

        // YUV格式
        PixelType_Gvsp_YUV422_Packed = 0x02100032  // YUV422
        PixelType_Gvsp_YUV422_YUYV_Packed = 0x02100032