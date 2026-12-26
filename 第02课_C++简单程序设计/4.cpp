#include<iostream>
using namespace std;
int main(){
    int a,b,c,n,a3,b3,c3;
    cin>>n;
    a=n/100;
    b=n/10-10*a;
    c=n-100*a-10*b;
    a3=a*a*a;
    b3=b*b*b;
    c3=c*c*c;
    if(n==a3+b3+c3){
        cout<<n<<"是水仙花数"<<endl;
    }
    else{
        cout<<n<<"不是水仙花数"<<endl;
    }
    cout<<"水仙花数一共有： "<<endl;
    for(int i=100;i<=999;i++){
        a=i/100;
        b=i/10-10*a;
        c=i-100*a-10*b;
        a3=a*a*a;
        b3=b*b*b;
        c3=c*c*c;
        if(i==a3+b3+c3){
            cout<<i<<" ";
        }
    }
    return 0;
}
