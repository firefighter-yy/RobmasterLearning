#include <iostream>

int main()
{
    auto a = 2;         // int a=2
    auto b = 1.25;      // float b=1.25
    auto c = 3.1415926; // double c=3.1415926
    auto d = 'd';       // char d='d'

    std::cout << "输出a:" << a << std::endl;
    std::cout << "输出b:" << b << std::endl;
    std::cout << "输出c:" << c << std::endl;
    std::cout << "输出d:" << d << std::endl;

    return 0;
}