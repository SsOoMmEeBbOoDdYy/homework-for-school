#include<iostream>
using namespace std;
int getPower(int x,int y){
    if(y<0){
        return 0;
    }
    if(y==0){
        return 1;
    }
    return x*getPower(x,y-1);
}
double getPower(double x,int y){
    if(y==0){
        return 1;
    }
    if(y>0){
        return x*getPower(x,y-1);
    }
    return getPower(x,y+1)/x;
}
int main(){
    int a,m;
    double b;
    cin>>a>>b>>m;
    cout<<getPower(a,m)<<" "<<getPower(b,m)<<endl;
    return 0;
}
