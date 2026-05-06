#include <iostream>
#include <cstring>
#include <opencv2/opencv.hpp>
#include "include/MvCameraControl.h"
#include "include/CameraParams.h"

using namespace std;
using namespace cv;

int main() {    
    void* camera = nullptr;
    int ret = 0;

    //初始化SDK
    ret = MV_CC_Initialize();
    if(ret != MV_OK) {
        cerr << " SDK初始化失败。(错误码: 0x" << hex << ret << dec << endl;
        return -1;
    }
    cout << "完成" << endl;
    
    //枚举设备
    MV_CC_DEVICE_INFO_LIST device_list = {0};
    ret = MV_CC_EnumDevices(MV_GIGE_DEVICE | MV_USB_DEVICE, &device_list);
    if(ret != MV_OK) {
        cerr << "  失败。错误码: 0x" << hex << ret << dec << endl;
        MV_CC_Finalize();
        return -1;
    }
    
    if(device_list.nDeviceNum == 0) {
        cout << "未找到相机设备" << endl;
        MV_CC_Finalize();
        return -1;
    }
    
    //打开设备
    ret = MV_CC_CreateHandle(&camera, device_list.pDeviceInfo[0]);
    if(ret != MV_OK) {
        cerr << "  创建设备句柄失败。(错误码: 0x" << hex << ret << dec << endl;
        MV_CC_Finalize();
        return -1;
    }
    
    //初始化相机
    ret = MV_CC_OpenDevice(camera);
    if(ret != MV_OK) {
        cerr << "  打开设备失败。错误码: 0x" << hex << ret << dec << endl;
        MV_CC_DestroyHandle(camera);
        MV_CC_Finalize();
        return -1;
    }
   
    //设置参数    
    // 设置连续采集模式
    ret = MV_CC_SetEnumValue(camera, "TriggerMode", 0);
    if(ret!=MV_OK){
        cout<<"设置采集模式失败。(错误码:"<<hex<<ret<<")"<<dec<<endl;
        MV_CC_CloseDevice(camera);
        MV_CC_Finalize();
        reeturn -1;
    }
    
    // 获取当前像素格式
    MVCC_ENUMVALUE pixelFormat = {0};
    ret = MV_CC_GetEnumValue(camera, "PixelFormat", &pixelFormat);
    if(ret == MV_OK) {
        cout << "  像素格式: 0x" << hex << pixelFormat.nCurValue << dec << endl;
    }
    
    // 设置曝光时间（10ms）
    ret = MV_CC_SetFloatValue(camera, "ExposureTime", 10000.0);
    if(ret!=MV_OK){
        cout<<"设置曝光错误。(错误码:"<<hex<<ret<<")"<<dec<<endl;
        MV_CC_CloseDevice(camera);
        MV_CC_Finalize();
        reeturn -1;
    }
        
    //开始采集
    ret = MV_CC_StartGrabbing(camera);
    if(ret != MV_OK) {
        cerr << "采集失败。(错误码: 0x" << hex << ret << dec << endl;
        MV_CC_CloseDevice(camera);
        MV_CC_DestroyHandle(camera);
        MV_CC_Finalize();
        return -1;
    }

    cout << "  按 'q' 退出，按 's' 保存图像" << endl;
    
    // 创建显示窗口
    namedWindow("海康相机", WINDOW_NORMAL);
    resizeWindow("海康相机", 800, 600);
    
    int frame_count = 0;
    bool running = true;
    
    //获得图像   
    while(running) {
        MV_FRAME_OUT frame = {0};
        ret = MV_CC_GetImageBuffer(camera, &frame, 100);
        
        if(ret == MV_OK) {
            frame_count++;
            
            Mat image;
            
            // 根据像素格式转换图像
            switch(frame.stFrameInfo.enPixelType) {
                case PixelType_Gvsp_BayerGB8:  // 相机格式
                    {
                        Mat bayerImage(frame.stFrameInfo.nHeight, 
                                      frame.stFrameInfo.nWidth, 
                                      CV_8UC1, 
                                      frame.pBufAddr);
                        cvtColor(bayerImage, image, COLOR_BayerGB2BGR);
                    }
                    break;
                    
                case PixelType_Gvsp_Mono8:  // 灰度图像
                    {
                        Mat grayImage(frame.stFrameInfo.nHeight, 
                                     frame.stFrameInfo.nWidth, 
                                     CV_8UC1, 
                                     frame.pBufAddr);
                        cvtColor(grayImage, image, COLOR_GRAY2BGR);
                    }
                    break;
                    
                case PixelType_Gvsp_BGR8_Packed:  // BGR彩色
                    image = Mat(frame.stFrameInfo.nHeight, 
                               frame.stFrameInfo.nWidth, 
                               CV_8UC3, 
                               frame.pBufAddr);
                    break;
                    
                default:
                    // 其他格式，尝试显示基本信息
                    cout << "  未知格式: 0x" << hex << frame.stFrameInfo.enPixelType << dec << endl;
                    MV_CC_FreeImageBuffer(camera, &frame);
                    continue;
            }
            
            if(!image.empty()) {
                // 在图像上添加信息
                string info = "FPS: " + to_string(frame_count) + 
                             " SIZE: " + to_string(image.cols) + "x" + to_string(image.rows);
                putText(image, info, Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 0), 2);
                
                // 显示图像
                imshow("海康相机", image);
                
                // 处理键盘输入
                int key = waitKey(1);
                if(key == 'q' || key == 27) {  // 'q' 或 ESC
                    cout << "  用户请求退出" << endl;
                    running = false;
                }
                else if(key == 's') {  // 保存图像
                    string filename = "capture_" + to_string(frame_count) + ".jpg";
                    imwrite(filename, image);
                    cout << "  保存图像: " << filename << endl;
                }
            }
            
            // 释放图像缓冲区
            MV_CC_FreeImageBuffer(camera, &frame);
        }
        else if(ret == MV_E_GC_TIMEOUT) {
            // 超时，继续等待
            continue;
        }
        else {
            cerr << "  获取图像失败。(错误码: 0x" << hex << ret << dec << endl;
            running = false;
        }
    }
    cout << "  总采集帧数: " << frame_count << endl;
    
    //停止采集
    ret = MV_CC_StopGrabbing(camera);
    if(ret != MV_OK) {
        cerr << "停止采集失败" << endl;
    } else {
        cout << "完成" << endl;
    }
    
    //关闭设备
    ret = MV_CC_CloseDevice(camera);
    if(ret != MV_OK) {
        cerr << "关闭设备失败" << endl;
    } else {
        cout << "完成" << endl;
    }
    
    ret = MV_CC_DestroyHandle(camera);
    if(ret != MV_OK) {
        cerr << "销毁句柄失败" << endl;
    } else {
        cout << "句柄已销毁" << endl;
    }
    
    //释放SDK
    ret = MV_CC_Finalize();
    if(ret != MV_OK) {
        cerr << "释放SDK失败" << endl;
        return -1;
    }
    cout << "  ✓ SDK资源已释放" << endl;
    cin.get();
    
    return 0;
}
