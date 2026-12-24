#define PREF
#define main search_program
#ifndef PROGRAM
#define PROGRAM "cycles.cpp"
#endif
#include PROGRAM
#undef main
#include <cassert>
#include <random>
#include <set>
static int brute(const vector<int>& w){
    const int n=w.size();
    int best=65536;
    for(int base=0;base<n;base+=2)for(int direction:{-1,1}){
        int u=base+(direction==-1),v=0;
        for(int i=0;i<n;++i){
            int j=(u+n+direction)%n;
            v=v*2+((3+w[j]-w[u])%3==1);
            u=j;
        }
        best=min(best,min(v,((1<<n)-1)^v));
    }
    return best;
}
static int canonicalWord(const vector<int>& w){
    const int n=w.size();
    int best=INT32_MAX;
    for(int base=0;base<n;base+=2)for(int direction:{-1,1}){
        int u=base+(direction==-1),v=0;
        int seen[]={0,0,0},have=0;
        for(int i=0;i<n;++i){
            int& z=seen[w[u]];
            if(!z)z=++have;
            v=v*3+z-1;
            u=(u+n+direction)%n;
        }
        best=min(best,v);
    }
    return best;
}
int main(){
    auto s=make_unique<Solver>();s->n=3;s->mode=76483;s->m=28;
    std::mt19937 rnd(411);
    for(int g=3;g<=8;++g){
        s->girth=g;s->L=g;
        const auto* key=Solver::codes(g);
        map<int,int> uniqueWord,uniqueCode;
        int total=0;
        for(int start=0;start<3;++start)for(int bit=0;bit<(1<<(2*g-1));++bit){
            vector<int> w{start};
            for(int j=0;j<2*g-1;++j)w.push_back((w.back()+1+(bit>>j&1))%3);
            if(w.front()==w.back())continue;
            ++total;
            int word=canonicalWord(w),id=brute(w);
            if(uniqueWord.count(word))assert(uniqueWord[word]==id);
            if(uniqueCode.count(id))assert(uniqueCode[id]==word);
            uniqueWord[word]=id;uniqueCode[id]=word;
            int value=0;
            for(int j=0;j<2*g;++j)value=value*2+((w[(j+1)%(2*g)]+3-w[j])%3==1);
#ifndef PREF
            assert(key[value]==id);
#endif
            assert(key[value]==key[id]);
            for(int j=0;j<g;++j){
                s->arc[j][(j+1)%g]=w[2*j];
                s->arc[(j+1)%g][j]=w[2*j+1];
            }
            s->startCycle();
            if(g>=4)assert(s->startCode==key[id]);
        }
        assert(total==(1<<(2*g))+2);
        cerr<<g<<" words "<<total<<" classes "<<uniqueCode.size()<<endl;
        if(g==3)continue;
        // Two internally disjoint paths of g-1 edges between i=0 and j=1.
        // A legal assignment is selected among proper directed port labels.
        for(int trial=0;trial<2500;++trial){
            uint64_t layer[8]={1};
            fill_n(s->adj,Solver::limit,0);
            int i=0,j=1,p=rnd()%3,q=(p+1+rnd()%2)%3;
            vector<int> c;
            for(int branch=0;branch<2;++branch){
                int u=j,last=q;
                vector<int>w{p,q};
                for(int l=1;l<g;++l){
                    int v=l==g-1?i:2+(g-2)*branch+l-1;
                    int a=l==1?(q+1+branch)%3:(last+1+rnd()%2)%3;
                    int b=l==g-1?(p+1+branch)%3:(a+1+rnd()%2)%3;
                    if(a==b)a=3-last-b;
                    if(a==b||a==last||a<0||a>2)a=(last+1)%3;
                    if(a==b)a=(last+2)%3;
                    assert(a!=last&&a!=b);
                    s->arc[u][v]=a;s->arc[v][u]=b;
                    s->adj[u]|=1ull<<v;s->adj[v]|=1ull<<u;
                    layer[g-1-l]|=1ull<<v;
                    w.push_back(a);w.push_back(b);
                    u=v;last=b;
                }
                c.push_back(key[brute(w)]);
            }
            for(int order:{1,2})for(int y:{c[0],c[1],int(rnd()%(1<<(2*g)))}){
                #ifndef PREF
                s->rankOrder=order;
#else
                if(order==2)continue;
#endif
                s->startCode=y;
                bool got=s->earlierCycle(layer,g-1,j,p,q,Solver::turn(p,q));
                bool expect=order==1?min(c[0],c[1])<y:max(c[0],c[1])>y;
                assert(got==expect);
            }
        }
    }
}
