#ifndef __DEPTHPROCESSER_H
#define __DEPTHPROCESSER_H

#include "../../Common/include/public.h"

/**
 * @brief 深度信息处理类
 * 处理雷达点云信息为相机对应的深度图
 */
class DepthQueue
{
public:
    EIGEN_MAKE_ALIGNED_OPERATOR_NEW		//内存对齐
    typedef std::shared_ptr<DepthQueue> Ptr;

private:
    bool _initflag = false;	//标记是否已初始化
    queue<Matrix<int, 2, MaxPointsNum>> processQueue;	//存储点云数据队列
    Matrix<float, 3, 3> K_0;		//内参
    Matrix<float, 1, 5> C_0;		//畸变系数
    Matrix<float, 4, 4> E_0;		//外参变换矩阵
    vector<vector<float>> depth;	//二维深度图像

public:
    DepthQueue();
    DepthQueue(Matrix<float, 3, 3> &K_0, Matrix<float, 1, 5> &C_0, Matrix<float, 4, 4> &E_0);
    ~DepthQueue();

    int getProcessQueueSize() { return processQueue.size(); };

    vector<vector<float>> pushback(pcl::PointCloud<pcl::PointXYZ> &pc);	//将一个PCL点云输出深度图
};

#endif
