#include<bits/stdc++.h>
using namespace std;
using S=set<int>;
S product(S A,S B){
 S V;
 for(int i:A)for(int j:B)if(!V.erase(i+j))V.insert(i+j);
 return V;
}
void print(S A){for(int i:A)cout<<i<<",";cout<<" ";}
int main(){
 for(int p=2;p<=8;p++)for(int q=-14;q<=p/2;q++){
    if(gcd(p,q)!=1||(p==2&&q==1)||(p==8&&q!=1))continue;
    S P={0,p,2*p,q,q+p},D;
    for(int i:P)for(int j:P)if(i!=j)D.insert(i-j);
    set<S>A={{0}};
    for(int c=1;c<=7;c++){
       set<S>next;
       for(auto&C:A){
           S V=product(P,C),U=product({0,p},C);
           if(c+V.size()<=8||(U.size()>=12&&c+V.size()<=10)){
              cout<<p<<" "<<q<<" "<<c<<" "<<U.size()<<" "<<V.size()<<" ";
              print(C);print(U);print(V);cout<<"\n";
           }
           if(c<7&&V.size()<=10-7+5*(7-c))for(int i:C)for(int j:D){
              if(C.count(i+j))continue;
              int t=min(0,i+j);S N={i+j-t};
              for(int x:C)N.insert(x-t);
              next.insert(move(N));
           }
       }
       A.swap(next);
    }
 }
}
