#include<iostream>
using namespace std;
class Shape{
    public:
        double s,c;
};
class Rectangle : public Shape{
    public:
        int a,b;
        int getArea(int a,int b){
            return a*b;
        }
};
class Circle : public Shape{
    public:
        int r;
        double getArea(int r){
            return r*r*3.14;
        }
};
class Square : public Rectangle{
};
int main(){
    Rectangle AAA;
    Square BBB;
    Circle CCC;
    AAA.a=2;
    AAA.b=3;
    BBB.a=3;
    CCC.r=2;
    cout<<AAA.getArea(AAA.a,AAA.b)<<" "<<BBB.getArea(BBB.a,BBB.a)<<" "<<CCC.getArea(CCC.r);
    return 0;
}
