#include <iostream>

template <typename T>
T getMax(T a,T b) {
    return (a>b) ? a : b;
}

int main()
{
    int i=getMax(10,5);
    double d =getMax(3.14,2.99);
    return 0;
}