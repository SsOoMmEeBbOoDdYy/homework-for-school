#include<iostream>
#include<string.h>
using namespace std;
int main(){
    char a[100];
    cin>>a;
    int s=strlen(a),i,wow=0;
    double ss=0.5*s;
    for(i=0;i<ss;i++){
        if(a[i]!=a[s-1-i]){
            wow=1;
            break;
        }
    }
    if(wow==1){
        cout<<a<<"不是回文数"<<endl;
    }
    else{
        cout<<a<<"是回文数"<<endl;
    }
    return 0;
}
