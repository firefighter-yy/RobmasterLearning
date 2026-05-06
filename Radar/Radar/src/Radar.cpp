#include "../include/Radar.h"

void Radar::armor_filter(vector<bboxAndRect> &pred) // 基于id筛选置信度最高的装甲板
{
    vector<bboxAndRect> results;
    for (int i = 0; i < int(this->mapMapping->_ids.size()); ++i)
    {
        int max_id = 0;
        float max_conf = 0.f;
        for (size_t j = 0; j < pred.size(); ++j)
        {
            if ((int)pred[j].armor.cls == this->ids[i] && pred[j].armor.conf - max_conf > Epsilon)
            {
                max_id = j;
                max_conf = pred[j].armor.conf;
            }
        }
        if (fabs(max_conf) > Epsilon)
            results.emplace_back(pred[max_id]);
    }
    pred.swap(results);
}

void Radar::detectDepth(vector<bboxAndRect> &pred) // 根据检测框获取对应区域深度
{
    if (pred.size() == 0) // 确保其中有预测框的目标，否则直接结束操作
        return;
    for (size_t i = 0; i < pred.size(); ++i)
    {
        if (pred[i].armor.x0 > ImageW || pred[i].armor.y0 > ImageH || pred[i].armor.x0 + pred[i].armor.w > ImageW || pred[i].armor.y0 + pred[i].armor.h > ImageH) // 判断装甲板是否越界
            continue;
        vector<float> tempBox;
        float center[2] = {pred[i].armor.x0 + pred[i].armor.w / 2.f, pred[i].armor.y0 + pred[i].armor.h / 2.f};                                   // 根据装甲板确定其中心点
        for (int j = int(max<float>(center[1] - pred[i].armor.h / 2.f, 0.)); j < int(min<float>(center[1] + pred[i].armor.h / 2.f, ImageH)); ++j) // 将装甲板区域内的所有雷达点云深度值存入数组
        {
            for (int k = int(max<float>(center[0] - pred[i].armor.w / 2.f, 0.)); k < int(min<float>(center[0] + pred[i].armor.w / 2.f, ImageW)); ++k)
            {
                if (this->publicDepth[j][k] == 0) // 排除深度值为0的像素点
                    continue;
                tempBox.emplace_back(this->publicDepth[j][k]);
            }
        }
        float tempDepth = 0;
        for (const auto &jt : tempBox) // 累加所有深度值
        {
            tempDepth += jt;
        }
        pred[i].armor.depth = tempBox.size() != 0 ? tempDepth / tempBox.size() : 0.;                                       // 计算深度均值
        this->logger->info("Depth: [CLS] " + to_string(pred[i].armor.cls) + " [Depth] " + to_string(pred[i].armor.depth)); // 用log记录装甲板类别和深度值
    }
}

void Radar::detectDepth(vector<ArmorBoundingBox> &armors) // 主要逻辑与上一个detectDepth()函数类似
{
    if (armors.size() == 0)
        return;
    for (size_t i = 0; i < armors.size(); ++i)
    {
        if (armors[i].x0 > ImageW || armors[i].y0 > ImageH || armors[i].x0 + armors[i].w > ImageW || armors[i].y0 + armors[i].h > ImageH)
            continue;
        int count = 0;
        vector<float> tempBox;
        float center[2] = {armors[i].x0 + armors[i].w / 2.f, armors[i].y0 + armors[i].h / 2.f};
        for (int j = int(max<float>(center[1] - armors[i].h / 2.f, 0.)); j < int(min<float>(center[1] + armors[i].h / 2.f, ImageH)); ++j)
        {
            for (int k = int(max<float>(center[0] - armors[i].w / 2.f, 0.)); k < int(min<float>(center[0] + armors[i].w / 2.f, ImageW)); ++k)
            {
                if (this->publicDepth[j][k] == 0)
                    continue;
                tempBox.emplace_back(this->publicDepth[j][k]);
                ++count;
            }
        }
        int tempNum = 0;
        for (const auto &jt : tempBox)
        {
            tempNum += jt;
        }
        armors[i].depth = count != 0 ? (float)tempNum / (float)count : 0.;
        this->logger->info("Depth: [CLS] " + to_string(armors[i].cls) + " [Depth] " + to_string(armors[i].depth));
    }
}
#if defined UseMonocular
void Radar::detectPositionByPnP(vector<bboxAndRect> &pred, cv::Mat &K_0, cv::Mat &C_0)
{
    if (pred.empty())
        return;

    for (auto &box : pred)
    {
        if (box.armor.w <= 1e-3f || box.armor.h <= 1e-3f)
            continue;

        float cx = box.armor.x0 + box.armor.w / 2.f;
        float cy = box.armor.y0 + box.armor.h / 2.f;
        cv::Point2f center_pt(cx, cy);

        float depth = this->monocular->computeDepthFromImagePoint(center_pt, K_0, C_0);

        box.armor.depth = (depth > 0.f && !std::isnan(depth)) ? depth : 0.f;
        box.armor.flag = box.armor.depth > 0.f;

        this->logger->info("PnP_Depth: [CLS] " + std::to_string((int)box.armor.cls) +
                           " [Depth] " + std::to_string(box.armor.depth));
    }
}

