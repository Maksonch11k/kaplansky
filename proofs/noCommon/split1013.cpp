#include "map_state.hpp"
#include "tail.hpp"
#include <iostream>
#include <chrono>
#include <array>
#include <tuple>
#include <cassert>
using namespace kap;
using namespace std;
int rows[5][32],initialB[12][32],labels[5][5],reverseId[20],code[20][32],colors,id,rank0,cols,eqs,initR[31][32];
vector<int> validMasks;
void load(int w[]){cin>>w[0];for(int t=1;t<=w[0];++t)cin>>w[t];}
void input(){
    size_t count;cin>>id>>colors>>count>>rank0>>cols>>eqs;
    for(auto &w:rows)load(w);for(int i=0;i<cols;i++)load(initialB[i]); for(int i=0;i<eqs;i++)load(initR[i]);
    for(int i=0;i<colors;++i)load(code[i]);
    for(auto &p:labels)for(auto &x:p)cin>>x;
    for(int i=0;i<colors;++i)cin>>reverseId[i];
    validMasks.resize(count);for(auto &x:validMasks)cin>>x;
}
struct W{
    int32_t p[256];int n=0,row=0,col=0;
    void put(int x){if(n&&p[n-1]==-x)--n;else{assert(n<256);p[n++]=x;}}
    void cat(const W& w){for(int i=0;i<w.n;i++)put(w.p[i]);}
    void inv(const W& w){for(int i=w.n;i;)put(-w.p[--i]);}
    void set(int r){n=0;for(int j=1;j<=rows[r][0];++j)put(rows[r][j]);}
    void cell(int r,int i,const W& c){set(r);row=r;col=i;cat(c);}
    Word relation(const W& x,const W& y){n=0;cat(x);inv(y);return Engine::root({p,n});}
};

struct Search{
    using Key=EquationCache::Key;
    inline static MapState state{5,12};
    
