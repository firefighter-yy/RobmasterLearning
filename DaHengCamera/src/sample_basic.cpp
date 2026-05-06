// 大恒相机连接测试
#include <iostream>
#include "GxIAPI.h"

using namespace std;

int main() {
    //1.初始化SDK
    GX_STATUS status = GXInitLib();
    if(status != GX_STATUS_SUCCESS){
        cout << "失败（错误码:0x" << hex << status << ")" << dec << endl;
        return 1;
    }

    //2.枚举设备
    uint32_t number = 0;
    status = GXUpdateDeviceList(&number, 1000);
    if(status != GX_STATUS_SUCCESS){
        cout << "失败" << endl;
        GXCloseLib();
        return 1;
    }
    cout << "发现相机数量: " << number << endl;
    
    if(number == 0){
        cout << "未检测到相机" << endl;
        GXCloseLib();
        return 1;        
    }

    //3.连接相机
    GX_DEV_HANDLE device = nullptr;
    status = GXOpenDeviceByIndex(1, &device);
    if(status != GX_STATUS_SUCCESS){
        cout << "失败(错误码:0x" << hex << status << ")" << dec << endl;
        GXCloseLib();
        return 1;
    }

    //4.设置参数
    int64_t imageSize = 0;
    status = GXGetInt(device, GX_INT_PAYLOAD_SIZE, &imageSize);
    if(status != GX_STATUS_SUCCESS || imageSize == 0){
        cout << "获取图像大小失败" << endl;
        GXCloseDevice(device);
        GXCloseLib();
        return 1;
    }
    cout << "图像大小: " << imageSize << " 字节" << endl;
    
    // 设置连续采集模式
    GXSetEnum(device, GX_ENUM_ACQUISITION_MODE, GX_ACQ_MODE_CONTINUOUS);

    //5.开始采集
    status = GXStreamOn(device);
    if(status != GX_STATUS_SUCCESS){
        cout << "开始采集失败" << endl;
        GXCloseDevice(device);
        GXCloseLib();
        return 1;
    }

    //6.获取图像
    // 预分配图像缓冲区
    unsigned char* imageBuffer = new unsigned char[(size_t)imageSize];
    
    // 初始化帧数据结构
    GX_FRAME_DATA frameData{};
    frameData.pImgBuf = imageBuffer;
    frameData.nImgSize = (size_t)imageSize;
    
    // 采集5帧作为测试
    cout << "\n开始采集5帧图像..." << endl;
    for(int i = 0; i < 5; i++) {
        status = GXGetImage(device, &frameData, 1000);
        if(status == GX_STATUS_SUCCESS){
            cout << "第" << i+1 << "帧: " 
                 << frameData.nWidth << "x" << frameData.nHeight 
                 << " (ID:" << frameData.nFrameID << ")" << endl;
        } else {
            cout << "第" << i+1 << "帧采集失败 (错误码: 0x" 
                 << hex << status << ")" << dec << endl;
        }
    }
    
    // 释放缓冲区
    delete[] imageBuffer;

    //7.停止采集
    GXStreamOff(device);

    //8.关闭设备
    GXCloseDevice(device);

    //9.释放SDK
    GXCloseLib();

    cout << "\n=== 程序结束 ===" << endl;
    return 0;
}