void Radar::detectPositionByPnP(vector<ArmorBoundingBox> &armors, cv::Mat &K_0, cv::Mat &C_0)
{
    if (armors.empty())
        return;

    for (auto &armor : armors)
    {
        if (armor.x0 > ImageW || armor.y0 > ImageH ||
            armor.x0 + armor.w > ImageW || armor.y0 + armor.h > ImageH)
            continue;

        float cx = armor.x0 + armor.w / 2.f;
        float cy = armor.y0 + armor.h / 2.f;
        cv::Point2f center_pt(cx, cy);

        float depth = this->monocular->computeDepthFromImagePoint(center_pt, K_0, C_0);

        armor.depth = (depth > 0.f && !std::isnan(depth)) ? depth : 0.f;
        armor.flag = armor.depth > 0.f;

        this->logger->info("PnP_Depth: [CLS] " + std::to_string((int)armor.cls) +
                           " [Depth] " + std::to_string(armor.depth));
    }
}
#endif
void Radar::send_judge(judge_message &message) // 传输信息至 myUARTPasser 类中用于发送给裁判系统
{
    vector<vector<float>> loc;
    switch (message.task)
    {
    case 1:
        for (int i = 0; i < int(message.loc.size() / 2); ++i)
        {
            vector<float> temp_location;
            temp_location.emplace_back(message.loc[i + this->ENEMY * 6].x);
            temp_location.emplace_back(message.loc[i + this->ENEMY * 6].y);
            loc.emplace_back(temp_location);
        }
        this->myUART->myUARTPasser.push_loc(loc);
        break;

    default:
        break;
    }
}

void Radar::drawBbox(vector<DetectBox> &bboxs, Mat &img) // 在选择单层神经网络识别时画出装甲板
{
    for (DetectBox &it : bboxs)
    {
        cv::rectangle(img, Rect(it.x1, it.y1, it.x2 - it.x1, it.y2 - it.y1), Scalar(0, 255, 0), 2);
    }
}

void Radar::drawArmorsForDebug(vector<ArmorBoundingBox> &armors, Mat &img) // 在选择双层神经网络识别时画出装甲板
{
    for (auto &it : armors)
    {
        Rect temp = Rect(it.x0, it.y0, it.w, it.h);
        cv::rectangle(img, temp, Scalar(255, 255, 0), 2);
        stringstream ss;
        ss << it.cls << "[Depth]" << it.depth << "[Conf]" << it.conf;
        cv::putText(img, ss.str(), Point2i(int(it.x0 + it.w / 2), int(it.y0 + it.h / 2)), FONT_HERSHEY_SIMPLEX, 1, Scalar(255, 0, 255));
    }
}

void Radar::drawArmorsForDebug(vector<bboxAndRect> &armors, Mat &img) // 在选择双层神经网络识别时画出装甲板，主要与上一个函数的区别在于输入的内容不一样
{
    for (auto &it : armors)
    {
        Rect temp = Rect(it.armor.x0, it.armor.y0, it.armor.w, it.armor.h);
        cv::rectangle(img, temp, Scalar(0, 255, 0), 2);
        cv::putText(img, to_string(int(it.armor.cls)), cv::Point2i(temp.x, temp.y), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), 3);
    }
}

Radar::Radar() // 资源初始化
{
    this->myFrames.setDepth(FRAME_DEPTH); // 为 myFrames 对象设置了一个深度值，用于控制 myFrames 缓存或队列的最大大小
#if defined UseMonocular
    this->monocular = std::make_shared<Monocular>();
#endif
}

