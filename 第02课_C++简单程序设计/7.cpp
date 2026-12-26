#include<iostream>
using namespace std;
int main(){
    int a[21];
    a[1]=1;
    a[2]=1;
    for(int i=3;i<=20;i++){
        a[i]=a[i-1]+a[i-2];
    }
    for(int i=1;i<=20;i++){
        cout<<"第"<<i<<"个月："<<a[i]<<"对兔子"<<endl;
    }
    return 0;
}
