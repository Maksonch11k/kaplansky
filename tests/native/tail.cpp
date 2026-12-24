#include "tail.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace kap;
using V=std::vector<int>;
static Word span(const V& w){return {w.data(),int(w.size())};}
static std::mt19937 rng(8091);
static V letters(int n,int rank=2){
    V w;
    while(int(w.size())<n){
        int v=(rng()%2?1:-1)*int(1+rng()%rank);
        if(w.empty()||(-w.back()!=v&&(int(w.size())+1<n||w.front()!=-v)))w.push_back(v);
    }
    return w;
}
// Independent coset model. Rewrite every reference on a merge. Store the
// representative and the power separately, without packed union-find.
struct Slow {
    struct Step{int to=0,power=0;};
    using Row=std::array<Step,6>;
    std::vector<Row> table;
    std::vector<bool> alive;
    int count=0,limit,width=4;
    static int mod(int d){return d&65535;}
    void link(int a,int s,int b,int e){
        table[a][s]={b,mod(e)};table[b][s^1]={a,mod(-e)};
    }
    struct Eq{int x,y,d;};
    bool merge(int x,int y,int d){
        std::vector<Eq> q{{x,y,d}};
        while(!q.empty()){
            auto [a,b,e]=q.back();q.pop_back();
            if(a==b){if(mod(e))return true;continue;}
            if(b>a){std::swap(a,b);e=mod(-e);}
            for(int i=1;i<=count;i++)if(alive[i])for(auto &u:table[i])
                if(u.to==a){u.to=b;u.power=mod(u.power+e);}
            for(auto& t:q){
                if(t.x==a){t.x=b;t.d=mod(t.d-e);}
                if(t.y==a){t.y=b;t.d=mod(t.d+e);}
            }
            alive[a]=false;
            for(int s=0;s<width;s++){
                auto u=table[a][s];auto &v=table[b][s];
                if(!u.to)continue;
                if(!v.to)v={u.to,mod(u.power-e)};
                else q.push_back({u.to,v.to,mod(e+v.power-u.power)});
            }
        }
        return false;
    }
    int apply(int i,const V& w,bool full){
        int x=i,y=i,l=0,h=int(w.size()),d=0;
        while(l<h){
            auto u=table[x][w[l]];
            if(!u.to)break;
            x=u.to;d-=u.power;++l;
        }
        while(l<h){
            auto u=table[y][w[h-1]^1];
            if(!u.to)break;
            y=u.to;d+=u.power;--h;
        }
        if(full&&count+h-l-1>limit)return -1;
        while(full&&h-l>=2){
            int s=w[l++];link(x,s,++count,0);
            if(x==y&&w[h-1]==(s^1)){--h;y=count;}
            x=count;
        }
        if(h==l)return merge(x,y,mod(d));
        if(h-l==1)link(x,w[l],y,d);
        return 0;
    }
    // Independent version with no triple index, packed spellings or rolling pointers.
    static V rotateBy(V w,int first){
        std::rotate(w.begin(),w.begin()+first,w.end());
        return w;
    }
    static V inverse(V w){
        std::reverse(w.begin(),w.end());
        for(auto& x:w)x^=1;
        return w;
    }
    static V shorten(V w){
        for(int i=1;i<int(w.size());){
            if(w[i]!=(w[i-1]^1)){++i;continue;}
            w.erase(w.begin()+i-1,w.begin()+i+1);
            i=std::max(1,i-1);
        }
        while(w.size()>1&&w.front()==(w.back()^1)){
            w.erase(w.begin());w.pop_back();
        }
        for(int p=1;p<int(w.size());++p)if(w.size()%p==0){
            bool power=true;
            for(int i=p;i<int(w.size());++i)if(w[i]!=w[i%p])power=false;
            if(power)return V(w.begin(),w.begin()+p);
        }
        return w;
    }
    static void augment(std::vector<V>& words,int original){
        std::vector<V> extra;
        for(int i=0;i<original;++i)for(int j=i+1;j<original;++j){
            int n=int(words[i].size()),m=int(words[j].size());
            if(n<3||m>32)continue;
            int best=std::max(3,n/3)-1;
            V diff;
            for(int t=0;t<m;++t){
                V b=rotateBy(words[j],t);
                for(const V& dir:{inverse(words[i]),words[i]})for(int d=n-1;d>=0;--d){
                    V a=rotateBy(dir,d);
                    int k=std::mismatch(a.begin(),a.end(),b.begin()).first-a.begin();
                    if(k<=best)continue;
                    best=k;diff=inverse(V(a.begin()+k,a.end()));
                    diff.insert(diff.end(),b.begin()+k,b.end());
                }
            }
            V v=shorten(diff);
            if(!v.empty()&&int(v.size())<=m+4)extra.push_back(v);
        }
        std::stable_sort(extra.begin(),extra.end(),[](auto& a,auto& b){return a.size()<b.size();});
        for(int i=0;i<std::min(3,int(extra.size()));++i){
            if(original+i<int(words.size())){
                V old=words[original+i];
                words.push_back(old);
            }else words.emplace_back();
            words[original+i]=extra[i];
            for(int k=1;k<3;++k)if(int off=int(extra[i].size())*k/3)words.push_back(rotateBy(extra[i],off));
        }
    }
    std::vector<V> expected;int oldTotal=0;
    bool run(std::vector<V> words,int max,int base,bool rotate=false,int rank=2,bool one=false,bool enriched=false){
        width=rank*2;
        for(auto& w:words)for(auto& x:w)x=2*(std::abs(x)-1)+(x<0);
        std::stable_sort(words.begin(),words.end(),[](auto& a,auto& b){return a.size()<b.size();});
        const int original=int(words.size());
        if(rotate)for(int j=0;j<original;j++){
            const int parts=std::min(rank==2?4:5,int(words[j].size()));
            for(int k=1;k<parts;++k){
                V w=words[j];
                std::rotate(w.begin(),w.begin()+w.size()*k/parts,w.end());
                words.push_back(w);
            }
        }
        if(enriched){
            oldTotal=int(words.size());
            if(rank==2)augment(words,original);
            expected=words;
        }
        limit=max;table.assign(max+1,{});alive.assign(max+1,true);
        count=1;link(1,base,1,1);
        bool full=true;
        for(int i=1;i<=count;i++){
            bool initial=full;
            for(int j=0;alive[i]&&j<((i<=(enriched?60:(rank==2?16:5))&&full)?int(words.size()):original);j++){
                int r=apply(i,words[j],full);
                if(r>0)return true;
                if(r<0){full=false;break;}
            }
            if(full&&alive[i])for(int j=0;j<width;j++)if(!table[i][j].to){
                if(count==max){full=false;break;}
                link(i,j,++count,0);
            }
            if(one&&!full)return false;
            if(initial&&!full&&alive[i]){
                // If exhaustion happened on filling a row, partial scans
                // still start at the current vertex.
                for(int j=0;j<original&&alive[i];++j)if(apply(i,words[j],false)>0)return true;
            }
        }
        for(int i=1;i<=count;i++)if(alive[i])for(int s=0;s<width;++s)if(!table[i][s].to)return false;
        return true;
    }
};
template<int Rank> static void trialTest(){
    TrialTable<Rank,384> test;
    Slow ref;
    int hits=0,misses=0;
    for(int t=0;t<4000;++t){
        int count=Rank+1+rng()%(8-Rank);
        std::vector<V> words;
        for(int j=0;j<count;++j)words.push_back(letters(2+rng()%18,Rank));
        std::vector<Word> rel;
        for(const auto& w:words)rel.push_back(span(w));
        const int cap=8+rng()%120;
        const bool got=test.template solve<true>(rel.data(),count,cap,true);
        const bool expected=ref.run(words,cap,0,true,Rank,true);
        assert(got==expected);
        if(got)++hits;else ++misses;
        const bool rich=test.template solve<true,true>(rel.data(),count,cap,true);
        const bool slow=ref.run(words,cap,0,true,Rank,true,true);
        assert(rich==slow);
        for(int i=0;i<int(ref.expected.size());++i){
            assert(test.rel[i].size==int(ref.expected[i].size()));
            assert(std::equal(ref.expected[i].begin(),ref.expected[i].end(),test.rel[i].w));
        }
        assert(test.added==int(ref.expected.size())-ref.oldTotal);
        test.added=0;
        if(t<350)assert(test.trial(rel.data(),count-1,rel.back())==ref.run(words,384,0,true,Rank,true));
        if(t<1000){
            bool ok=false;
            for(int j=0;j<Rank&&!ok;j++)ok=ref.run(words,cap,2*j,true,Rank);
            assert(ok==test.run(rel,cap,true));
        }
    }
    assert(hits&&misses);
    // None of these commuting relations precludes a free abelian image.
    std::vector<V> equations;
    for(int j=0;j<5;++j)equations.push_back({1,Rank,-1,-Rank});
    std::vector<Word> rel;
    for(auto& eq:equations)rel.push_back(span(eq));
    assert(!test.trial(rel.data(),4,rel.back()));
    assert(!test.run(rel,384,true));
    assert(!test.trial(rel.data(),1,rel.back()));
    assert(!test.trial(rel.data(),8,rel.back()));
    assert(!test.trial(rel.data(),4,span(letters(65,Rank))));
    assert(!test.quick(rel,384));
    assert(!test.trial(rel.data(),4,rel.back(),true));
    assert(!test.trial(rel.data(),4,span(letters(65,Rank)),true));
    for(int len:{31,32,33,63,64}){
        std::vector<V> a;
        for(int i=0;i<8;i++)a.push_back(letters(len,Rank));
        std::vector<Word> v;
        for(auto& w:a)v.push_back(span(w));
        test.added=0;
        assert(test.quick(v,384)==ref.run(a,384,0,true,Rank,true,true));
        assert(test.added==int(ref.expected.size())-ref.oldTotal);
        for(int i=0;i<int(ref.expected.size());++i){
            assert(test.rel[i].size==int(ref.expected[i].size()));
            assert(std::equal(ref.expected[i].begin(),ref.expected[i].end(),test.rel[i].w));
        }
    }
    std::cout<<"Enriched rank "<<Rank<<" passed 4000 random systems and length boundaries\n";
    std::cout<<"Rank "<<Rank<<": "<<hits<<" proved and "<<misses<<" unresolved, reference passed\n";
}
int main(){
    trialTest<2>();trialTest<3>();
    TailCosets fast;Slow slow;int hits=0,misses=0;
    for(int t=0;t<5000;t++){
        int count=2+rng()%5,cap=t<80?640:8+rng()%89;
        std::vector<V> v;
        for(int i=0;i<count;i++)v.push_back(letters(2+rng()%20));
        std::vector<Word> rel;
        for(auto &w:v)rel.push_back(span(w));
        const bool got=fast.run(rel,cap);
        const bool expected=slow.run(v,cap,0)||slow.run(v,cap,2);
        assert(got==expected);
        const int budget=t<6?TailCosets::Max:t<24?768:cap;
        const bool extra=fast.run(rel,budget,true);
        assert(extra==(slow.run(v,budget,0,true)||slow.run(v,budget,2,true)));
        if(got)++hits;else ++misses;
    }
    assert(hits&&misses);
    EquationCache memo;
    for(int t=0;t<10000;t++){
        EquationCache::Key a,b;
        std::vector<V> v;
        for(int j=0;j<6;j++){
            auto w=letters(2+rng()%30);
            assert(memo.extend(a,span(w)));
            std::rotate(w.begin(),w.begin()+rng()%w.size(),w.end());
            std::reverse(w.begin(),w.end());for(auto &x:w)x=-x;
            v.push_back(w);
        }
        for(int j=5;j>=0;j--)assert(memo.extend(b,span(v[j])));
        memo.save(a,t&1);
        assert(memo.lookup(b)==(t&1));
        assert(!memo.extend(a,span(v[0])));
        EquationCache::Key c;
        assert(!memo.extend(c,span(letters(32))));
    }
    EquationCache triples;
    for(int t=0;t<10000;++t){
        EquationCache::Key a,b;
        V w;
        const int len=1+rng()%20;
        while(int(w.size())<len)w.push_back((rng()%2?1:-1)*int(1+rng()%3));
        assert(triples.extend(a,span(w),3));
        triples.save(a,t&1);
        w[0]=-w[0];
        assert(triples.extend(b,span(w),3));
        assert(a.a!=b.a&&triples.lookup(a)==(t&1));
        assert(!triples.extend(b,span(letters(21)),3));
    }
    std::cout<<"Rotated cosets 5000 comparisons, 10000 rank-three cache checks OK\n";
    std::cout<<"Tail cosets "<<hits<<" positive, "<<misses<<" unresolved, 10000 cache checks OK\n";
}
