#include<iostream>
using namespace std;
int main(){
    double I,m;
    cin>>I;
    if(I<=100000){
        m=0.1*I;
    }
    else if(I<=200000){
        m=10000+0.075*(I-100000);
    }
    else if(I<=400000){
        m=10000+7500+0.05*(I-200000);
    }
    else if(I<=600000){
        m=10000+7500+10000+0.03*(I-400000);
    }
    else if(I<=1000000){
        m=10000+7500+10000+6000+0.015*(I-600000);
    }
    else{
        m=10000+7500+10000+6000+6000+0.01*(I-1000000);
    }
    cout<<m;
    return 0;
}
