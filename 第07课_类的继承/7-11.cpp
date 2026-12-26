#include<iostream>
using namespace std;
class BaseClass{
    public:
        int fn1(){
            return 1;
        }
        int fn2(){
            return 2;
        }
};
class DerivedClass : public BaseClass{
    public:
        int fn1(){
            return 3;
        }
        int fn2(){
            return 4;
        }
};
int main(){
    DerivedClass text;
    BaseClass* p1=&text;
    DerivedClass* p2=&text;
    cout<<text.fn1()<<" "<<p1->fn1()<<" "<<p2->fn1()<<endl;
    cout<<text.fn2()<<" "<<p1->fn2()<<" "<<p2->fn2()<<endl;
    return 0;
}