    Engine eng;
    Engine::Basis rel;
    TrialTable<2,7680> table; TrialTable<3,3072> triple;
    Charts chart;
    EquationCache memo;
    long calls=0,trials=0,opens=0,empty=0,hits=0,fold=0,adds=0,work[13]{},pivots=0;
    W a[5],b[12],cells[60];
    int width=12,threshold=1;
    inline static int mask[12]{},can[1048576]{},must[1048576],ways[1048576]{};
    int weight=getenv("W")?atoi(getenv("W")):3;
    struct Cache{
        unsigned a=0,b=0;
        uint64_t id;
        Charts::Label label;
        int kind;
    } cc[60][60];
    struct Rels{
        uint64_t id;
        Charts::Label label;
        Key key;
        bool ok=true;
    } info[64];
    unsigned stamp[12]{};
    int mode=getenv("MODE")?atoi(getenv("MODE")):1;
    long banned=0,forced=0,skips=0;
    struct Edge{int i,d,j;};
    Edge stack[512];int height=0;
    inline static int mate[12][20];
    inline static int combine[20][20];
    void setup(){
        for(auto &m:mate)std::fill_n(m,20,-1);
        for(int p=0;p<colors;++p)for(int q=0;q<colors;++q){
            W x,y;
            for(int i=1;i<=code[p][0];++i)x.put(code[p][i]);
            for(int i=code[q][0];i>0;--i)y.put(-code[q][i]);
            combine[p][q]=diff(x,y);
        }
        if(validMasks.empty()){
            std::fill_n(can,1<<colors,(1<<colors)-1);
            return;
        }
        std::fill_n(must,1048576,1048575);
        for(int word:validMasks){
            for(int sub=word;;sub=(sub-1)&word){
                can[sub]|=word;must[sub]&=word;++ways[sub];if(!sub)break;
            }
        }
    }
    int diff(const W& x,const W& y){
        int i=x.n,j=y.n;while(i&&j&&x.p[i-1]==y.p[j-1])--i,--j;
        if(i+j>30)return -1;
        W z;for(int u=0;u<i;++u)z.put(x.p[u]);while(j)z.put(-y.p[--j]);
        for(int u=0;u<colors;++u)if(code[u][0]==z.n&&!memcmp(code[u]+1,z.p,z.n*4))return u;
        return -1;
    }
    void undo(int mark){
        while(height>mark){
            auto e=stack[--height];
            mate[e.i][e.d]=mate[e.j][reverseId[e.d]]=-1;
            mask[e.i]^=1<<e.d;mask[e.j]^=1<<reverseId[e.d];
        }
    }
    bool edge(int i,int d,int j){
        if(i==j)return false;
        int r=reverseId[d];
        if(mate[i][d]>=0)return mate[i][d]==j;
        if(mate[j][r]>=0||!(can[mask[i]]>>d&1)||!(can[mask[j]]>>r&1))return false;
        mask[i]|=1<<d;mask[j]|=1<<r;
        mate[i][d]=j;mate[j][r]=i;
        stack[height++]={i,d,j};
        for(int z=mask[j];z;z&=z-1){
            int s=low(z),p=combine[s][d];
            if(p>=0&&!edge(i,p,mate[j][s]))return false;
        }
        for(int z=mask[i];z;z&=z-1){
            int s=low(z),p=combine[s][r];
            if(p>=0&&!edge(j,p,mate[i][s]))return false;
        }
        return true;
    }
    bool install(int k){
        ++stamp[k];
        for(int i=0;i<k;++i){
            int d=diff(b[k],b[i]);
            if(d>=0&&!edge(i,d,k)){++banned;return false;}
        }
        return true;
    }
    Search(){for(int i=0;i<5;++i)a[i].set(i);rel.r=2;}
    uint64_t canonical(Word w){
        if(rank0==4){
            if(w.n>15||!w.n)return 0;
            uint64_t u=0,v=0,t=1ull<<(4*w.n),b=t-1;
            for(int i=0;i<w.n;i++)u=u*16+w.p[i]+4,v=v*16+4-w.p[w.n-i-1];
            uint64_t z=b;
            for(int j=0;j<w.n;++j){
                z=min(z,min(u,v));
                u=((u<<4)&b)|(u>>(4*w.n-4));
                v=((v<<4)&b)|(v>>(4*w.n-4));
            }
            return t|z;
        }
        uint64_t u=memo.pack3(w);
        if(!u)return u;
        int n=w.n*3;uint64_t t=1ull<<n,b=t-1;
        u&=b;uint64_t v=0;

        for(int j=0;j<w.n;++j)v=v*8+6-((u>>(3*j))&7);
        uint64_t z=b;
        for(int j=0;j<w.n;++j){
            z=min(z,min(u,v));
            u=((u<<3)&b)|(u>>(n-3));
            v=((v<<3)&b)|(v>>(n-3));
        }
        return t|z;
    }
    bool links(Word w){
        if(!w.n)return true;
        if(rel.words.empty())return false;
        auto code=(rank0==2?memo.normal(w):canonical(w));
        if(!code)return false;
        for(int p=rel.words.size();p;p--)if(info[p].id==code)return true;
        return false;
    }
    static bool insert(Key& k,uint64_t u){
        if(!u||k.f)return false;
        if(u>k.a)swap(u,k.a);
        if(u>k.b)swap(u,k.b);
        if(u>k.c)swap(u,k.c);
        if(u>k.d)swap(u,k.d);
        if(u>k.e)swap(u,k.e);
        k.f=u;return true;
    }
    bool impossible(Word w,Key key,bool good){
        ++trials;
        bool bad=false;
        int n=rel.words.size();
        if(n>=rank0-1&&n<=7&&w.n<=64){
            Word R[8];copy_n(rel.words.begin(),n,R);R[n]=w;
            bad=rank0==3?triple.solve<true,true,true>(R,n+1,3072,true):table.solve<true,true,true>(R,n+1,n==1?1500:7680,true);
        }
        if(!bad){
            int r=eng.impose(rel,w);
            if(r==3)r=eng.certificate(true);
            bad=r>0;
        }
        if(good)memo.save(key,bad);
        return bad;
    }
    static int low(uint64_t u){return __builtin_ctzll(u);}
    int penalty=getenv("P")?atoi(getenv("P")):1;
    int pivot=getenv("V")?atoi(getenv("V")):1;
    int value(const W& x,const W& y){
        int n=x.n,m=y.n;while(n&&m&&x.p[n-1]==y.p[m-1])--n,--m;
        int t=0;while(t<n&&t<m&&x.p[t]==y.p[t])++t;
        int l=n+m-2*t;
        if(!l)return -100000;
        if(pivot&4)return l*l;
        if(pivot&8){
            int f[5]={};
            for(int i=t;i<n;++i)++f[abs(x.p[i])];
            for(int i=t;i<m;++i)++f[abs(y.p[i])];
            if(f[1]==1||f[2]==1||f[3]==1)return l/2;
        }
        return l;
    }
    Search *child=nullptr;
    W rw[32];
    int cutoff=getenv("C")?atoi(getenv("C")):1;
    int passes=0,transforms=0,clashes=0;
    bool convert(Word w,uint64_t U){
        int occ[5]={};
        for(auto v:w)++occ[abs(v)];
        int f=rank0;
        while(f>0&&occ[f]!=1)--f;
        if(!f)return false;
        int j=0;while(abs(w.p[j])!=f)++j;
        auto map=[&](int v){return abs(v)==rank0?(v<0?-f:f):v;};
        W change;
        for(int i=1;i<w.n;++i){
            int pos=w.p[j]<0?j+i:j+w.n-i;
            change.put(map(w.p[j]<0?w.p[pos%w.n]:-w.p[pos%w.n]));
        }
        auto conv=[&](W &out,Word v){
            out.n=0;
            for(int x:v){
                if(abs(x)==f){
                    if(out.n+change.n>96)return false;
                    if(x>0)out.cat(change);else out.inv(change);
                }else{if(out.n>=96)return false;out.put(map(x));}
            }
            return true;
        };
        auto& t=*child;
        ++transforms;
        for(int i=0;i<17;i++){
            W &orig=i<5?a[i]:b[i-5],&neo=i<5?t.a[i]:t.b[i-5];
            if(!conv(neo,{orig.p,orig.n}))return false;
            for(int j=i<5?0:5;j<i;j++){
                W &other=i<5?t.a[j]:t.b[j-5];
                if(neo.n==other.n&&!memcmp(neo.p,other.p,neo.n*4)){++clashes;return true;}
            }
        }
        int ri=0;
        for(auto v:rel.words)if(!conv(t.rw[ri++],v))return false;
        for(auto z=U;z;z&=z-1){
            auto i=low(z);auto &cell=cells[i];auto &c=t.cells[i];c.row=cell.row;c.col=cell.col;
            if(!conv(c,{cell.p,cell.n}))return false;
        }
        --rank0;t.rel.r=rank0;t.rel.words.clear();
        for(int k=0;k<ri;++k){
            auto v=Engine::root({t.rw[k].p,t.rw[k].n});
            if(!v.n)continue;
            if(rank0==2&&t.chart.reject(t.rel,v)){++rank0;++clashes;return true;}
            if(t.links(v))continue;
            int n=t.rel.words.size();
            auto next=t.info[n].key;auto id=rank0==2?t.memo.normal(v):t.canonical(v);
            bool good=t.info[n].ok&&insert(next,id);
            t.info[n+1]={id,rank0==2?t.chart.lookup(v):Charts::Label{},next,good};
            t.rel.words.push_back(v);
        }
        ++passes;
        for(auto& u:t.stamp)++u;
        t.dfs(12,U);++rank0;
        return true;
    }
    inline static int reach[12]={};
    static bool common(const W& x,const W& y){
        int i=x.col,j=y.col;if(i>j)swap(i,j);
        return i<2&&j>=3&&(reach[j]&(15<<((1-i)*4)));
    }
    static void touch(const W& x,const W& y,int d){
        int i=x.col,j=y.col;if(i>j)swap(i,j);
        if(i<2&&j>=3)reach[j]+=d*(1<<(i*4));
    }
    static void add(const W& x,const W& y){
        touch(x,y,1);state.add(x.col,y.col,x.row,y.row);
    }
    static void remove(const W& x,const W& y){
        touch(x,y,-1);state.remove(x.col,y.col,x.row,y.row);
    }
    inline static int layer[8]={};
    inline static int stop=getenv("STOP")?atoi(getenv("STOP")):4;
    inline static int step=getenv("STEP")?atoi(getenv("STEP")):80;
    inline static int offset=getenv("OFFSET")?atoi(getenv("OFFSET")):0;
    inline static double limit=getenv("SEC")?atof(getenv("SEC")):5;
    inline static clock_t start;
    int nf=getenv("NF")?atoi(getenv("NF")):1;
    int zx=0,zu=0,other=0;bool invert=true,pair=false;
    long bySingle=0,byKlein=0,shortened=0;
    void configure(){
        assert(rank0==3&&eqs==1&&initR[0][0]==4);
        int *w=initR[0]+1;
        if(w[0]==2&&w[1]==1&&w[2]==1&&w[3]==2){
            zx=1;zu=2;other=3;pair=true;
            bool found=false;for(auto& x:rows)if(x[0]==2&&x[1]==2&&x[2]==1)found=true;
            assert(found);
        }else{
            int i=w[0]==-w[2]?0:1;
            assert(w[i]==-w[i+2]&&abs(w[i^1])==abs(w[(i^1)+2]));
            zx=abs(w[i]);zu=abs(w[i^1]);other=6-zx-zu;invert=w[i^1]==w[(i^1)+2];
        }
        for(int i=1;i<=3;i++){
            bool found=false;for(auto& x:rows)if(x[0]==1&&x[1]==i)found=true;
            assert(found);
        }
    }
    long abel=0;
    Word reduce(Word w,W& dest){
        if(!nf||rank0!=3||!w.n||!other)return w;
        int otherCount=0,first=-1;
        for(int j=0;j<w.n;j++)if(abs(w[j])==other){if(first<0)first=j;++otherCount;}
        if(otherCount==1){++bySingle;return {w.p,-1};}
        if(otherCount==2){
            int i=first;
            if(w[i]<0)while(++i<w.n&&w[i]!=2){}
            if(i<w.n){
                int px=0,pz=0,d=1;
                for(;d<w.n;d++){
                    int v=w[(i+d)%w.n];
                    if(abs(v)==2)break;
                    if(abs(v)==1)px+=v>0?1:-1;else pz+=v>0?1:-1;
                }
                if(d<w.n&&w[(i+d)%w.n]==-2&&!pz&&abs(px)==1){++abel;return {w.p,-1};}
            }
        }
        if(otherCount>=2&&!(nf&2))return w;
        dest.n=0;int b=0,a=0;
        auto consume=[&](int letter){
            int s=letter>0?1:-1;
            if(abs(letter)==zx)b+=s;
            else{
                a+=((invert&&(b%2))?-1:1)*(pair?1:s);
                if(pair)b-=s;
            }
        };
        auto flush=[&](){
            int u=a>0?zu:-zu;
            for(int j=0;j<abs(a);j++){
                if(pair&&u<0)dest.put(-zx);
                dest.put(u);
                if(pair&&u>0)dest.put(zx);
            }
            int x=b>0?zx:-zx;
            for(int j=0;j<abs(b);j++)dest.put(x);
            a=b=0;
        };
        if(!otherCount){
            for(int t:w)consume(t);
            if(!a&&!b)return {w.p,0};
            if(invert||!a||!b||a+b==0||b==a||b==-2*a){++byKlein;return {w.p,-1};}
            return w;
        }
        if(w.n>60)return w;
        for(int j=first;j<first+w.n;++j){
            int t=w[j<w.n?j:j-w.n];
            if(abs(t)==other){flush();dest.put(t);}else consume(t);
        }
        flush();
        Word v=Engine::root({dest.p,dest.n});
        if(v.n<w.n||(v.n==w.n&&(nf&4))){++shortened;return v;}
        return w;
    }
    void dfs(int k,uint64_t U){
        ++calls; ++work[k];
        int depth=(5*k-__builtin_popcountll(U))/2-4;
        if(depth<7)++layer[depth];
        if(depth==stop){
            // Use the state before any new probe. Shards do not depend on
            // prior cache hits or on counting visits in other branches.
            uint64_t z=U;
            for(int j=3;j<k;++j){
                z=z*131u+b[j].n;
                for(int l=0;l<b[j].n;++l)z=z*151u+unsigned(b[j].p[l]);
            }
            z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;
            z=(z^(z>>27))*0x94d049bb133111ebull;
            z^=z>>31;
            if(int(z%step)!=offset)return;
        }
        if(limit>0&&!(calls%4096)&&double(clock()-start)/CLOCKS_PER_SEC>=limit)throw 1;
        if(!U){
            if(k==width)++opens;
            else ++empty;
            return;
        }
        int i=low(U);
        int best=INT32_MAX;
        for(auto M=U;M;M&=M-1){
            auto v=low(M);auto &q=cells[v];
            int m=mask[q.col];
            int score=q.n;
            if(k<width||(mode&4)){
                int extras=can[m]&~m;
                int opts=0;
                for(int r=0;r<5;++r)if(r!=q.row)opts+=extras>>labels[q.row][r]&1;
                score+=weight*opts;
            }
            if(pivot&&(rank0==3||(pivot&16))){
                score*=penalty;
                for(auto z=U;z;z&=z-1){
                    int j=low(z);auto &y=cells[j];
                    if(q.row==y.row||q.col==y.col)continue;
                    int d=labels[q.row][y.row],r=reverseId[d];
                    if(!(can[m]>>d&1)||!(can[mask[y.col]]>>r&1))continue;
                    if((mate[q.col][d]>=0&&mate[q.col][d]!=y.col)||
                       (mate[y.col][r]>=0&&mate[y.col][r]!=q.col))continue;
                    if(pivot&2){
                        W eq;auto w=eq.relation(q,y);
                        auto label=canonical(w);int top=rel.words.size();auto next=info[top].key;
                        if(info[top].ok&&insert(next,label)&&memo.lookup(next)>0)continue;
                    }
                    score+=value(q,y);
                }
            }
            if(score<best){best=score;i=v;}
        }
        if(rank0==2&&(mode&2)&&k<width){
            for(int v=0;v<k;++v)if(auto extra=must[mask[v]]&~mask[v]){
                int d=low(extra);W &c=b[k];c.n=0;
                for(int l=1;l<=code[d][0];++l)c.put(code[d][l]);
                c.cat(b[v]);
                W eq;bool unique=true;
                for(int j=0;j<k;++j){
                    auto w=eq.relation(c,b[j]);
                    if(links(w)||!chart.reject(rel,w)){unique=false;break;}
                }
                if(!unique)continue;
                int mark=height;
                if(install(k)){
                    ++forced;
                    for(int r=0;r<5;++r)cells[5*k+r].cell(r,k,c);
                    dfs(k+1,U|(31ull<<(5*k)));
                }
                undo(mark);return;
            }
        }
        W &x=cells[i];
        U^=1ull<<i;
        W eq;
        uint64_t valid=0;
        for(auto M=U;M;M&=M-1){
            int j=low(M);
            W &y=cells[j];
            if(x.row==y.row||x.col==y.col)continue;
            if(common(x,y)||!state.fits(x.col,y.col,x.row,y.row))continue;
            int edge=labels[x.row][y.row];
            if((mate[x.col][edge]>=0&&mate[x.col][edge]!=y.col)||
               (mate[y.col][reverseId[edge]]>=0&&mate[y.col][reverseId[edge]]!=x.col))continue;
            if(!(can[mask[x.col]]>>edge&1)||!(can[mask[y.col]]>>reverseId[edge]&1)){++skips;continue;}
            auto &u=cc[i][j];
            if(u.a!=stamp[x.col]||u.b!=stamp[y.col]){
                u.a=stamp[x.col];u.b=stamp[y.col];
                W outNF;auto w=reduce(eq.relation(x,y),outNF);
                if(w.n<0)u.kind=-1;else if(!w.n)u.kind=0;
                else if(rank0>=3){u.kind=1;u.id=canonical(w);}
                else if(w.n<=4||!Coverage::label(w))u.kind=-1;
                else{
                    u.kind=1;u.label=chart.lookup(w);
                    for(auto d:u.label.id)if(!d)u.kind=-1;
                    if(u.kind==1)u.id=(rank0==2?memo.normal(w):canonical(w));
                }
            }
            if(u.kind<0)continue;
            bool foldable=!u.kind,ok=true;
            if(u.kind)for(int t=rel.words.size();t;--t){
                if(u.id&&u.id==info[t].id){foldable=true;break;}
                if(rank0==2&&!Charts::possible(u.label,info[t].label)){ok=false;break;}
            }
            if(foldable){
                ++fold;int mark=height;
                if(this->edge(x.col,edge,y.col)){
                    add(x,y);
                    if(!state.excluded(x.col,y.col,x.row,y.row))dfs(k,U^(1ull<<j));
                    remove(x,y);
                }
                undo(mark);return;
            }
            if(ok)valid|=1ull<<j;
        }
        uint64_t seen[60];int q=0;
        int top=rel.words.size();
        for(auto M=valid;M;M&=M-1){
            int j=low(M);
            auto &u=cc[i][j];auto label=u.id;
            if(label&&find(seen,seen+q,label)!=seen+q)continue;
            seen[q++]=label;
            auto next=info[top].key;
            bool good=info[top].ok&&insert(next,label);
            int hit=good?memo.lookup(next):-1;
            if(hit>0){++hits;continue;}
            if(hit<0&&good&&memo.subset(next))continue;
            auto &y=cells[j];
            int mark=height;
            if(!edge(x.col,labels[x.row][y.row],y.col)){undo(mark);continue;}
            W outNF;auto w=reduce(eq.relation(x,y),outNF);
            if(k==12&&rank0>2&&top<=cutoff&&w.n<=24){
                add(x,y);
                bool done=convert(w,U^(1ull<<j));
                remove(x,y);
                if(done){undo(mark);continue;}
            }
            if(hit<0&&impossible(w,next,good)){undo(mark);continue;}
            info[top+1]={label,u.label,next,good};
            rel.words.push_back(w);
            add(x,y);
            if(!state.excluded(x.col,y.col,x.row,y.row))dfs(k,U^(1ull<<j));
            remove(x,y);
            rel.words.pop_back();undo(mark);
        }
        if(k==width)return;
        for(int s=0;s<5;++s)if(s!=x.row){
            if(!state.fits(x.col,k,x.row,s))continue;
            if(!((can[mask[x.col]]&~mask[x.col])>>labels[x.row][s]&1))continue;
            W &c=b[k];c.n=0;c.inv(a[s]);c.cat(x);
            int j=0;
            for(;j<k;j++)if(links(eq.relation(c,b[j])))break;
            if(j<k)continue;
            int mark=height;
            if(!install(k)){undo(mark);continue;}
            ++adds;
            uint64_t ext=U;
            for(int r=0;r<5;++r)if(r!=s){
                int f=5*k+r;
                cells[f].cell(r,k,c);
                ext|=1ull<<f;
            }
            reach[k]=x.col<2?1<<(4*x.col):0;state.add(x.col,k,x.row,s);
            if(!state.excluded(x.col,k,x.row,s))dfs(k+1,ext);
            state.remove(x.col,k,x.row,s);reach[k]=0;undo(mark);
        }
    }
    void initial(int k){
        uint64_t u=0;
        for(int i=0;i<k;++i)for(int r=0;r<5;++r){
            auto &x=cells[5*i+r];x.cell(r,i,b[i]);
            uint64_t m=u;
            for(;m;m&=m-1){auto &y=cells[low(m)];if(x.n==y.n&&!memcmp(x.p,y.p,4*x.n))break;}
            if(m)u^=m&-m;else u|=1ull<<(5*i+r);
        }
        setup();for(int i=0;i<k;++i)if(!install(i))return;
        int n=0;cin>>n;
        assert(n==4&&cols==3);state.rank=256;
        if(n){
            u=(1ull<<(5*k))-1;
            for(int t=0;t<n;++t){
                int i,j,r,s;cin>>i>>j>>r>>s;
                u&=~((1ull<<(5*i+r))|(1ull<<(5*j+s)));
                if(!edge(i,labels[r][s],j))return;
                state.add(i,j,r,s);
                
            }
        }
        dfs(k,u);
    }
    void star(){
        for(int i=0;i<5;++i)a[i].set(i);for(int i=0;i<cols;++i)for(int j=1;j<=initialB[i][0];++j)b[i].put(initialB[i][j]);
        rel.r=rank0;
        for(int i=0;i<eqs;++i){
            Word w=Engine::root({initR[i]+1,initR[i][0]});
            auto next=info[i].key;
            auto id=rank0==2?memo.normal(w):canonical(w);
            bool good=info[i].ok&&insert(next,id);
            info[i+1]={id,rank0==2?chart.lookup(w):Charts::Label{},next,good};
            rel.words.push_back(w);
        }
        initial(cols);
    }
    void report(){
        cout<<"bans "<<banned<<" forced "<<forced<<" skips "<<skips<<" calls "<<calls<<" trials "<<trials<<" opens "<<opens<<" empty "<<empty<<" hits "<<hits<<" fold "<<fold<<" adds "<<adds<<" work";
        for(auto v:work)cout<<' '<<v;
        cout<<endl;
    }
};
static Search s,t3,t2;
int main(int argc,char** argv){
 input();assert(rank0==2||rank0==3); s.child=rank0==4?&t3:&t2; t3.child=&t2;cout<<id<<" ";
 auto start=chrono::steady_clock::now();
 if(argc>1)s.width=atoi(argv[1]);
 s.configure();assert(!s.invert&&s.zx==1&&s.zu==3&&s.other==2);Search::start=clock();try{s.star();}catch(int){cout<<"incomplete ";}
 for(auto z:Search::layer)cout<<z<<" ";s.report();
 if(rank0==4)t3.report(); if(rank0>=3)t2.report();
 cout<<"abel "<<s.abel<<" nf "<<s.bySingle<<" "<<s.byKlein<<" "<<s.shortened<<" pass "<<s.passes<<" "<<s.transforms<<" "<<s.clashes<<" "<<t3.passes<<" "<<t3.transforms<<" "<<t3.clashes<<endl;
 cout<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
}
