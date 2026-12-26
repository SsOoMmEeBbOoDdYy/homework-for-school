#include<iostream>
using namespace std;
bool zhi(int aa){
    if(aa<=1){
        return 0;
    }
    for(int i=2;i<aa;i++){
        if(aa%i==0){
            return 0;
        }
    }
    return 1;
}
int main(){
    int a;
    cin>>a;
    if(zhi(a)){
        cout<<a<<"是质数"<<endl;
    }
    else{
        cout<<a<<"不是质数"<<endl;
    }
    return 0;
}