Radar::~Radar() // 确保资源的安全释放，避免后台任务未停止或日志数据丢失
{
    if (this->is_alive)
        this->stop();
    this->logger->flush();
}

void Radar::init() // 雷达初始化
{
    assert(this->nh);            // 检查句柄是否正确初始化
    assert(!share_path.empty()); // 确保 share_path 路径不为空
    if (this->_init_flag)
        return;
    this->logger->info("Initing ...Process");
    if (ENEMY) // 红蓝方
        this->logger->critical("YOU ARE RED");
    else
        this->logger->critical("YOU ARE BLUE");
    this->GUI_image_pub_ = this->image_transport->advertise("/radar2026/result_view", 1, true);       // 图形界面的ROS话题
    this->pub_locations = this->nh->advertise<radar2026::Locations>("/radar2026/locations", 1, true); // 定义 locations 话题，发布目标信息
    std::string param_name;                                                                           // 储存参数名的临时变量，以下具体名字对应的文件见 /radar2026/Config/default.yaml
    if (this->nh->searchParam("/radar2026/EnemyType", param_name))
    {
        this->nh->getParam(param_name, this->ENEMY);
    }
    else
    {
        ROS_WARN("Parameter EnemyType not defined");
    }
    if (this->nh->searchParam("/radar2026/CameraParam", param_name))
    {
        this->nh->getParam(param_name, this->CAMERA_PARAM);
    }
    else
    {
        ROS_WARN("Parameter CameraParam not defined");
    }
    if (this->nh->searchParam("/radar2026/AuthPassword", param_name))
    {
        this->nh->getParam(param_name, this->PASSWORD);
    }
    else
    {
        ROS_WARN("Parameter AuthPassword not defined");
    }
    if (this->nh->searchParam("/radar2026/EngineForArmor", param_name))
    {
        this->nh->getParam(param_name, this->EngineForArmor);
    }
    else
    {
        ROS_WARN("Parameter EngineForArmor not defined");
    }
    if (this->nh->searchParam("/radar2026/OnnxForArmor", param_name))
    {
        this->nh->getParam(param_name, this->OnnxForArmor);
    }
    else
    {
        ROS_WARN("Parameter OnnxForArmor not defined");
    }
    if (this->nh->searchParam("/radar2026/CameraConfig", param_name))
    {
        this->nh->getParam(param_name, this->CameraConfig);
    }
    else
    {
        ROS_WARN("Parameter CameraConfig not defined");
    }
    if (this->nh->searchParam("/radar2026/SerialPortName", param_name))
    {
        this->nh->getParam(param_name, this->SerialPortName);
    }
    else
    {
        ROS_WARN("Parameter SerialPortName not defined");
    }

#ifdef UsingVideo // 使用视频时检查是否有视频
    if (this->nh->searchParam("/radar2026/TestVideo", param_name))
    {
        this->nh->getParam(param_name, this->TestVideo);
    }
    else
    {
        ROS_WARN("Parameter TestVideo not defined");
    }
#endif
#if !(defined UsePointCloudSepTarget || defined UseOneLayerInfer) // 如果双层神经网络，则打开由两个engine模型
    if (this->nh->searchParam("/radar2026/EngineForCar", param_name))
    {
        this->nh->getParam(param_name, this->EngineForCar);
    }
    else
    {
        ROS_WARN("Parameter EngineForCar not defined");
    }
    if (this->nh->searchParam("/radar2026/OnnxForCar", param_name))
    {
        this->nh->getParam(param_name, this->OnnxForCar);
    }
    else
    {
        ROS_WARN("Parameter OnnxForCar not defined");
    }
#endif
#if defined UseDeepSort && !(defined UsePointCloudSepTarget)
    if (this->nh->searchParam("/radar2026/EngineForSort", param_name))
    {
        this->nh->getParam(param_name, this->EngineForSort);
    }
    else
    {
        ROS_WARN("Parameter EngineForSort not defined");
    }
    if (this->nh->searchParam("/radar2026/OnnxForSort", param_name))
    {
        this->nh->getParam(param_name, this->OnnxForSort);
    }
    else
    {
        ROS_WARN("Parameter OnnxForSort not defined");
    }
#endif
    if (this->nh->searchParam("/radar2026/MapPoints", param_name))
    {
        this->nh->getParam(param_name, this->MapPoints);
    }
    else
    {
        ROS_WARN("Parameter MapPoints not defined");
    }
    Matrix<float, 3, 3> K_0; // 读取相机内参 K_0
    Matrix<float, 1, 5> C_0; // 读取畸变参数 C_0
    Matrix<float, 4, 4> E_0; // 读取外参 E_0
    if (!read_param(this->K_0_Mat, this->C_0_Mat, this->E_0_Mat, this->share_path + "/params/" + this->CAMERA_PARAM))
    {
        this->logger->error("Can't read CAMERA_PARAM: {}!", this->share_path + "/params/" + this->CAMERA_PARAM);
        return;
    }
    cv2eigen(this->K_0_Mat, K_0); // 将Opencv格式矩阵转换为Eigen矩阵
    cv2eigen(this->C_0_Mat, C_0);
    cv2eigen(this->E_0_Mat, E_0);
    this->depthQueue = std::make_shared<DepthQueue>(K_0, C_0, E_0); // 初始化深度队列
    this->myUART = std::make_shared<UART>(this->ENEMY);             // 初始化串口通信模块
    this->myLocation = std::make_shared<Location>();                // 初始化其他功能模块
    this->videoRecorder = std::make_shared<VideoRecorder>();
    this->mySerial = std::make_shared<MySerial>();
    this->mapMapping = std::make_shared<MapMapping>();
    this->warningFunc = std::make_shared<WarningFunc>();
    this->myLocation->decodeMapPoints(this->share_path + "/params/" + this->MapPoints);

#ifdef UsingVideo // 如果使用视频，加载视频和相机配置
    this->cameraThread = std::make_shared<CameraThread>(this->share_path + "/params/" + this->CameraConfig,
                                                        this->share_path + "/resources/" + this->TestVideo);
#else // 否则只加载相机配置
    this->cameraThread = std::make_shared<CameraThread>(this->share_path + "/params/" + this->CameraConfig);
#endif

    this->nh->setParam("/radar2026/ExitProgram", false); // false表示程序运行
    this->nh->setParam("/radar2026/Recorder", true);     // 录像功能启动
#if !defined UseMonocular
    this->LidarListenerBegin(); // 启动激光雷达监听器，用于接收和处理雷达数据
#endif
    this->armorDetector = std::make_shared<ArmorDetector>(this->share_path + "/models/" + this->EngineForArmor,
                                                          this->share_path + "/models/" + this->OnnxForArmor); // 默认加载装甲板模型
    this->armorDetector->accessModelTest();                                                                    // 验证模型加载情况

#if !(defined UsePointCloudSepTarget || defined UseOneLayerInfer) // 若双层神经网络则加载识别车的模型
    this->carDetector = std::make_shared<CarDetector>(this->share_path + "/models/" + this->EngineForCar,
                                                      this->share_path + "/models/" + this->OnnxForCar);
    this->carDetector->accessModelTest(); // 验证模型加载情况
#endif

    if (!this->armorDetector->initModel()) // 如果初始化失败，调用stop函数停止程序，记录日志后退出
    {
        this->stop();
        this->logger->flush();
        return;
    }

#if !(defined UsePointCloudSepTarget || defined UseOneLayerInfer) // 若双层神经网络则加载识别车的模型
    if (!this->carDetector->initModel())                          // 如果初始化失败，调用stop函数停止程序，记录日志后退出
    {
        this->stop();
        this->logger->flush();
        return;
    }
#endif
#if defined UseDeepSort && !(defined UsePointCloudSepTarget)
    this->dsTracker = std::make_shared<DsTracker>(this->share_path + "/models/" + this->OnnxForSort,
                                                  this->share_path + "/models/" + this->EngineForSort);
#endif
#ifdef ExperimentalOutput
    this->myExpLog = std::make_shared<ExpLog>();
    this->myExpLog->init(this->share_path + "/ExpResultDir/");
#endif

    this->_recorder_block = !this->videoRecorder->init((this->share_path + "/Record/").c_str(), VideoWriter::fourcc('m', 'p', '4', 'v'), Size(ImageW, ImageH));
    this->cameraThread->start();
    this->_init_flag = true; // 初始化标志位
    this->logger->info("Init Done");
    this->is_alive = true; // 运行标志位
}

