#include<iostream>
#include<string>
using namespace std;
void reverse(string &s){
    int len=s.length();
    if(len<=1){
        return;
    }
    char temp=s[0];
    s[0]=s[len-1];
    s[len-1]=temp;
    string middle=s.substr(1,len-2);
    reverse(middle);
    s=s.substr(0,1)+middle+s.substr(len-1,1);
}
int main(){
    string ss;
    cout<<"请输入要倒序的字符串"<<endl;
    cin>>ss;
    reverse(ss);
    cout<<ss<<endl;
    return 0;
}
