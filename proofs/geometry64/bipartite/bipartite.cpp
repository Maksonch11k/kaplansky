#include "kap_engine.hpp"
#include "shifts.hpp"
#include "coverage.hpp"
#include "differences.hpp"
#include "charts.hpp"
#include "polynomial.hpp"
#include <iostream>
#include <map>
#include <array>
#include <set>
#include <string>
#include <numeric>
#include <ctime>
#include <cstdint>
using namespace std;
using P=pair<int,int>;
struct Solver {
    static constexpr int limit=48;
    int n,m,k,L,mode=1,budget=0,maxd=0;
    uint64_t count=0,survived=0;
    vector<P> edges;
    struct Autom {int map[limit*2],have[limit];};
    vector<Autom> autom;
    map<P,int> index;
    vector<int> group;
    int raw[4*limit]{},colour[2*limit]{},used[limit]{};
    uint64_t nodes[limit]{},unique[limit]{},ok[limit]{},eliminated[limit]{},byShift[limit]{},byProof[limit]{},byDouble[limit]{};
    kap::Engine g;kap::TailCosets table;kap::Coverage cover{true};kap::Polynomial poly;
    kap::Engine::Basis saved[limit];
    FILE* file=0;
    void init(){
        L=edges.size();
        if(k>16||n>16||L>=limit)abort();
        int a=1,j=0;
        for(auto [u,v]:edges){
            if(u>=a||v>a||u>=v||index.count({u,v}))abort();
            index[{u,v}]=j++;
            a=max(a,v+1);
        }
        if(a!=k)abort();
        vector<int> p(k);
        int color=0;
        int adj[16]{};
        for(auto [u,v]:edges){adj[u]|=1<<v;adj[v]|=1<<u;}
        auto generate=[&](auto&& self,int start,int used)->void{
            if(start<k){
                for(int r=0;r<k;r++)if(!(used>>r&1)&&__builtin_popcount(adj[r])==__builtin_popcount(adj[start])){
                    if(k>9&&((start<6)!=(r<6)))continue;
                    bool good=true;
                    for(int i=0;i<start;i++)if(((adj[start]>>i)^(adj[r]>>p[i]))&1){good=false;break;}
                    if(good){p[start]=r;self(self,start+1,used|(1<<r));}
                }
                return;
            }
        
            Autom op{};bool pass=true;int mx=-1;
            for(int i=0;i<L;i++){
                auto [u,v]=edges[i];int x=p[u],y=p[v];
                auto it=index.find(minmax(x,y));
                if(it==index.end()){pass=false;break;}
                int o=it->second;
                op.map[2*i]=2*o+(x>y);op.map[2*i+1]=2*o+(x<y);
                mx=max(mx,o);op.have[i]=mx;
            }
            if(pass&&!is_sorted(p.begin(),p.end()))autom.push_back(op);
        };generate(generate,0,0);
    }
    bool earlier(int d) const{
        if(d>9&&k>=10)return false;
        for(auto& a:autom){
            int next=0,p[16]{};
            for(int i=0;i<2*d;++i){
                int j=a.map[i];
                if(j>=2*d)break;
                int &z=p[colour[j]];if(!z)z=++next;
                if(z==colour[i]+1)continue;
                if(z<colour[i]+1)return true;
                break;
            }
        }
        return false;
    }
    bool repeat(int depth)const{
        auto A=g.rows();
        for(int i=0;i<depth;i++){
            int p=colour[2*i],q=colour[2*i+1];
            auto x=A[p],y=A[q];int l=0;
            while(l<x.n&&l<y.n&&x[l]==y[l])++l;
            int len=x.n+y.n-2*l;
            for(int r=0;r<n;r++)if(r!=p)for(int s=0;s<n;s++)if(s!=q&&s!=r){
                auto u=A[r],v=A[s];int h=0;
                if(u.n+v.n<len)continue;
                while(h<u.n&&h<v.n&&u[h]==v[h])++h;
                if(u.n+v.n-2*h!=len)continue;
                int j=0;
                while(j<len&&(j<x.n-l?-x[x.n-1-j]:y[2*l+j-x.n])==(j<u.n-h?-u[u.n-1-j]:v[2*h+j-u.n]))++j;
                if(j==len)return true;
            }
        }
        return false;
    }
    int shard=0,shards=1;
    uint64_t prefixes=0;
    kap::TrialTable<2,7680> pairTable;
    kap::TrialTable<3,3072> tripleTable;
    kap::Charts charts;
    bool direct(const kap::Engine::Basis &base,int* e){
        int n=base.n,k=base.k,rank=base.r;
        if(!rank||rank>3||e[1]>=k)return false;
        int nr=base.words.size()-(n+k);
        if(nr<rank||nr>7)return false;
        auto w=base.words.data();
        if(rank==3){
            int marks=0;for(int i=0;i<n;++i){
                auto a=w[i];
                if(a.n==0)marks|=1;
                else if(a.n==1&&std::abs(a[0])<=3)marks|=1<<std::abs(a[0]);
            }
            if(marks!=15)return false;
        }
        auto A=w[e[2]],B=w[n+e[0]],C=w[e[3]],D=w[n+e[1]];
        if(A.n+B.n+C.n+D.n>96)return false;
        kap::Charts::Pair pair;
        for(int x:A)pair.push(x);
        for(int x:B)pair.push(x);
        for(int i=D.n;i;)pair.push(-D[--i]);
        for(int i=C.n;i;)pair.push(-C[--i]);
        auto U=pair.value();if(!U.n)return false;
        if(rank==2&&charts.reject(base,U))return true;
        if(U.n>64)return false;
        return rank==2?pairTable.trial(w+n+k,nr,U,true):tripleTable.trial(w+n+k,nr,U,true);
    }
    kap::Differences diff{true};
    kap::Engine extra;
    uint64_t parents[48]{},childtime[48]{};
    bool confirm(int w,int d){
        int r=extra.trial(n,w,raw,d,131072);
        if(r==1||r==2||r==4)return true;
        if(r<0)return false;
        if((extra.rank==2&&poly.check(extra.rows(),n,m))||kap::ShiftTest::reject(n,m,w,extra)||kap::ShiftTest::left(n,m,w,extra))return true;
        if(r==3&&extra.R.size()>=2&&((extra.rank==2&&cover.rejects(extra.R))||extra.certificate(true,&table,2560,true,true)>0))return true;
        return false;
    }
    void dfs(int d,int seen,int width,bool parent){
        if(budget&&count>=uint64_t(budget))return;
        auto enter=count;
        if(d==7){
            uint64_t h=0;
            for(int i=0;i<2*d;++i)h=5*h+colour[i];
            if(int(h%shards)!=shard)return;
        }
        if(d==9)++prefixes;
        if(d==L||(maxd&&d==maxd)){
            ++survived;
            if(file){if(fwrite(raw,sizeof(int),4*d,file)!=size_t(4*d))abort();}
            return;
        }
        auto [i,j]=edges[d];int* e=raw+4*d;
        e[0]=i;e[1]=j;
        for(int p=0;p<min(n,seen+1);p++)if(!(used[i]>>p&1)){
            int a=max(seen,p+1);
            colour[2*d]=e[2]=p;
            for(int q=0;q<min(n,a+1);q++)if(q!=p&&!(used[j]>>q&1)){
                if(budget&&count>=uint64_t(budget))return;
                diff.rewind(d);
                colour[2*d+1]=e[3]=q;++nodes[d];
                if(earlier(d+1))continue;
                ++unique[d];++count;
                int w=max(width,j+1);
                if((count%100000)==0)cerr<<"progress "<<count<<" "<<prefixes<<" "<<survived<<" "<<d<<" "<<clock()/1e6<<endl;
                if(count-enter>48&&d>9){
                    if(confirm(width,d))return;
                    enter=count;
                }
                if(d>=9&&parent&&direct(saved[d-1],e)){++byProof[d];continue;}
                int r=parent&&saved[d-1].letters.size()<512?g.extend(saved[d-1],e):g.trial(n,w,raw,d+1,32768);
                if(r<0&&d+1==L)r=g.classify(n,w,raw,d+1);
                if(r>0&&r!=3){++eliminated[d];continue;}
                bool valid=r>=0;
                if(j<width&&d+1==L){r=g.classify(n,w,raw,d+1);valid=r>=0;if(r>0&&r!=3){++eliminated[d];continue;}}
                if(d>=9){
                    diff.rewind(d);
                    if(diff.check(n,m,w,raw,d+1)){++eliminated[d];continue;}
                    if(d>=13&&confirm(w,d+1)){++eliminated[d];continue;}
                }
                if(valid&&j<width){
                   if((g.rank==2&&poly.check(g.rows(),n,m))||
                      kap::ShiftTest::reject(n,m,w,g)||kap::ShiftTest::left(n,m,w,g)){++byShift[d];continue;}
                   if((mode&1)&&g.rank<n-1&&repeat(d+1)){++byDouble[d];continue;}
                   if(r==3&&g.R.size()>=2){
                       if((g.rank==2&&cover.rejects(g.R))||g.certificate(true,&table,1500,true,true)>0){++byProof[d];continue;}
                   }
                }
                if(valid&&d>=8&&g.rank==3&&g.R.size()>=3&&g.R.size()<=8){
                    g.saveBasis(saved[d],true);
                    unsigned marks=0;
                    if(saved[d].r)for(int z=0;z<n;z++){
                        auto w=saved[d].words[z];
                        if(!w.n)marks|=1;
                        else if(w.n==1&&std::abs(w[0])<=3)marks|=1u<<abs(w[0]);
                    }
                    if(marks==15&&tripleTable.run(g.R,384,true)){++byProof[d];continue;}
                }
                
                if(valid)g.saveBasis(saved[d],true);
                ++ok[d];
                used[i]|=1<<p;used[j]|=1<<q;
                dfs(d+1,max(a,q+1),w,valid);
                if(d>=8)diff.rewind(d);
                used[i]^=1<<p;used[j]^=1<<q;
            }
        }
    }
    void run(){
        init();double t=clock();
        dfs(0,0,1,false);
        cerr<<"k "<<k<<" L "<<L<<" aut "<<autom.size()+1<<" tested "<<count<<" left "<<survived<<" cpu "<<(clock()-t)/CLOCKS_PER_SEC<<" cores "<<prefixes<<" done "<<(!budget||count<uint64_t(budget))<<"\n";
        for(int i=0;i<L;i++){
           auto [a,b]=edges[i];
           cerr<<a<<b<<" "<<nodes[i]<<" canon "<<unique[i]<<" pass "<<ok[i]<<" group "<<eliminated[i]<<" shift "<<byShift[i]<<" repeat "<<byDouble[i]<<" HLT "<<byProof[i]<<"\n";
        }
    }
};
int main(int argc,char**argv){
    if(argc!=4)return 2;
    auto s=make_unique<Solver>();s->n=5;s->m=12;s->mode=0;s->k=12;
    s->shard=atoi(argv[1]);s->shards=atoi(argv[2]);
    if(s->shard<0||s->shard>=s->shards)return 2;
    int a[6]={0,4,5,7,9,11},b[6]={10,8,6,3,2,1};
    for(int v=1;v<12;v++)for(int u=0;u<v;u++)
       for(int i=0;i<6;i++)for(int j=0;j<6;j++)
          if(i!=j&&min(a[i],b[j])==u&&max(a[i],b[j])==v)s->edges.push_back({u,v});
    if(s->edges.size()!=30)return 2;
    s->file=fopen(argv[3],"wb");
    if(!s->file)return 2;
    s->run();
    if(fclose(s->file))return 2;
    return s->survived?1:0;
}
