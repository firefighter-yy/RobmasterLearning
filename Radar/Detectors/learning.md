# Detectors

## 学习内容
- Eigen矩阵
  1. 简介：
  	是一个高性能，开源的C++模板库，专注于线性代数，矩阵和向量运算，同时也包含数值求解，几何变换等功能。采用头文件形式，无须编译即可使用，并且通过表达式模板技术实现了接近手写优化的执行效率
  	
  2. 包含的主要头文件
  ```c++
  	#include <Eigen/Dense>			//包含所有矩阵/向量相关功能
  	#include <Eigen/Gemometry>		//几何变换（旋转，平移等）
  	#include <Eigen/Eigenvalues>		//特征值分解等
  ```
  
  3. 基本类型： Matrix
 	
 	Eigen的核心类是`Matrix`,模板参数如下：
 	```c++
       Matrix<typename Scalar, int RowsAtCompileTime, int ColsAtCompileTime, int Options = 0, int MaxRows = 0, int MaxCols = 0>
    ```
    `Scalar`：元素类型，如`float`,`double`,`int`,`std::complex<double>`等。

    `RowsAtCompileTime`/`ColsAtCompileTime`:编译期确定的行/列数。使用`Eigen::Dynamic`表示动态大小。
    
    `Options`：可选项，如`RowMajor`表示行主序存储（默认列主序）。
    
    `MaxRows`/`MaxCols`：最大尺寸（可选，用于优化）。

    `Eigen`为常用类型提供了别名：
    ![alt text](image.png)

  4. 矩阵创建与初始化
    
        4.1 构造函数
        ```c++
        MatrixXd m(3,4);    //3行4列，未初始化
        MatrixXf v(10);     //10维向量(列向量)
        Matrix3d A；        //3*3矩阵，未初始化
        ```
        4.2 静态工厂方法
        ```c++
        MatrixXd::Zero(3,4);        //全零矩阵
        MatrixXd::Ones(3,4);        //全1矩阵
        MatrixXd::Identity(3,3);    //单位矩阵
        MatrixXd::Random(3,4);      //随机矩阵（元素在[-1,1]）
        MatrixXd::Constant(3,4,2.0);    //所有元素为2.0

        VectorXd::LinSpaced(5,0,10);    //线性间隔向量:[0,2.5,5,7.5,10]
        ```
        4.3 逗号初始化
        ```c++
        Matrix3d m;
        m << 1,2,3,
             4,5,6,
             7,8,9;
        ```
        4.4 从数组/指针初始化
        ```c++
        double data[] = {1,2,3,4};
        Map<MatrixXd> m(data,2,2);  //将data映射为2*2矩阵
        ```
    5. 访问与修改元素
        
        使用圆括号`i,j`访问(索引从0开始) ：
        ```c++
        MatrixXd m(3,4);
        m(0,1)= 5.0;        //设置第0行第1列
        double x= m(2,3);   //读取第2行第3列
        ```
        对于向量，可使用`(i)`或`[i]`(推荐`()`)。
    6. 基本算术运算

        Eigen 重载了常用的算术运算符，并支持表达式模板以避免临时对象。
        ```c++
        MatrixXd A(3,3), B(3,3), C(3,3);
        // 加减乘除
        C = A + B;          // 矩阵加法
        C = A - B;          // 减法
        C = A * B;          // 矩阵乘法
        C = A * 2.0;        // 标量乘法
        C = 2.0 * A;        // 同上
        C = A / 2.0;        // 标量除法

        // 逐元素运算
        C = A.array() * B.array();   // 逐元素乘法
        C = A.array().sin();         // 逐元素正弦
        ```

        `注意`：使用`.array()`可将矩阵视为数组进行逐元素操作，否则`*`是矩阵乘法
    7. 线性代数功能

        7.1 求解线性方程组
        ```c++
        //Ax=b
        MatrixXd A(3,3);
        VectorXd b(3);
        //填充A和B ...

        //使用LU分解
        VectorXd x = A.lu().solve(b);   //最快，要求方阵非奇异

        //使用QR分解(适用于非方阵)
        VectorXd x = A.colPivHouseholderQr().solve(b);

        //使用SVD(最稳定，但较慢)
        VectorXd x = A.bdcSvd(ComputeThinU | ComputeThinV).solve(b);
        ```
        7.2 逆与行列式
        ```c++
        MatrixXd A(3,3);
        double det = A.determinant();
        MatrixXd inv = A.inverse();   //慎用，效率低且数值不稳定
        ```
        7.3 特征值
        ```c++
        EigenSolver<MatrixXd> es(A);
        VectorXd eigenvals = es.eigenvalues().real();  // 实部
        MatrixXd eigenvecs = es.eigenvectors();        // 特征向量矩阵
        ```
    8. 块操作

        块操作是提取或修改子矩阵的高效方式
        ```c++
        MatrixXd m(5,5);

        //取左上角3*3子块
        MatrixXd block = m.block(0,0,3,3);
        m.block(0,0,3,3) = MatrixXd::Identity(3,3);

        //取前两行
        MatrixXd rows = m.topRows(2);
        //取后三列
        MatrixXd cols = m.rightCols(3);

        //向量子块
        VectorXd v(10);
        VectorXd head = v.head(3);      //前3个元素
        VectorXd segment = v.segment(2,4);  //从索引2开始的4个元素
        ```
    9. 几何模块

        Eigen的Geometry模块提供了旋转，平移，缩放等变换类
        ```c++
        #include <Eigen/Geometry>

        // 旋转矩阵
        Matrix3d rot = Eigen::AngleAxisd(M_PI/2, Vector3d::UnitZ())

        // 欧拉角
        Vector3d euler(0.1, 0.2, 0.3);      // ZYX顺序
        Matrix3d rot = (Eigen::AngleAxisd(euler[0], Vector3d::UnitZ())
                      * Eigen::AngleAxisd(euler[1], Vector3d::UnitY())
                      * Eigen::AngleAxisd(euler[2], Vector3d::UnitX())).toRotationMatrix();
                      
        // 四元数
        Quaterniond q(rot);
        Vector3d rotated = q * Vector3d(1,0,0);

        // 变换 (平移+旋转)
        Affine3d T = Translation3d(1,2,3) * AngleAxisd(M_PI/2, Vector3d::UnitY());
        Vector3d p = T * Vector3d(1,0,0);
        ```
    10. 性能优化
        10.1 表达式模板
        Eigen将`a = b + c * d`这样的表达式编译为单次循环，避免中间临时变量。
        10.2 固定大小 vs 动态大小
        在编译器已知大小时，使用固定大小类型(如`Matrix3d`)可避免动态内存分配，提高效率
        10.3 内存对齐
        对于固定大小的向量化类型（如`Vector4d`），Eigen要求内存对齐。在动态分配时（如：`std::vector<Matrix4d>`）需要特殊处理:
        ```c++
        std::vector<Matrix4d, Eigen::aligned_allocator<Matrix4d>> vec;
        ```
        或者使用`Eigen::aligned_allocator`模板。
        10.4 避免冗余计算
        ```c++
        //不好：重复计算表达式
        for (int i = 0 ; i < 1000 ; ++i){
            result = a * b + c;
        }
        //好：预先计算
        MatrixXd ab = a * b;
        for (int i = 0 ; i < 1000 ; ++i){
            result = ab + c;
        }
        ```
        10.5 使用`.noalias()`
        当目标矩阵与右侧操作数没有别名时，使用`.noalias()`可避免临时对象：
        ```c++
        MatrixXd C = A * B;     //自动处理别名
        C.noalias() += A * B;   //明确告诉 Eigen 没有重叠
    11. 常见陷阱与注意事项

        - **索引从0开始**，与C++习惯一致。
        - **矩阵乘法与逐元素乘法：**`A*B`是矩阵乘法，`A.array()*B.array()`是逐元素乘法。
        - **大小不匹配：**Eigen在Debug模式下会进行断言检查，Release模式默认不检查（可通过`EIGEN_NO_DEBUG`控制）。
        - **浮点精度：**使用`double`而非`float`以获得更高精度，但需注意内存和速度。
        - **动态内存分配：**动态矩阵的构造可能分配内存，应避免在性能关键中循环构造。

    示例：
    ```c++
    #include <iostream>
    #include <Eigen/Dense>

    using namespace Eigen;
    using namespace std;

    int main(){
        //创建2*2矩阵
        Matrix2d A;
        A << 1, 2,
             3, 4;
        cout << "A = \n" << A << endl;

        // 向量
        Vector2d b(5,6);
        cout << "b = \n" << b << endl;


        // 求解线性方程组
        Vector2d x = A.lu().solve(b);
        cout << "x = \n" << x << endl;

        // 验证
        cout << "A*x = \n" << A * x << endl;

        // 特征值
        EigenSolver<Matrix2d> es(A);
        cout << "特征值: \n" << es.eigenvalues() << endl;

        return 0;
    }
    ```
    更多资料：
    [官方文档](https://libeigen.gitlab.io/eigen/docs-nightly/)
    [性能指南](https://libeigen.gitlab.io/eigen/docs-nightly/TopicWritingEfficientProductExpression.html)
    [Eigen教程](https://libeigen.gitlab.io/eigen/docs-nightly/group__TutorialMatrixClass.html)
    
- 在`depthProcesser.cpp`中投影核心公式：
	```c++
	ipBox << ((this->K_0 * pointsBox).array().rowwise() * (pointsBox.row(2).array().inverse())).topRows(2).matrix().cast<int>();
	```
	拆解如下：
	1. `K_0 * pointsBox`：内参矩阵 `K_0`（3×3)乘 `pointsBox`（3×N），得到 `3×N` 矩阵，每列是 `(u' = f_x*X_c + c_x*Z_c, v' = f_y*Y_c + c_y*Z_c, Z_c)`。
	2. `.array()` 将矩阵转为 Eigen 数组，允许逐元素操作。
	3. `.rowwise() * (pointsBox.row(2).array().inverse())`：将每一行的元素分别除以第三行（深度 Z_c），实现 `u = u'/Z_c`, `v = v'/Z_c`, `1 = 1`。注意这里使用了 `inverse()` 对每个元素求倒数，实际上是 `1/Z_c`。
	4. `.topRows(2)` 取前两行（u, v）。
	5. `.matrix()` 转回矩阵类型。
	6. `.cast<int>()` 将浮点数坐标转为整数像素坐标（向下取整）。
	结果： `ipBox`的每一列是`(u,v)`整数坐标，对应点云投影到图像上的位置。
	
- 在`depthProcesser.cpp`中投影核心公式：
	```c++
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
	```
	```c++
	for (int i = 0; i <MaxPointsNum; ++i)
	```
	- 遍历当前帧点云中的每一个点，最多`MaxPointsNum`个(通常是一个足够大的常数，比如20000）
	```c++
	if (dptBox(0, i) > 0)
	```
	- `dptBox`是一个`1*MaxPointsNum`的矩阵，存储了每个点在相机坐标系下的深度值(Z坐标，单位米)
	- 判断该点的深度是否为正（即在相机前方）
	    ```c++
	    if ((fabs(this->depth[ipBox(1, i)][ipBox(0, i)]) > Epsilon && dptBox(0, i) < this->depth[ipBox(1, i)][ipBox(0, i)]) 
        || fabs(this->depth[ipBox(1, i)][ipBox(0, i)]) < Epsilon)
    	```
    	**第一部分**：`fabs(depth[v][u]>Epsilon && dptBox(0,i) < depth[v][u]`
    	- `depth[v][u]`是当前深度图在像素`(u,v)`处已有的深度值(`v=ipBox(1,i)`,`u=ipBox(0,i)`)。
    	- `fabs(depth[v][u]) > Epsilon`表示该像素已经有有效的深度值(`Epsilon`是一个很小的正数，如0.0001，用来判断是否为0)。
    	- `dptBox(0,i)<depth[v][u]`表示新点的深度比旧深度更小(即更近)。
    	- 总：如果该像素已经有深度，并且新点更近，则应该用新深度替换旧深度（因为雷达测试去最近的点更可靠）
    	**第二部分**： `fabs(depth[v][u]<Epsilon`
    	- 表示该像素还没有任何有效深度。
    	- 此时无论新点深度多少，都应该填入。
    	```c++
    	this->depth[ipBox(1, i)][ipBox(0, i)] = dptBox(0, i);
    	```
    	- 执行更新：将像素`(u,v)`的深度设置为新点的深度`dptBox(0,i)`。
    	```c++
    	else
    		break;
    	```
    	- 如果当前点的深度`dptBox(0,i)<=0`（无效），则立即跳出循环，不再处理后面的点。
    	
