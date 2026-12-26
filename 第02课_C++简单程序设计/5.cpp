#include<iostream>
using namespace std;
int main(){
    int n,a,aa[100],sum=0;
    cin>>n>>a;
    aa[0]=0;
    for(int i=1;i<=n;i++){
        aa[i]=aa[i-1]*10+a;
    }
    for(int i=1;i<=n;i++){
        sum+=aa[i];
    }
    cout<<"总和为: "<<sum<<endl;
    return 0;
}
