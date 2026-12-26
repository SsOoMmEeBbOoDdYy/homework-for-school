#include<iostream>
using namespace std;
class Cat{
    private:
        static int numOfCats;
    public:
        Cat(){
            numOfCats++;
        }
        ~Cat(){
            numOfCats--;
        }
        static int getNumOfCats(){
            return numOfCats;
        }
};
int Cat::numOfCats=0;
int main(){
    cout<<Cat::getNumOfCats()<<endl;
    Cat a;
    cout<<Cat::getNumOfCats()<<endl;
    {
        Cat b;
        Cat c;
        cout<<Cat::getNumOfCats()<<endl;
    }
    cout<<a.getNumOfCats()<<endl;
    return 0;
}
