#include <algorithm>
#include <array>
#include <vector>
#include <set>
#include <map>
#include <iostream>
#include <cassert>
#include <functional>
using namespace std;
using V=vector<int>;
using Records=set<V>;
using Data=array<map<V,int>,8>;
int P,D,K,Q,T;
int code(int x,int y,int k=0){return (x<<8)+(y<<1)+k;}
int rev(int p){int x=p>>8,y=(p>>1)&127;return code(y,x,(x&&y)?(p&1)^1:0);}
int slots(V& a){
    sort(a.begin(),a.end());int k=0;
    for(int x:a){if(k&&a[k-1]==x)--k;else a[k++]=x;}
    a.resize(k);return k;
}
void make(int h,int c,vector<Data>& db){
    V C;
    const int gap=D+2*h;
    auto record=[&](){
        V U,Vv;
        for(int x:C){

            for(int z=P;z;z&=z-1)Vv.push_back(x+__builtin_ctz(z));
            for(int z=Q;z;z&=z-1)U.push_back(x+__builtin_ctz(z));
        }
        int u=slots(U),v=slots(Vv);
        if((h>D&&max(u,v)>10-c))return;
        int a[64]{},b[64]{},mn[64],mx[64],du=0,dv=0;
        for(int x:U)if(!a[x%h]++){mn[x%h]=x;++du;}
        for(int x:Vv)if(!b[x%h]++){mx[x%h]=x;++dv;}
        if(max(du,dv)>min(K-1,10-c))return;
        int flags=0;for(int x:C)if(binary_search(C.begin(),C.end(),x+1)&&binary_search(C.begin(),C.end(),x+T))flags=1;
        for(int s=0;s<=h;++s){
            V t;
            for(int j=0;j<h;++j){
                int f=(j+s)%h;
                if(s==h){
                    if(a[f])t.push_back(code(a[f],0));
                    if(b[j])t.push_back(code(0,b[j]));
                }else if(a[f]||b[j]){
                    int p=0;
                    if(a[f]&&b[j])p=((mx[j]-mn[f]+s)/h)&1;
                    t.push_back(code(a[f],b[j],p));
                }
                if(t.size()>min(K-1,10-c))break;
            }
            if(t.size()>min(K-1,10-c)||t.size()<2+(s==h))continue;
            sort(t.begin(),t.end());
            auto& bits=db[s][c][t];bits|=1<<flags;
        }
    };

    function<void(int,int)> generate=[&](int n,int l){
        if(!n){record();return;}
        for(int i=1;i<=(l?gap:D);++i){
            C.push_back(C.back()+i);generate(n-1,l-(i>D));C.pop_back();
        }
    };
    C={0};generate(c-1,K-4);
}
bool feasible(vector<V> a,int i=0){
    while(i<a.size()&&a[i].empty())++i;
    if(i==a.size())return true;
    if(a[i].size()>a.size()-1-i)return false;
    auto orig=a[i];
    function<bool(int)> step=[&](int j){
        if(a[i].empty())return feasible(a,i+1);
        if(a.size()-j<a[i].size())return false;
        int p=a[i].back();a[i].pop_back();
        set<V> known;
        for(int z=i+1;z<a.size();++z){
            if(a[z].empty()||a[z][0]<0||!known.insert(a[z]).second)continue;
            auto at=lower_bound(a[z].begin(),a[z].end(),rev(p));
            if(at==a[z].end()||*at!=rev(p))continue;
            V keep=a[z];a[z].erase(at);a[z].insert(a[z].begin(),-1);
            // Skip the marked neighbors during this single vertex.
            if(a[i].empty()){
                auto b=a;
                for(auto& v:b)if(!v.empty()&&v[0]<0)v.erase(v.begin());
                if(feasible(b,i+1))return true;
            }else if(step(j+1))return true;
            a[z]=move(keep);
        }
        a[i].push_back(p);return false;
    };
    return step(i+1);
}
int main(int argc,char**argv){

    P=atoi(argv[1]);Q=atoi(argv[2]);K=atoi(argv[3]);T=atoi(argv[4]);D=31-__builtin_clz(P|Q);
    for(int h=2;h<=8*D;++h){
        vector<Data> db(h+1);
        const int cap=h<=D?7:5;
        for(int c=1;c<=cap;++c)make(h,c,db);
        for(int s=0;s<=h;++s)for(int r=4;r<=(K);++r){
            vector<V> ans;int freq[16384]{};int ok=0,bits=0;V sizes;
            function<void(int,int,int,int,map<V,int>::const_iterator)> gen=
            [&](int rem,int lo,int flag,int u,map<V,int>::const_iterator first){
                int n=r-ans.size();
                if(!n){
                    if(rem||u<12||!(flag&2))return;
                    for(auto& t:ans)for(int a:t)if(freq[a]!=freq[rev(a)])return;
                    if(!feasible(ans))return;
                    int twice=0;
                    for(auto& t:ans)twice+=t.size();
                    if(s<h && h<=6&&2*twice>r*r)return;
                    if(h==2&&(s<h||r==4||r==5))return;
                    if(h==3&&s==h&&r>=4&&twice==r*(r-1))return;
                    ++ok;bits|=flag;return;
                }
                for(int c=lo;c<=min(cap,rem/n);++c){
                    auto& choices=db[s][c];
                    for(auto it=c==lo?first:choices.begin();it!=choices.end();++it){
                        auto& t=it->first;if(t.size()>=r)continue;
                        int du=0;for(int a:t){du+=a>>8;freq[a]++;}
                        ans.push_back(t);sizes.push_back(c);
                        gen(rem-c,c,it->second|flag,u+du,it);
                        ans.pop_back();sizes.pop_back();
                        for(int a:t)--freq[a];
                    }
                }
            };
            gen(10,1,0,0,db[s][1].begin());
            if(ok)cout<<h<<" "<<s<<" "<<r<<" "<<ok<<" "<<bits<<endl;
            
        }
        cerr<<h<<" done\n";
    }
}
