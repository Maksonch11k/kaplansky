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
int P[4],D,J;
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
            U.push_back(x);U.push_back(x+J);
            for(int j:P)Vv.push_back(x+j);
        }
        int u=slots(U),v=slots(Vv);
        if(u>((J==4&&h<=5)?2:1)*(12-c)||v>((J==4&&h==4)?2:1)*(12-c))return;
        int a[64]{},b[64]{},mn[64],mx[64],du=0,dv=0;
        for(int x:U)if(!a[x%h]++){mn[x%h]=x;++du;}
        for(int x:Vv)if(!b[x%h]++){mx[x%h]=x;++dv;}
        if(max(du,dv)>min(7,12-c))return;
        int flags=(u<2*c?1:0)|(C.back()>=J?2:0)|(C.back()>=4?4:0);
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
                if(t.size()>min(7,12-c))break;
            }
            if(t.size()>min(7,12-c)||t.size()<2+(s==h))continue;
            sort(t.begin(),t.end());
            auto& bits=db[s][c][t];bits|=1<<flags;
        }
    };
    if(c<=4||(J==4&&h<=5)){
        function<void(int)> generate=[&](int n){
            if(!n){record();return;}
            for(int i=1;i<=gap;++i){C.push_back(C.back()+i);generate(n-1);C.pop_back();}
        };
        C={0};generate(c-1);
    }else{
        // |U| <= 12-c <= 7 so at most three J-chains.
        int a[3]{},b[3]{};
        function<void(int,int)> gen=[&](int n,int l){
            if(!n){
                C.clear();
                for(int i=0;i<l;++i)for(int j=0;j<b[i];++j)C.push_back(a[i]+J*j);
                sort(C.begin(),C.end());int chains=0;
                for(int i=0;i<c;++i){
                    if(i&&(C[i]<=C[i-1]||C[i]-C[i-1]>gap))return;
                    if(!binary_search(C.begin(),C.end(),C[i]-J))++chains;
                }
                if(chains==l)record();
                return;
            }
            if(l==3)return;
            int lo=0,hi=0;
            if(l){
                lo=a[l-1]+1;
                for(int i=0;i<l;++i)hi=max(hi,a[i]+J*(b[i]-1)+gap);
            }
            for(a[l]=lo;a[l]<=hi;++a[l])for(b[l]=l==2?n:1;b[l]<=n;++b[l])
                gen(n-b[l],l+1);
        };
        gen(c,0);
    }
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
    J=atoi(argv[1]);D=J==3?3:5;
    P[0]=0;P[1]=1;P[2]=2;P[3]=D;
    for(int h=atoi(argv[2]);h<=atoi(argv[3]);++h){
        vector<Data> db(h+1);
        const int cap=J==4&&h<=5&&h!=4?7:6;
        for(int c=1;c<=cap;++c)make(h,c,db);
        for(int s=0;s<=h;++s)for(int r=4;r<=8;++r){
            vector<V> ans;int freq[4096]{};int ok=0,bits=0;V sizes;
            function<void(int,int,int,int,map<V,int>::const_iterator)> gen=
            [&](int rem,int lo,int flag,int u,map<V,int>::const_iterator first){
                int n=r-ans.size();
                if(!n){
                    if(rem||u<14)return;
                    for(auto& t:ans)for(int a:t)if(freq[a]!=freq[rev(a)])return;
                    if(!feasible(ans))return;
                    if(s<h && (h<=4||J==4&&h<=6)) {
                        int twice=0;
                        for(auto& t:ans)twice+=t.size();
                        // INNER10: h=3,4. For J=4 we also invoke SECOND_RU and tri.py.
                        if(2*twice>r*r) return;
                    }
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
            gen(12,1,0,0,db[s][1].begin());
            if(ok)cout<<h<<" "<<s<<" "<<r<<" "<<ok<<" "<<bits<<endl;
            if(bits>1)return 1;
        }
        cerr<<h<<" done\n";
    }
}