void Radar::setRosNodeHandle(ros::NodeHandle &nh) // 设置ROS节点句柄 nh 为 Radar 类的成员
{
    this->nh = std::make_shared<ros::NodeHandle>(nh); // 构造了一个共享指针来存储 nh
}

void Radar::setRosImageTransport(image_transport::ImageTransport &image_transport) // 设置图像传输句柄 image_transport 为 Radar 类的成员
{
    this->image_transport = std::make_shared<image_transport::ImageTransport>(image_transport);
}

void Radar::setRosPackageSharedPath(String &path) // 将共享路径 path 赋值给 Radar 类成员 share_path
{
    this->share_path = path;
}

void Radar::LidarListenerBegin() // 初始化雷达
{
    assert(this->nh);
    if (this->_is_LidarInited)
        return;
    this->sub_lidar = this->nh->subscribe(lidarTopicName, LidarQueueSize, &Radar::LidarCallBack, this); // 订阅雷达数据
    this->_is_LidarInited = true;
    this->logger->info("Lidar inited");
}

void Radar::RosSpinLoop() // ROS自旋线程，主要控制点云接收
{
    while (this->__RosSpinLoop_working)
    {
        if (ros::ok())
            ros::spinOnce(); // 处理ROS消息
    }
    ros::shutdown();
    this->logger->critical("RosSpinLoop Exit");
}

