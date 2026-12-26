#include<iostream>
using namespace std;
class SimpleCircle{
    private:
        int *itsRadius;
    public:
        SimpleCircle(int r){
            itsRadius=new int(r);
        }
        ~SimpleCircle(){
            delete itsRadius;
        }
        int getRadius(){
            return *itsRadius;
        }
        double getArea(){
            return 3.14*(*itsRadius)*(*itsRadius);
        }
        void setRadius(int r){
            *itsRadius=r;
        }
};
int main(){
    SimpleCircle o(10);
    cout<<"r="<<o.getRadius()<<endl;
    cout<<"面积="<<o.getArea()<<endl;
    o.setRadius(5);
    cout<<"修改后r="<<o.getRadius()<<endl;
    cout<<"修改后面积="<<o.getArea()<<endl;
    return 0;
}
