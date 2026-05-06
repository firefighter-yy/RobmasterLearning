#ifndef __ARMORDETECTOR_H
#define __ARMORDETECTOR_H

#include "../../TRTInference/TRTInfer/include/Inference.h"
#include "../../Common/include/algorithm.h"

/**
 * @brief 装甲板识别
 * 装甲板识别器，输出装甲板BBox和对应分割框
 */
class ArmorDetector
{
public:
    typedef std::shared_ptr<ArmorDetector> Ptr;

private:
    TRTInferV1::TRTInfer armorTensorRT = TRTInferV1::TRTInfer(0);		//TensorRT推理引擎实例，负责加载模型和执行推理
    vector<bboxAndRect> results;		//存储最终检测结果(装甲板和分割框)
    std::shared_ptr<spdlog::logger> logger = spdlog::get("RadarLogger");	//日志记录器

    string TensorRTEnginePath;		//TensorRT引擎文件路径(.engine)
    string OnnxPath;				//ONNX模型路径(用于生成引擎)

#ifdef ExperimentalOutput	//用于实验数据分析
    int detectedArmorNumThisFrame = 0;	//当前帧检测到的装甲板数量
    float averageConfThisFrame = 0.0;		//平均置信度
#endif

private:
    vector<Mat> preProcess(Mat &image, vector<DetectBox> &movingTargets);		//对图像进行处理，生成模型输入图像
    void reBuildBoxs(vector<vector<TRTInferV1::DetectionObj>> &armors, vector<DetectBox> &boxs, vector<Mat> &img);		//将模型输出的检测框映射回原图坐标系

public:
    ArmorDetector(string engine_path, string onnx_path);	//传入引擎路径和 ONNX 路径,`accessModelTest()`会检查引擎是否存在，若不存在则从 ONNX 生成
    ~ArmorDetector();	//析构函数，释放资源(unInit())

    void accessModelTest();	//检查/生成引擎文件
    bool initModel();		//加载模型到GPU
    vector<bboxAndRect> infer(Mat &image, vector<DetectBox> &targets);	//推理接口：输入图像+车辆框，输出装甲板框
    void unInit();		//释放模型资源

#ifdef UseOneLayerInfer
    vector<bboxAndRect> infer(Mat &image);
#endif
};

#endif