void Radar::LidarCallBack(const sensor_msgs::PointCloud2::ConstPtr &msg) // 点云数据接收回调，处理点云数据
{
    pcl::PointCloud<pcl::PointXYZ>::Ptr pc(new pcl::PointCloud<pcl::PointXYZ>); // 转换消息类型
    pcl::fromROSMsg(*msg, *pc);
    std::vector<std::vector<float>> tempDepth = this->depthQueue->pushback(*pc); // 更新深度队列
    unique_lock<shared_timed_mutex> ulk(this->myMutex_publicDepth);              // 同步多线程
    this->publicDepth.swap(tempDepth);
    ulk.unlock();
}

void Radar::SerReadLoop() // 串口读线程
{
    while (this->_Ser_working)
    {
        this->myUART->read(this->mySerial);
    }
    this->logger->critical("SerReadLoop Exit");
}

void Radar::SerWriteLoop() // 串口写线程
{
    while (this->_Ser_working)
    {
        this->myUART->write(this->mySerial);
    }
    this->logger->critical("SerWriteLoop Exit");
}

void Radar::MainProcessLoop() // 主要处理线程
{
    while (this->__MainProcessLoop_working)
    {
        auto start_t = std::chrono::system_clock::now().time_since_epoch(); // 确定时间
        if (!this->cameraThread->is_open())                                 // 保证相机线程的打开
        {
            this->cameraThread->open();
            continue;
        }
        FrameBag frameBag = this->cameraThread->read();
        if (frameBag.flag) // 读取相机内容，根据是否有内容决定执行以下内容
        {
            if (this->_if_record) // 如果内容有内容将内容记录到record_frame
            {
                Mat record_frame = frameBag.frame.clone();
                this->myFrames.push(record_frame);
            }

#ifndef UseOneLayerInfer
#ifdef UsePointCloudSepTarget
            shared_lock<shared_timed_mutex> slk_md(this->myMutex_publicDepth);
            vector<Rect> sepTargets = this->movementDetector->applyMovementDetector(this->publicDepth);
            slk_md.unlock();
            vector<bboxAndRect> pred = this->movementDetector->_ifHistoryBuild() ? this->armorDetector.infer(frameBag.frame, sepTargets) : {};
#else
            vector<DetectBox> sepTargets = this->carDetector->infer(frameBag.frame); // 车辆检测
#if defined UseDeepSort && !(defined UsePointCloudSepTarget)
            this->dsTracker->sort(frameBag.frame, sepTargets);
#endif
            vector<bboxAndRect> pred = this->armorDetector->infer(frameBag.frame, sepTargets); // 装甲板检测
#endif
#else
            vector<bboxAndRect> pred = this->armorDetector->infer(frameBag.frame);
#endif
#if defined Test && defined TestWithVis // 测试时画出检测的分离框和装甲板
#ifndef UseOneLayerInfer
            this->drawBbox(sepTargets, frameBag.frame);
#endif
            this->drawArmorsForDebug(pred, frameBag.frame);
#endif
#ifdef ExperimentalOutput
            int pred_size = pred.size();
            float pred_conf_average = sumConfAverage(pred);
#endif

#if defined Test && defined ShowDepth && !(defined UseMonocular) // 测试时看点云深度图
            if (this->_if_coverDepth)
            {
                shared_lock<shared_timed_mutex> slk_pd(this->myMutex_publicDepth);
                for (int i = 0; i < ImageH; ++i)
                {
                    uchar *data = frameBag.frame.ptr<uchar>(i);
                    int k = 0;
                    for (int j = 0; j < ImageW; ++j)
                    {
                        if (fabs(this->publicDepth[i][j]) > Epsilon)
                        {
                            int b, g, r;
                            hsv_to_bgr((this->publicDepth[i][j] / 100.) * 255, 255, 255, b, g, r);
                            data[k] = b;
                            data[k + 1] = g;
                            data[k + 2] = r;
                        }
                        k += 3;
                    }
                }
                slk_pd.unlock();
            }
#endif

            if (pred.size() != 0) // 如果检测到装甲板
            {
                this->armor_filter(pred);                                          // 基于id筛选置信度最高的装甲板
                shared_lock<shared_timed_mutex> slk_pd(this->myMutex_publicDepth); // 初始化一个线程共享锁
#if !defined UseMonocular
                if (this->publicDepth.size() == 0) // 检测是否有雷达的深度信息
                {
                    slk_pd.unlock(); // 释放线程锁
                    this->logger->info("No Lidar Msg , Return");
                }
                else
                {
                    this->detectDepth(pred); // 根据分割框进行深度检测
#else
                if (!UseMonocularflag) // 检测是否有雷达的深度信息
                {
                    slk_pd.unlock(); // 释放线程锁
                    this->logger->info("No UseMonocularflag Msg , Return");
                }
                else
                {
                    this->detectPositionByPnP(pred, this->K_0_Mat, this->C_0_Mat);
#endif
#if defined UseDeepSort && !(defined UsePointCloudSepTarget)
                    this->mapMapping->_DeepSort_prediction(pred, sepTargets);
#endif
#ifndef UseOneLayerInfer
                    vector<ArmorBoundingBox> IouArmors = this->mapMapping->_IoU_prediction(pred, sepTargets); // 使用 IoU 算法进行预测框与目标框的匹配，得到匹配后的装甲板框 IouArmors
#else
                    vector<ArmorBoundingBox> IouArmors = {};
#endif
#if defined Usekcf
                    IouArmors = this->mapMapping->_kcf_prediction(frameBag.frame, IouArmors); // 使用 kcf 算法追踪目标，追踪匹配好的装甲板框 IouArmors
#endif
#if !defined UseMonocular
                    this->detectDepth(IouArmors); // 根据装甲板框进行深度检测
#else
                    this->detectPositionByPnP(IouArmors, this->K_0_Mat, this->C_0_Mat);
#endif
                    slk_pd.unlock();                                                              // 释放线程锁
                    this->mapMapping->mergeUpdata(pred, IouArmors, this->K_0_Mat, this->C_0_Mat); // 更新整合数据并将其储存至 mapMapping 类中的 _location3D 中

#ifdef Warningfunc // 实现预警检测功能 (目前没有连接雷达无法体现效果，未测试)
                    this->warning_loc = this->mapMapping->getloc();
                    if (this->warning_loc.size() > 0)
                    {
                        for (int i = 0, N = this->warning_loc.size(); i < N; ++i)
                        {
                            radar2026::Location warning_msg;
                            warning_msg.id = this->warning_loc[i].id;
                            warning_msg.x = this->warning_loc[i].x;
                            warning_msg.y = this->warning_loc[i].y;
                            this->warningFunc->check_all_rect(this->ENEMY, warning_msg);
                            this->warning_flag = this->warningFunc->combine_warning_flag();
                            this->myUART->myUARTPasser.push_warning(this->warning_flag);
                        }
                    }
#endif

                    judge_message myJudge_message;                    // 裁判系统信息包
                    myJudge_message.task = 1;                         // 初始化运行标志为1，保证运行
                    myJudge_message.loc = this->mapMapping->getloc(); // 获得刚才更新的 _location3D 位置信息
                    this->send_judge(myJudge_message);                // 传输信息至 myUARTPasser 类中用于发送给裁判系统
                    if (myJudge_message.loc.size() > 0)               // 发布ros节点消息
                    {
                        radar2026::Locations locations_msg;
                        for (int i = 0, N = myJudge_message.loc.size(); i < N; ++i)
                        {
                            radar2026::Location location_msg;
                            location_msg.id = myJudge_message.loc[i].id;
                            location_msg.x = myJudge_message.loc[i].x;
                            location_msg.y = myJudge_message.loc[i].y;
                            locations_msg.locations.emplace_back(location_msg);
                        }
                        locations_msg.header = std_msgs::Header();
                        locations_msg.header.frame_id = "radar2026";
                        locations_msg.header.stamp = ros::Time::now();
                        locations_msg.header.seq = 1;
                        this->pub_locations.publish(locations_msg);
                    }
#ifdef UseMonocular
                }
#else
                }
#endif
            }
            auto end_t = std::chrono::system_clock::now().time_since_epoch(); // 获取系统时间

#ifdef Test // 计算并在图像上绘制每秒帧数
            char ch[255];
            sprintf(ch, "FPS %d", int(std::chrono::nanoseconds(1000000000).count() / (end_t - start_t).count()));
            std::string fps_str = ch;
            cv::putText(frameBag.frame, fps_str, {10, 50}, cv::FONT_HERSHEY_SIMPLEX, 2, {0, 255, 0}, 3);
#endif
#ifdef Warningfunc // 绘制出预警框
            this->warningFunc->draw_all_rect(this->ENEMY, frameBag.frame, this->K_0_Mat, this->C_0_Mat);
#endif
            sensor_msgs::ImagePtr image_msg; // 将 OpenCV 图像数据转化为 ROS 的消息格式并发布，同时处理可能的异常
            try
            {
                image_msg = cv_bridge::CvImage(std_msgs::Header(), "bgr8", frameBag.frame).toImageMsg();
                image_msg->header.frame_id = "radar2026";   // 指定消息的参考坐标系
                image_msg->header.stamp = ros::Time::now(); // 设置消息的时间戳为当前时间
                image_msg->header.seq = 1;                  // 消息序列号
                this->GUI_image_pub_.publish(image_msg);    // 发布消息
            }
            catch (cv_bridge::Exception &e) // 捕获 cv_bridge 可能出现的异常并报错
            {
                this->logger->error("cv_bridge exception: %s", e.what());
                this->logger->flush();
                continue;
            }
            this->logger->flush();

#ifdef ExperimentalOutput
            std::vector<string> msg;
            msg.emplace_back(to_string(pred.size()));
            msg.emplace_back(to_string(pred_size));
            msg.emplace_back(to_string(sumConfAverage(pred)));
            msg.emplace_back(to_string(pred_conf_average));
            msg.emplace_back(to_string((end_t - start_t).count()));
            this->myExpLog->input(msg);
#endif
        }
        else
            continue;
    }
    this->logger->critical("MainProcessLoop Exit");
}

