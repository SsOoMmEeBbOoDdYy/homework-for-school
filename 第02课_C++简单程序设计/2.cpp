#include<iostream>
using namespace std;
int main(){
    int score;
    cin>>score;
    if(score<0||score>10){
        cout<<"分数输入有误";
    }
    else if(score>=9){
        cout<<"这部电影简直就是经典";
    }
    else if(score>=7){
        cout<<"这部电影非常好";
    }
    else if(score>=5){
        cout<<"这部电影比较一般";
    }
    else{
        cout<<"这部电影简直就是烂片";
    }
    return 0;
}
