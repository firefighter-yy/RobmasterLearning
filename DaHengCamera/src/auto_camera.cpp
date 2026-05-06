#include <iostream>
#include <cstring>
#include "GxIAPI.h"

using namespace std;

int main() {
    cout << "========================================" << endl;
    cout << "大恒相机自动采集测试" << endl;
    cout << "========================================" << endl;

    GX_STATUS status = GX_STATUS_SUCCESS;
    GX_DEV_HANDLE hDevice = NULL;
    
    // 1. 初始化
    cout << "初始化SDK..." << endl;
    status = GXInitLib();
    if (status != GX_STATUS_SUCCESS) {
        cout << "初始化失败: 0x" << hex << status << dec << endl;
        return -1;
    }
    
    // 2. 枚举设备
    uint32_t nDeviceNum = 0;
    status = GXUpdateDeviceList(&nDeviceNum, 1000);
    if ((status != GX_STATUS_SUCCESS) || (nDeviceNum <= 0)) {
        cout << "未找到设备或枚举失败" << endl;
        GXCloseLib();
        return -1;
    }
    
    cout << "找到 " << nDeviceNum << " 个设备" << endl;
    
    // 3. 打开设备
    status = GXOpenDeviceByIndex(1, &hDevice);
    if (status != GX_STATUS_SUCCESS) {
        cout << "打开设备失败: 0x" << hex << status << dec << endl;
        GXCloseLib();
        return -1;
    }
    
    // 4. 设置采集模式为连续采集
    status = GXSetEnum(hDevice, GX_ENUM_ACQUISITION_MODE, GX_ACQ_MODE_CONTINUOUS);
    
    // 5. 开始采集
    status = GXStreamOn(hDevice);
    if (status != GX_STATUS_SUCCESS) {
        cout << "开始采集失败: 0x" << hex << status << dec << endl;
        GXCloseDevice(hDevice);
        GXCloseLib();
        return -1;
    }
    
    cout << "开始连续采集..." << endl;
    
    // 6. 获取图像大小
    int64_t nPayloadSize = 0;
    status = GXGetInt(hDevice, GX_INT_PAYLOAD_SIZE, &nPayloadSize);
    
    // 7. 分配缓冲区
    unsigned char* pImageBuffer = new unsigned char[(size_t)nPayloadSize];
    GX_FRAME_DATA frameData;
    memset(&frameData, 0, sizeof(GX_FRAME_DATA));
    frameData.pImgBuf = pImageBuffer;
    frameData.nImgSize = (size_t)nPayloadSize;
    
    // 8. 采集10帧图像
    cout << "采集10帧图像..." << endl;
    for (int i = 0; i < 10; i++) {
        status = GXGetImage(hDevice, &frameData, 1000);
        if (status == GX_STATUS_SUCCESS) {
            cout << "帧 " << i+1 << ": " 
                 << frameData.nWidth << "x" << frameData.nHeight 
                 << " (ID:" << frameData.nFrameID << ")" << endl;
        } else {
            cout << "帧 " << i+1 << " 采集失败: 0x" << hex << status << dec << endl;
        }
    }
    
    // 9. 停止采集并清理
    cout << "停止采集..." << endl;
    GXStreamOff(hDevice);
    GXCloseDevice(hDevice);
    GXCloseLib();
    
    delete[] pImageBuffer;
    
    cout << "========================================" << endl;
    cout << "程序执行完成" << endl;
    cout << "========================================" << endl;
    
    return 0;
}