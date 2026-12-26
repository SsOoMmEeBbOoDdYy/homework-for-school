#include<iostream>
using namespace std;
class X;
class Y
{
    public:
        void g(X* x);
};
class Z
{
    public:
        void f(X* x);
};
void h(X* x);
class X
{
    private:
        int i=0;
    public:
        int iii(){
            return i;
        }
        friend void h(X* x);
        friend void Y::g(X* x);
        friend class Z;
};
void Y::g(X* x){
    x->i+=1;
}
void Z::f(X* x){
    x->i=5;
}
void h(X* x){
    x->i+=10;
}
