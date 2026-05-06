#include "../include/depthProcesser.h"

DepthQueue::DepthQueue()
{
}

DepthQueue::DepthQueue(Matrix<float, 3, 3> &K_0, Matrix<float, 1, 5> &C_0, Matrix<float, 4, 4> &E_0)
{
    this->K_0 = K_0;
    this->C_0 = C_0;
    this->E_0 = E_0;
    vector<float> tmp(ImageW, 0.);
    this->depth.resize(ImageH, tmp);
}

DepthQueue::~DepthQueue()
{
}

vector<vector<float>> DepthQueue::pushback(pcl::PointCloud<pcl::PointXYZ> &pc)
{
    if (this->processQueue.empty())
    {
        this->_initflag = true;
    }
    Matrix4Xf pc_Matrix = pc.getMatrixXfMap();	//将点云转换为 Eigen::Matrix<float, 4, Dynamic>
    int cols = pc_Matrix.cols();
    Matrix3Xf transformed_points = (this->E_0 * pc_Matrix).topRows(3);	//从雷达坐标系变换到相机坐标系（）
    Matrix<float, 3, MaxPointsNum> pointsBox;		//存储相机坐标系下的三维点（前三行）
    Matrix<float, 1, MaxPointsNum> dptBox;		//存储深度
    Matrix<int, 2, MaxPointsNum> ipBox;		//存储整数像素坐标
    pointsBox.leftCols(cols) << transformed_points;	//将转换后的坐标填充到前面列中
    dptBox.leftCols(cols) << transformed_points.row(2);	//使前cols列存储每个点的深度值
    ipBox << ((this->K_0 * pointsBox).array().rowwise() * (pointsBox.row(2).array().inverse())).topRows(2).matrix().cast<int>();
    //判断每个点的像素坐标是否在图像范围内
    auto inside_x = (ipBox.row(0).array() >= 0 && ipBox.row(0).array() < ImageW);
    auto inside_y = (ipBox.row(1).array() >= 0 && ipBox.row(1).array() < ImageH);
    ipBox.row(0) << (inside_x).select(ipBox.row(0), MatrixXf::Constant(1, MaxPointsNum, 0));
    ipBox.row(1) << (inside_y).select(ipBox.row(1), MatrixXf::Constant(1, MaxPointsNum, 0));
    
    this->processQueue.push(ipBox);		//将当前帧的投影点(像素坐标)存入队列
    //队列长度超过maxQueueSize,就删除最久的一帧
    if (this->processQueue.size() > maxQueueSize)
    {
        Matrix<int, 2, MaxPointsNum> outpoints = this->processQueue.front();
        for (int i = 0; i < MaxPointsNum; ++i)
        {
            if (this->depth[outpoints(1, i)][outpoints(0, i)] == 0.)
                continue;
            this->depth[outpoints(1, i)][outpoints(0, i)] = 0.;
        }
        this->processQueue.pop();
    }
    for (int i = 0; i < MaxPointsNum; ++i)
    {
        if (dptBox(0, i) > 0)
        {
            if ((fabs(this->depth[ipBox(1, i)][ipBox(0, i)]) > Epsilon && dptBox(0, i) < this->depth[ipBox(1, i)][ipBox(0, i)]) || fabs(this->depth[ipBox(1, i)][ipBox(0, i)]) < Epsilon)
                this->depth[ipBox(1, i)][ipBox(0, i)] = dptBox(0, i);
        }
        else
            break;
    }
    return this->depth;
}
