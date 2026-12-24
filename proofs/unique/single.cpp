#include "coverage.hpp"
#include <iostream>
#include <array>
#include <map>
#include <set>
#include <vector>
#include <algorithm>
using namespace std;
using kap::Coverage;
using V=vector<int>;
int l(int a){return (a%2?-1:1)*(a/2+1);}
int tab[512][512];
V words[2048];
V shortword(V p) {
    V q;
    for(int x:p)if(!q.empty()&&x==-q.back())q.pop_back();else q.push_back(x);
    int a=0,b=q.size();
    while(b>a&&q[a]==-q[b-1]){a++;b--;}
    q=V(q.begin()+a,q.begin()+b);
    for(int k=1;2*k<=(int)q.size();k++)if(q.size()%k==0&&equal(q.begin()+k,q.end(),q.begin())){q.resize(k);break;}
    return q;
}
void init(){
    // [x^2,y] or [y^2,x], up to conjugacy and inversion.
    V u={1,1,2,-1,-1,-2},v={2,2,1,-2,-2,-1};
    int comm1=Coverage::label({u.data(),6}),comm2=Coverage::label({v.data(),6});
    if (comm1==1 || comm2==1) abort();

    words[1]={};
    for(int j=4;j<2048;j++){
        words[j]=words[j/4];words[j].push_back(l(j%4));
    }
    for(int a=1;a<512;a++)for(int b=1;b<a;b++){
        auto p=words[a];
        for(auto it=words[b].rbegin();it!=words[b].rend();++it)p.push_back(-*it);
        V q=shortword(p);
        int c=q.empty()?0:Coverage::label({q.data(),(int)q.size()});
        if(c==1)abort();

        if (c && q.size()<=4) abort();
        if (c==comm1 || c==comm2) c=0;
        if(c){
            int switches=0;
            for(int j=0;j<q.size();++j)switches+=abs(q[j])!=abs(q[(j+1)%q.size()]);
            int a=count_if(q.begin(),q.end(),[](int t){return abs(t)==1;});
            if(switches==2&&(a==2||a+2==q.size()))c=0;
        }
        tab[b][a]=tab[a][b]=c;
    }
}
using Star=array<int,4>; // direct: -1 or second (reversed) color.
vector<Star> stars;
int via(int root,int a,int b){
    int w=root*4+a;
    return b<0?w:w*4+(b^1);
}
int z[17],in[17],d1[17],outer[17];
int mode;
Star choice[5];
long long countall=0,passed=0;

int stat[7];
long long stats[20];
int okN[3][13];

int ids[2048][2048];
static_assert(kap::relation_data::count<=6000);
int f[6000];
bool known[6000];
int edge(int a,int b){
    if(a==b)return -1;
    if(a<b)swap(a,b);
    if(a<512)return tab[a][b];
    int &r=ids[a][b];
    if(!r){
       V w=words[a];
       for(auto it=words[b].rbegin();it!=words[b].rend();++it)w.push_back(-*it);
       V q=shortword(w);
       r=2+(q.empty()?-1:Coverage::label({q.data(),(int)q.size()}));
    }
    return r-2;
}
int append(int a,int i){
    return a!=1 && ((a%4)^1)==i ? a/4:a*4+i;
}
bool test(int k,V q){

    int C[17],E[17],count=0;
    fill_n(f,6000,0);
    fill_n(known,6000,false);
    for(int u:q)known[u]=true;
    auto same=[&](int a,int b){int id=edge(a,b);return id<0||known[id];};
    for(int i=0;i<17;i++){
        int h=0;
        while(h<count&&!same(z[i],C[h]))++h;
        if(h==count)C[count++]=z[i];
        E[i]=h;
        for(int j=0;j<i;j++){
            if((E[i]==E[j])!=same(z[i],z[j]))return false;
        }
    }
    if(count!=k)abort();
    ++okN[0][12-k];
    for(int i=0;i<17;i++)for(int j=0;j<i;j++)if(E[i]!=E[j]){
        int id=edge(z[i],z[j]);if(id)f[id]=-1;
    }
    for(int x:outer)if(x)for(int i=0;i<k;i++){int id=edge(C[i],x);if(id>0)f[id]=-1;}
    auto fits=[&](int id){
       if(id<0)return true;
       if(!id||f[id]<0)return false;
       if(f[id])return true;
       for(int a:q)if(!Coverage::possible(a,id)){f[id]=-1;return false;}
       f[id]=1;return true;
    };
    int cost=0;
    V F;
    for(int i=0;i<k;i++){
        int deg=0,maybe=0;
        for(int a=0;a<4;a++){
            int x=append(C[i],a);
            F.push_back(x);
            int forced=0,allow=0;
            for(int j=0;j<k;j++){
                int id=edge(C[j],x);
                forced+=id<0||known[id];
                allow+=fits(id);
            }
            if(forced>1)return false;
            deg+=forced;
            maybe+=allow>0;
        }
        if(deg>mode)return false;
        if(!maybe||(deg==2&&maybe<3))cost++;
        F.push_back(C[i]);
    }
    if(cost>(12-k)*mode)return false;
    ++okN[1][12-k];
    V miss;
    while(!F.empty()){
        int x=F.back();F.pop_back();
        int n=1;
        for(int j=0;j<F.size();)if(same(x,F[j])){F[j]=F.back();F.pop_back();++n;}else ++j;
        if(n%2)miss.push_back(x);
    }
    int need=0;
    for(int x:miss){
        bool ok=false;
        for(int y:miss)if(x!=y&&fits(edge(x,y))){ok=true;break;}
        need+=!ok;
    }
    if(need>5*(12-k))return false;
    ++okN[2][12-k];
    return true;
}