void Radar::VideoRecorderLoop() // 视频录制线程
{
    while (this->__VideoRecorderLoop_working)
    {
        if (this->_if_record && this->myFrames.size() > 0 && !this->_recorder_block) // 有内容就录取视频
        {
            this->videoRecorder->write(this->myFrames.front());
            this->myFrames.pop();
        }
        else if (!this->_if_record)
        {
            sleep(1);
        }
    }
    this->videoRecorder->close(); // 关闭录像
    this->_if_record = false;     // 记录标志位重新初始化成false
    this->nh->setParam("/radar2026/Recorder", false);
    this->logger->critical("VideoRecorderLoop Exit");
}

void Radar::spin() // 主控制循环
{
    // TODO: 增加更多标志位来扩展流程控制
    this->init();                        // 雷达初始化
    assert(depthQueue && armorDetector); // 检查是否初始化

#if !(defined UseOneLayerInfer)
#ifdef UsePointCloudSepTarget
    assert(movementDetector);
#else
    assert(carDetector);
#endif
#endif

    assert(cameraThread && myLocation && mapMapping && warningFunc && myUART && mySerial && videoRecorder);

#ifdef ExperimentalOutput
    assert(myExpLog);
#endif

    if (!this->_init_flag) // 如果启动标志位为false直接退出循环
        return;
    std::string param_name; // 加载相关参数
    if (this->nh->searchParam("/radar2026/ExitProgram", param_name))
    {
        this->nh->getParam(param_name, this->ExitProgramSiginal);
    }
    else
    {
        ROS_WARN("Parameter ExitProgram not defined");
    }
    if (this->nh->searchParam("/radar2026/Recorder", param_name))
    {
        this->nh->getParam(param_name, this->VideoRecorderSiginal);
    }
    else
    {
        ROS_WARN("Parameter Recorder not defined");
    }

#ifdef ShowDepth
    if (this->nh->searchParam("/gui/CoverDepth", param_name))
    {
        this->nh->getParam(param_name, this->_if_coverDepth);
    }
    else
    {
        ROS_WARN("Parameter CoverDepth not defined");
    }
#endif

    if (this->ExitProgramSiginal == true)
    {
        this->stop();
        return;
    }
    this->_if_record = VideoRecorderSiginal;
    if (!this->mapMapping->_is_pass()) // 地图定位检查
    {
        this->logger->info("Locate pick start ...Process");
        // TODO: Fix here
        Mat rvec, tvec;
        unique_lock<shared_timed_mutex> ulk(myMutex_cameraThread);
        try
        {
            if (!this->myLocation->locate_pick(this->cameraThread, this->ENEMY, rvec, tvec, this->K_0_Mat, this->C_0_Mat, this->E_0_Mat))
            {
                ulk.unlock();
                return;
            }
            ulk.unlock();
        }
        catch (const std::exception &e)
        {
            this->logger->error(e.what());
            return;
        }
        this->mapMapping->push_T(rvec, tvec);
        this->warningFunc->push_T(rvec, tvec);
#if defined UseMonocular
        this->monocular->push_T(rvec, tvec);
#endif
        this->logger->info("Locate pick Done");
    }
    if (!this->_thread_working && this->is_alive) // 启动所有线程
    {
        this->logger->info("Thread starting ...Process");
        this->_thread_working = true;
        if (!this->__RosSpinLoop_working)
        {
            this->__RosSpinLoop_working = true;
            this->rosSpinLoop = thread(std::bind(&Radar::RosSpinLoop, this));
        }
        if (!this->__MainProcessLoop_working)
        {
            this->__MainProcessLoop_working = true;
            this->processLoop = thread(std::bind(&Radar::MainProcessLoop, this));
        }
        if (!this->__VideoRecorderLoop_working)
        {
            this->__VideoRecorderLoop_working = true;
            this->videoRecoderLoop = thread(std::bind(&Radar::VideoRecorderLoop, this));
        }
        this->logger->info("Thread starting ...Done");
    }
    if (!this->mySerial->_is_open() && this->is_alive) // 启动串口
    {
        this->logger->info("Serial initing ...Process");
        this->mySerial->initSerial(this->SerialPortName, this->PASSWORD);
        this->logger->info("Serial initing ...Done");
    }
    if (!this->_Ser_working && this->mySerial->_is_open() && this->is_alive) // 启动串口读写
    {
        this->logger->info("SerThread initing ...Process");
        this->_Ser_working = true;                                      // 设置工作标志
        this->serRead = thread(std::bind(&Radar::SerReadLoop, this));   // 创建读线程
        this->serWrite = thread(std::bind(&Radar::SerWriteLoop, this)); // 创建写线程
        this->logger->info("SerThread initing ...Done");
    }
    if (myFrames.size() > 0 && this->is_alive && !this->_if_record) // 帧数据清理
    {
        myFrames.pop();
    }
}

