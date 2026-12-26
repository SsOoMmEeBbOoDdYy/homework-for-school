#include<iostream>
using namespace std;
class Shape{
    public:
        virtual double getArea()=0;
        virtual double getPerim()=0;
        virtual ~Shape(){}
};
class Rectangle : public Shape{
    private:
        double a,b;
    public:
        Rectangle(double aa,double bb){
            a=aa;
            b=bb;
        }
        double getArea(){
            return a*b;
        }
        double getPerim(){
            return 2*(a+b);
        }
};
class Circle : public Shape{
    private:
        double r;
    public:
        Circle(double rr){
            r=rr;
        }
        double getArea(){
            return 3.14*r*r;
        }
        double getPerim(){
            return 2*3.14*r;
        }
};
int main(){
    Shape *p;
    Rectangle a(2,3);
    Circle b(2);
    p=&a;
    cout<<"矩形面积："<<p->getArea()<<" 周长："<<p->getPerim()<<endl;
    p=&b;
    cout<<"圆面积："<<p->getArea()<<" 周长："<<p->getPerim()<<endl;
    return 0;
}
