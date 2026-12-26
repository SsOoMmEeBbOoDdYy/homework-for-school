#include<iostream>
using namespace std;
class Point{
    private:
        int x,y;
    public:
        Point(int xx=0,int yy=0){
            x=xx;
            y=yy;
        }
        Point& operator++(){
            x++;
            y++;
            return *this;
        }
        Point operator++(int){
            Point temp=*this;
            x++;
            y++;
            return temp;
        }
        Point& operator--(){
            x--;
            y--;
            return *this;
        }
        Point operator--(int){
            Point temp=*this;
            x--;
            y--;
            return temp;
        }
        void show(){
            cout<<"("<<x<<","<<y<<")"<<endl;
        }
};
int main(){
    Point p(5,5);
    Point a,b,c,d;
    cout<<"p=";
    p.show();
    a=++p;
    cout<<"++p后 p=";
    p.show();
    cout<<"a=";
    a.show();
    b=p++;
    cout<<"p++后 p=";
    p.show();
    cout<<"b=";
    b.show();
    c=--p;
    cout<<"--p后 p=";
    p.show();
    cout<<"c=";
    c.show();
    d=p--;
    cout<<"p--后 p=";
    p.show();
    cout<<"d=";
    d.show();
    return 0;
}
