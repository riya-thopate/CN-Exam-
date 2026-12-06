#include<iostream>
#include<string>
using namespace std;

int main(){
    string bits;
    cout<<"enter binary data : ";
    cin>>bits;

    //1.unipolar nrz
    cout<<"\nUnipolar NRZ : ";
    for(char b: bits ){
        if(b=='1')
        cout<<"+V";

        else 
        cout<<"0V";
    }
    //2.polar NRZ
    cout<<"\nPolar NRZ : ";
    for(char b : bits ){
        if(b=='1')
        cout<<"+V";

        else 
        cout<<"-V";
    }
    //3.NRZ Inverted
    cout<<"\nNRZ Inverted : ";
    char level='-';
    for(char b: bits ){
        if(b=='1')
        level=(level=='+')? '-' : '+';
        cout<<level<<" ";
    }
    //4.biploar AMI
    cout<<"\nBipolar AMI : ";
    char last = '-';
    for(char b : bits ){
        if(b=='0')
        cout<<"0";
        else{
            last=(last=='+')? '-' : '+';
            cout<<last<<" ";
        }
    }
    //5.Manchdester 
    cout<<"\nManchester : ";
    for(char b : bits ){
        if(b=='0')
        cout<<"High-Low";

        else
        cout<<"Low-High";
    }
    //6.differential manchester 
    cout<<"\nDifferential Manchester : ";
    level='+';
    for(char b : bits ){
        if(b=='0')
        level=(level=='+')? '-' : '+';
        cout<<level;
        level=(level=='+')? '-' : '+';
        cout<<level <<" ";
    }
    return 0;
}