void record(const V& selected){
    auto same=[&](int a,int b){
        return a==b||find(selected.begin(),selected.end(),tab[a][b])!=selected.end();
    };
    int k=0;
    for(int i=0;i<17;i++){
        bool ok=true;
        for(int j=0;j<i;j++)if(same(z[i],z[j])){ok=false;break;}
        if(ok)k++;
    }
    stats[k]++;
    if(k<=12 && test(k,selected)){
        cout<<"survivor"<<endl;
        exit(1);
    }
}
bool consistent(const V& selected){
    auto same=[&](int a,int b){
        return a==b||find(selected.begin(),selected.end(),tab[a][b])!=selected.end();
    };
    for(int i=1;i<17;i++)if(outer[i]){
        for(int j=1;j<17;j++)if(same(outer[i],z[j]))return false;
    }
    for(int i=5;i<17;i++){
        for(int j=1;j<=4;j++)if(same(z[i],z[j])){
            int parent=(i-5)/3+1;
            if(parent==j)return false;
            int k=in[i];
            int back=in[j];
            if(k==back)return false;
            int w=5+3*(j-1)+k-(back<k);
            if(!same(z[parent],z[w]))return false;
        }
        for(int j=5;j<i;j++)if(same(z[i],z[j])){
            if(in[i]==in[j]||(mode==1&&d1[i]&&d1[j]))return false;
        }
    }
    return true;
}
void check(){
    ++countall;
    int id[130],weight[130],r=0,avail=0;
    for(int i=1;i<17;i++)for(int j=1;j<i;j++){
        if(j>=5&&(in[i]==in[j]||(mode==1&&d1[i]&&d1[j])))continue;
        int k=tab[z[i]][z[j]];if(!k)continue;
        int h=0;while(h<r&&id[h]!=k)++h;
        if(h==r){weight[r]=0;id[r++]=k;}
        ++weight[h];++avail;
    }
    if(avail<5)return;
    ++stat[0];
    V selected;
    bool ok=false;
    auto visit=[&](auto&& self,int start,int d,int left)->void {
        if(d<=0&&consistent(selected)){
            ok=true;record(selected);
        }
        for(int i=start;i<r&&left>=d;i++){
            left-=weight[i];
            bool fit=true;
            for(int j:selected)if(!Coverage::possible(id[i],j)){fit=false;break;}
            if(!fit)continue;
            selected.push_back(id[i]);self(self,i+1,d-weight[i],left);selected.pop_back();
        }
    };
    visit(visit,0,5,avail);
    if(ok)++passed;
}
int main(){
    init();
    for(int i=0;i<256;i++){
        int j=i,d=0;
        Star s;
        for(int a=0;a<4;a++){
            int b=j%4;j/=4;
            if(b==a){b=-1;++d;}
            s[a]=b;
        }
        if(d%2)stars.push_back(s);
    }
    z[0]=1;
    for(int direct:{3,1}){
        mode=direct;
        for(auto st:stars){
            if(count(st.begin(),st.end(),-1)!=direct)continue;
            if(direct==3&&st[3]<0)continue;
            if(direct==1&&st[3]>=0)continue;
            if(st[2]==1)continue;
            choice[0]=st;
            for(int i=0;i<4;i++){
                z[1+i]=via(1,i,st[i]);
                in[1+i]=st[i]<0?(i^1):st[i];
                d1[1+i]=st[i]<0;
                outer[1+i]=st[i]<0?0:4+i;
            }
            auto rec=[&](auto&&self,int i)->void {
                if(i==4){check();return;}
                int back=st[i]<0?(i^1):st[i];
                for(auto s:stars){
                    if(direct==1&&count(s.begin(),s.end(),-1)!=1)continue;
                    if(s[back]!=(st[i]<0?-1:i))continue;
                    choice[1+i]=s;
                    int k=0;
                    for(int j=0;j<4;j++)if(j!=back){
                        int w=5+3*i+k++;
                        z[w]=via(z[1+i],j,s[j]);
                        in[w]=s[j]<0?(j^1):s[j];
                        d1[w]=s[j]<0;
                        outer[w]=s[j]<0?0:z[1+i]*4+j;
                    }
                    self(self,i+1);
                }
            };
            rec(rec,0);
        }
        cout<<"mode "<<direct<<" stars "<<countall<<" enough "<<stat[0]<<" passed "<<passed<<endl;
        cout<<"stats ";for(auto &u:stats)cout<<u<<",",u=0;cout<<endl;
        for(auto &r:okN){for(int i=0;i<13;i++) { cout<<r[i]<<" ";r[i]=0; }cout<<endl;}
        passed=countall=stat[0]=0;
    }
    cout<<"OK"<<endl;
}
