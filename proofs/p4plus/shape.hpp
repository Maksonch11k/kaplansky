#pragma once
#include <bits/stdc++.h>
using namespace std;
constexpr int longRow=4,shortRow=1,radix=longRow-1;
using M=uint64_t;
struct Block{
    int len,cnt;vector<int> A,V,C;
};
vector<Block>B;
void addBlocks(int m){
    int limit=1;
    for(int i=1;i<m;i++)limit*=radix;
    for(int g=0;g<limit;g++){
        int a=0,rem=g;Block b;b.cnt=m;M v=0,u=0;
        for(int i=0;i<m;i++){
            b.C.push_back(a);
            u^=((M(1)<<shortRow)-1)<<a;
            v^=((M(1)<<longRow)-1)<<a;
            if(i+1<m){a+=1+rem%radix;rem/=radix;}
        }
        b.len=a+longRow;
        for(int i=0;i<b.len;i++){
            if(v>>i&1)b.V.push_back(i);
            if(u>>i&1)b.A.push_back(i);
        }
        B.push_back(b);
    }
}
void setup(){
    for(int i=1;i<=9;i++)addBlocks(i);
}
