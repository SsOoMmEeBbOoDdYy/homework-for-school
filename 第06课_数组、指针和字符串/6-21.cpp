#include<iostream>
using namespace std;
int tongji(char work[]){
    int k=0;
    for(int i=0;work[i]!='\0';i++){
        if((work[i]>='A'&&work[i]<='Z')||(work[i]>='a'&&work[i]<='z')){
            k+=1;
        }
    }
    return k;
}
int main(){
    char in[1000];
    cout<<"请输入英文句子："<<endl;
    cin.getline(in,1000);
    cout<<"字母个数："<<tongji(in)<<endl;
    return 0;
}
