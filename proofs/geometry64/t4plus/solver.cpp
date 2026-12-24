#include "kap_engine.hpp"
#include "shifts.hpp"
#include "coverage.hpp"
#include "differences.hpp"
#include "charts.hpp"
#include "polynomial.hpp"
#include <iostream>
#include <map>
#include <array>
#include <fstream>
#include <set>
#include <string>
#include <numeric>
#include <ctime>
#include <cstdint>
using namespace std;
using P=pair<int,int>;
struct Solver {
    static constexpr int limit=48;
    int n=5,m=12,k=6,L,core; // k counts vertices of the fixed core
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
        if(k>8||n>8||L>=limit||m>16||L<3||n*m/2>=limit)abort();
        int a=1,j=0;
        for(auto [u,v]:edges){
            if(u>=a||v>a||u>=v||index.count({u,v}))abort();
            index[{u,v}]=j++;
            a=max(a,v+1);
        }
        if(a!=k)abort();
        vector<int> p(k);

        int adj[16]{};
        for(auto [u,v]:edges){adj[u]|=1<<v;adj[v]|=1<<u;}
        auto generate=[&](auto&& self,int start,int used)->void{
            if(start<k){
                for(int r=0;r<k;r++)if(!(used>>r&1)&&__builtin_popcount(adj[r])==__builtin_popcount(adj[start])){
            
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
        // Only use permutations before choosing the extension. Each of the
        // labelled extensions of the six-vertex graph is represented.
        if(d>core)return false;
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

    bool confirm(int w,int d){
        int r=extra.trial(n,w,raw,d,131072);
        if(r==1||r==2||r==4)return true;
        if(r<0)return false;
        if((extra.rank==2&&poly.check(extra.rows(),n,m))||kap::ShiftTest::reject(n,m,w,extra)||kap::ShiftTest::left(n,m,w,extra))return true;
        if(r==3&&extra.R.size()>=2&&((extra.rank==2&&cover.rejects(extra.R))||extra.certificate(true,&table,2560,true,true)>0))return true;
        return false;
    }
    // A permutation is a change of coordinates on the SAME parent.
    // Every probe starts from its raw labelled edges, with no inherited
    // normal forms. Only a positive group proof can stop a subtree.
    uint64_t probes=0,stopped=0,failures=0;
    bool alternate(int w,int d,int step){
        int x[4*limit],r[limit],order[limit];
        iota(r,r+n,0);iota(order,order+d,0);
        unsigned seed=12345u+step*327761u+unsigned(d)*9484369u;
        auto pick=[&](int size){
           seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
           return (int)(((uint64_t)seed*size)>>32);
        };
        for(int i=n-1;i>0;--i)swap(r[i],r[pick(i+1)]);
        if(step%3!=1)for(int i=d-1;i>0;--i)swap(order[i],order[pick(i+1)]);
        for(int i=0;i<d;i++){
            int *e=raw+4*order[i];int *a=x+4*i;
            a[0]=e[0];a[1]=e[1];a[2]=r[e[2]];a[3]=r[e[3]];
        }
        ++probes;
        int ans=extra.trial(n,w,x,d,262144);
        if(ans==3){
            if(extra.rank==2&&cover.rejects(extra.R))ans=4;
            else ans=extra.certificate(true,&table,2560,true,true);
        }
        if(ans==1||ans==2||ans==4){++stopped;return true;}
        if(ans<0)++failures;
        return false;
    }
    static constexpr int mode=2;
    int attempts=0, rotateAt=36,checkAt=24;
    struct Entry {int u,v,child;};
    vector<vector<Entry>> trie{{}};
    void addPath(const vector<P>& path){
        if(int(path.size())!=n*m/2)abort();
        int cur=0;
        for(auto [u,v]:path){
            int nx=-1;
            for(auto& e:trie[cur])if(u==e.u&&v==e.v)nx=e.child;
            if(nx<0){
                nx=trie.size();trie[cur].push_back({u,v,nx});trie.emplace_back();
            }
            cur=nx;
        }
    }
    void dfs(int d,int seen,int width,bool parent,int cur){

        auto enter=count;
        int phase=0;
        uint64_t threshold=checkAt;
        if(d==core-2){
            uint64_t h=0;
            for(int i=0;i<2*d;++i)h=n*h+colour[i];
            if(int(h%shards)!=shard)return;
        }
        if(d==core){
            ++prefixes;
            for(int j=0;j<attempts;++j)if(alternate(width,d,j+24))return;
        }
        if(d==L){
            ++survived;
            if(file){if(fwrite(raw,sizeof(int),4*d,file)!=size_t(4*d))abort();}
            return;
        }
        for(auto [i,j,child]:trie[cur]){
        int* e=raw+4*d;
        e[0]=i;e[1]=j;
        for(int p=0;p<min(n,seen+1);p++)if(!(used[i]>>p&1)){
            int a=max(seen,p+1);
            colour[2*d]=e[2]=p;
            for(int q=0;q<min(n,a+1);q++)if(q!=p&&!(used[j]>>q&1)){

                diff.rewind(d);
                colour[2*d+1]=e[3]=q;++nodes[d];
                if(earlier(d+1))continue;
                ++unique[d];++count;
                int w=max(width,j+1);
                if((count%1000000)==0)cerr<<"progress "<<count<<" "<<prefixes<<" "<<survived<<" "<<d<<" "<<clock()/1e6<<endl;
                // This recheck involves precisely the parent, no suffix edges.
                if(count-enter>threshold&&d>=core){
                    if(!phase&&confirm(width,d))return;
                    if(mode){
                       if(alternate(width,d,phase++))return;
                       threshold=min(uint64_t(512),2*threshold);
                    }
                    enter=count;
                }
                if(d>=core&&parent&&direct(saved[d-1],e)){++byProof[d];continue;}
                int r=parent&&saved[d-1].letters.size()<512?g.extend(saved[d-1],e):g.trial(n,w,raw,d+1,32768);
                if(r<0&&d+1==L)r=g.classify(n,w,raw,d+1);
                if(r>0&&r!=3){++eliminated[d];continue;}
                bool valid=r>=0;
                if(j<width&&d+1==L){r=g.classify(n,w,raw,d+1);valid=r>=0;if(r>0&&r!=3){++eliminated[d];continue;}}
                if(d>=core){
                    diff.rewind(d);
                    if(diff.check(n,m,w,raw,d+1)){++eliminated[d];continue;}
                    if(j<width&&d>=core+4&&confirm(w,d+1)){++eliminated[d];continue;}
                    if(mode>=2&&j<width&&d>=core+1&&valid&&g.rank<=3&&g.R.size()>=2){
                        int cost=0;for(auto u:g.R)cost+=u.n;
                        if(cost>rotateAt&&alternate(w,d+1,19)){++eliminated[d];continue;}
                    }
                }
                if(valid&&j<width){
                   if((g.rank==2&&poly.check(g.rows(),n,m))||
                      kap::ShiftTest::reject(n,m,w,g)||kap::ShiftTest::left(n,m,w,g)){++byShift[d];continue;}

                   if(r==3&&g.R.size()>=2){
                       if((g.rank==2&&cover.rejects(g.R))||g.certificate(true,&table,1500,true,true)>0){++byProof[d];continue;}
                   }
                }
                if(valid&&d+1>=core&&g.rank==3&&g.R.size()>=3&&g.R.size()<=8){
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
                dfs(d+1,max(a,q+1),w,valid,child);
                if(d+1>=core)diff.rewind(d);
                used[i]^=1<<p;used[j]^=1<<q;
            }
        }
    }
    }
    void run(){
        init();core=L;L=n*m/2;double t=clock();
        dfs(0,0,1,false,0);
        cerr<<"alt "<<probes<<" good "<<stopped<<" fail "<<failures<<endl;
        cerr<<"k "<<k<<" L "<<L<<" aut "<<autom.size()+1<<" tested "<<count<<" left "<<survived<<" cpu "<<(clock()-t)/CLOCKS_PER_SEC<<" cores "<<prefixes<<" done "<<true<<"\n";
        for(int i=0;i<L;i++){
           auto [a,b]=P{i,0};
           cerr<<i+1<<" "<<nodes[i]<<" canon "<<unique[i]<<" pass "<<ok[i]<<" group "<<eliminated[i]<<" shift "<<byShift[i]<<" repeat "<<byDouble[i]<<" HLT "<<byProof[i]<<"\n";
        }
    }
};
int main(int argc,char**argv){
    if(argc!=6)return 2;
    auto s=make_unique<Solver>();
    int z=atoi(argv[1]);
    s->shard=atoi(argv[3]);s->shards=atoi(argv[4]);
    if(s->shard<0||s->shard>=s->shards)return 2;
    if(z==28894)s->edges={{0,1},{0,2},{0,3},{1,4},{2,4},{3,4},{1,5},{2,5},{3,5}};
    else if(z==29327)s->edges={{0,1},{0,2},{1,2},{0,3},{1,4},{3,4},{2,5},{3,5},{4,5}};
    else if(z==31307)s->edges={{0,1},{0,2},{1,2},{1,3},{2,3},{0,4},{3,4},{0,5},{3,5}};
    else if(z==32530)s->edges={{0,1},{0,2},{1,2},{0,3},{1,3},{0,4},{2,4},{0,5},{3,5}};
    else if(z==610){s->edges={{0,1},{0,2},{0,3},{0,4},{1,2},{1,3},{2,4},{3,4}};s->n=6;s->m=10;s->k=5;}
    else return 2;
    if(getenv("PRE"))s->attempts=atoi(getenv("PRE"));
    if(getenv("COST"))s->rotateAt=atoi(getenv("COST"));
    if(getenv("PAUSE"))s->checkAt=atoi(getenv("PAUSE"));
    ifstream in(argv[2]);int m,count=0;
    while(in>>m){
       vector<P> path=s->edges;
       int width=s->k;
       for(int v=int(s->edges.size());v<s->m*s->n/2;++v){
           int j;
           if(v!=int(s->edges.size())&&!(in>>m))abort();
           if(!(in>>j)||j<1||j>width||j>=s->m||m<0||m>=j)abort();
           if(find(path.begin(),path.end(),P{m,j})!=path.end())abort();
           path.emplace_back(m,j);
           width=max(j+1,width);
       }
       int degree[16]{};
       for(auto [u,v]:path)++degree[u],++degree[v];
       for(int i=0;i<s->m;++i)if(degree[i]!=s->n)abort();
       ++count;s->addPath(path);
    }
    if(!in.eof()||count==0)return 2;
    cerr<<"paths "<<count<<" nodes "<<s->trie.size()<<endl;
    s->file=fopen(argv[5],"wb");
    if(!s->file)return 2;
    s->run();
    if(fclose(s->file))return 2;
    return s->survived?1:0;
}
