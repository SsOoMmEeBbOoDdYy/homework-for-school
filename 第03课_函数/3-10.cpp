#include<iostream>
using namespace std;
int ma(int a_1,int b_1){
    int i=1,to=min(a_1,b_1),mama=i;
    for(i=1;i<=to;i++){
        if((a_1%i==0)&&(b_1%i==0)){
            mama=i;
        }
    }
    return mama;
}
int mi(int a_2,int b_2){
    int i,fl=max(a_2,b_2),mimi=fl,kp=a_2+b_2-fl;
    for(i=fl;;i+=fl){
        if(i%kp==0){
            mimi=i;
            break;
        }
    }
    return mimi;
}
int main(){
    int a,b;
    cin>>a>>b;
    cout<<"最大公约数："<<ma(a,b)<<endl;
    cout<<"最小公倍数："<<mi(a,b)<<endl;
    return 0;
}