void Radar::stop() // 关闭雷达程序
{
    this->is_alive = false;
    this->logger->warn("Start Shutdown Process...");
    this->logger->flush();
    if (this->cameraThread->is_open())
        this->cameraThread->stop();
    if (this->_thread_working) // 关闭所有线程
    {
        this->_thread_working = false;
        if (this->__RosSpinLoop_working)
        {
            this->__RosSpinLoop_working = false;
            this->rosSpinLoop.join();
        }
        if (this->__MainProcessLoop_working)
        {
            this->__MainProcessLoop_working = false;
            this->processLoop.join();
        }
        if (this->__VideoRecorderLoop_working)
        {
            this->__VideoRecorderLoop_working = false;
            this->videoRecoderLoop.join();
        }
        if (this->_Ser_working)
        {
            this->_Ser_working = false;
            this->serRead.join();
            this->serWrite.join();
        }
    }
    this->armorDetector->unInit();

#if !(defined UsePointCloudSepTarget || defined UseOneLayerInfer)
    this->carDetector->unInit();
#endif

#ifdef ExperimentalOutput
    this->myExpLog->uninit();
#endif

    ros::shutdown(); // 关闭ROS节点
    this->logger->warn("Program Shutdown");
}

bool Radar::alive() // 检查雷达程序是否运行
{
    return this->is_alive;
}