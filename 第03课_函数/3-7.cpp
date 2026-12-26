#include<iostream>
using namespace std;
short int aaa(unsigned short int aa,unsigned short int bb){
    if(bb==0){
        return -1;
    }
    else{
        return aa/bb;
    }
}
int main(){
    unsigned short int a,b;
    cin>>a>>b;
    cout<<aaa(a,b)<<endl;
    return 0;
}
