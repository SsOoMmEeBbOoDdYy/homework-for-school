#include<iostream>
#include "5-13.cpp"
using namespace std;
int main(){
    X x;
    Y y;
    Z z;
    cout<<"i0="<<x.iii()<<endl;
    y.g(&x);
    cout<<"i1="<<x.iii()<<endl;
    z.f(&x);
    cout<<"i2="<<x.iii()<<endl;
    h(&x);
    cout<<"i3="<<x.iii()<<endl;
    return 0;
}
