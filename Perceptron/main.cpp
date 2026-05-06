#include<iostream>
#include<vector>

using namespace std;

class Perceptron{
private:
    vector<double>weights;       //权重(包含偏置项，weights[0]是偏置项)
    double learning_rate;       //学习率
    int epochs;                 //学习轮数

    //阶跃函数(激活函数)：核心判断逻辑
    int activation(double sum){
        //总和》0输出1,否则输出0
        return sum>0?1:0;
    }

public:
    //构造函数：初始化权重，学习率，训练轮数
    //input_size:输入特征数(与门是2个输入，所以传2)
    Perceptron(int input_size,double lr=0.1,int ep =10)
        :learning_rate(lr),epochs(ep){
        //权重初始化：偏置项(*1+输入1*权重1+输入2*权重2)
        weights.resize(input_size+1,0.0);
    }

    //预测函数：根据输入和当前权重，输出预测结果
    int predict(const vector<double>& inputs){
        //第一步：计算加权和(偏置项*1+输入1*权重1+输入2*权重2)
        double sum = weights[0];    //先加偏置项(b*1)
        for(int i=0;i<inputs.size();i++){
            sum += inputs[i]*weights[i+1];  //输入1*权重1+1
        }
        //第二步：通过阶跃函数得到输出
        return activation(sum);
    }

    //训练函数：根据训练数据更新权重
    //x：训练输入集(每一行是一组输入，比如[0,0],[0,1])
    //y：训练标签集(每一个值是对应输入的正确输出)
    void fit(const vector<vector<double>>& X, const vector<int>& y) {
        // 新增标记：记录是否已经触发过"误差为0"的情况
        bool zero_error_triggered = false;
        
        // 迭代训练epochs轮
        for (int epoch = 0; epoch < epochs; ++epoch) {
            double total_error = 0;  // 记录本轮误差，看是否收敛
            // 遍历每一组训练数据
            for (int i = 0; i < X.size(); ++i) {
                // 1. 预测当前输入的结果
                int y_pred = predict(X[i]);
                // 2. 计算误差：正确值 - 预测值
                int error = y[i] - y_pred;
                total_error += abs(error);  // 累计误差（绝对值）
             
                // 3. 更新权重（核心学习规则）
                // 先更新偏置项（weights[0]）
                weights[0] += learning_rate * error * 1;  // 偏置项的输入固定为1
                // 再更新每个输入对应的权重
                for (int j = 0; j < X[i].size(); ++j) {
                    weights[j + 1] += learning_rate * error * X[i][j];
                }
            }
            // 打印每轮的误差（可选，方便观察训练过程）
            cout << "Epoch " << epoch + 1 << ", Total Error: " << total_error << endl;
            
            if (total_error == 0) {
                if (zero_error_triggered) {
                    // 如果已经触发过一次误差为0，且又完成了一轮训练，就终止
                    break;
                } else {
                    // 第一次触发误差为0，标记为true，继续下一轮训练
                    zero_error_triggered = true;
                }
            }
            // ==================================
        }
    }
    
    //辅助函数：打印最终的权重(方便查看训练结果)
    void printWeights(){
        cout<<"最终权重(偏置b="<<weights[0]<<",w1="<<weights[1]<<",w2="<<weights[2]<<")"<<endl;
    }
};

//主函数：测试感知机实现与门
int main(){
    //1.准备与门的训练数据
    //输入集：4组输入，每组2个值(对应x1,x2)
    vector<vector<double>>x={{0,0},{0,1},{1,0},{1,1}};
    //标签集：与门的正常输出(只有两个输入都为i1时，输出1)
    vector<int>y={0,0,0,1};

    //2.创建感知机实例：输入特征数=2,学习率=0.1,训练轮数=10
    Perceptron perceptron(2,0.1,10);

    //3.训练感知机
    cout<<"开始训练感知机(与门):"<<endl;
    perceptron.fit(x,y);

    //4.打印训练后的权重
    perceptron.printWeights();

    //5.测试感知机的预测效果
    cout<<"\n测试与门预测结果:"<<endl;
    for(const auto& inputs:x){
        int result=perceptron.predict(inputs);
        cout<<inputs[0]<<"AND"<<inputs[1]<<"="<<result<<endl;
    }
    return 0;
}