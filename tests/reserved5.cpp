#include "tail.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
using namespace kap;
using V=std::vector<int32_t>;
using Edges=std::vector<std::pair<int,int>>;
constexpr int n=5,m=12,N=n*m;

static V inv(const V& a){
    V b;
    for(auto i=a.rbegin();i!=a.rend();++i)b.push_back(-*i);
    return b;
}
static V prod(V a,const V& b){
    for(auto x:b){
        if(!a.empty()&&a.back()==-x)a.pop_back();
        else a.push_back(x);
    }
    return a;
}
// Compare relators modulo cyclic conjugation, inversion and powers.
static V key(V a){
    while(!a.empty()&&a.front()==-a.back()){a.erase(a.begin());a.pop_back();}
    for(size_t d=1;d<a.size();d++)if(!(a.size()%d)&&std::equal(a.begin()+d,a.end(),a.begin())){
        a.resize(d);break;
    }
    V best=a;
    for(int i=0;i<2;++i){
        for(size_t j=0;j<a.size();++j){
            std::rotate(a.begin(),a.begin()+1,a.end());best=std::min(best,a);
        }
        a=inv(a);
    }
    return best;
}
static bool fits(const MapState& state,int x,int y){
    return x/n!=y/n&&x%n!=y%n&&state.fits(x/n,y/n,x%n,y%n);
}
static void add(MapState& s,int x,int y){s.add(x/n,y/n,x%n,y%n);}
static void remove(MapState& s,int x,int y){s.remove(x/n,y/n,x%n,y%n);}
// Confirm rollback and independence from the insertion order of the pairs.
static void rebuild(const MapState& s,const Edges& edges){
    MapState fresh(n,m);fresh.rank=10000;
    for(auto it=edges.rbegin();it!=edges.rend();++it){
        auto [x,y]=*it;
        assert(fits(fresh,x,y));add(fresh,x,y);
    }
    assert(s.degree==fresh.degree&&s.target==fresh.target);
    for(int i=0;i<m;i++)assert(fresh.score(i)==s.score(i));
    for(int x=0;x<N;x++)if(s.target[x]<0)
        for(int y=x+1;y<N;y++)if(s.target[y]<0)assert(fits(s,x,y)==fits(fresh,x,y));
}
int main(){
    std::mt19937 rand(630512);
    int same=0,hidden=0,checked=0,oracle=0,trials=0,sameOracle=0,independent=0,invalid=0;
    Charts charts;
    for(int k:{11,10,9}){
        // Keep 7 or 6 products in old columns. Generate conventional full
        // matchings before deciding how to visit any of the new columns.
        int b=6+(k%2),depth=(n*k-b)/2;
        int completed=0,attempts=0;
        while(completed<256){
            assert(++attempts<500);
            MapState s(n,m);s.rank=10000;
            Edges prefix;
            V mate(N,-1),cells(n*k);
            std::iota(cells.begin(),cells.end(),0);
            for(size_t i=0;i<cells.size();i++)std::swap(cells[i],cells[i+rand()%(cells.size()-i)]);
            for(int x:cells)if(mate[x]<0&&int(prefix.size())<depth){
                for(int y:cells)if(mate[y]<0&&fits(s,x,y)){
                    add(s,x,y);mate[x]=y;mate[y]=x;prefix.emplace_back(x,y);break;
                }
            }
            if(int(prefix.size())!=depth)continue;
            MapState trace=s;
            int local=0;
            auto replay=[&](bool reverse){
                V list,labels(m,-1),anchors(m,-1);
                Edges edges=prefix;
                int width=k;
                for(int c=0;c<k;c++)labels[c]=c;
                // Synthetic rank-three labels. Only the known completion's
                // consequences are whitelisted by the mock proof oracle.
                V rows[]={{},{1},{2},{3},{1,2,-3}};
                std::vector<V> cols(m),words(N);
                for(int c=0;c<k;c++)cols[c]={1,1+c%3,3,1+(c/3)%3,2,1+c/9,3};
                for(int x=0;x<n*k;x++){
                    if(s.target[x]<0){list.push_back(x);words[x]=prod(rows[x%n],cols[x/n]);}
                }
                assert(int(list.size())==b);
                std::stable_sort(list.begin(),list.end(),[&](int x,int y){return words[x].size()<words[y].size();});
                if(reverse)std::reverse(list.begin(),list.end());
                auto rename=[&](int x){assert(labels[x/n]>=0);return labels[x/n]*n+x%n;};
                auto test=[&](int x){return fits(trace,rename(x),rename(mate[x]));};
                auto put=[&](int x){
                    int a=rename(x),c=rename(mate[x]);
                    assert(test(x)&&trace.target[a]<0&&trace.target[c]<0);
                    add(trace,a,c);edges.emplace_back(a,c);
                };
                std::set<V> allow;
                bool repeated=false;
                for(size_t i=0;i<list.size();++i){
                    int x=list[i];
                    if(x<0)continue;
                    int y=mate[x],c=y/n;
                    if(labels[c]<0){
                        labels[c]=width++;anchors[c]=x;
                        cols[c]=prod(inv(rows[y%n]),words[x]);
                    }else if(anchors[c]>=0){
                        int a=anchors[c],u=mate[a]%n,v=y%n;
                        if(x/n==a/n){++same;repeated=true;}
                        assert(u!=v&&test(x)&&test(a));
                        put(a);put(x);anchors[c]=-1;
                        for(int q=0;q<n;q++){
                            words[n*c+q]=prod(rows[q],cols[c]);
                            if(q!=u&&q!=v)list.push_back(n*c+q);
                        }
                        allow.insert(key(prod(words[x],inv(words[y]))));
                    }else{
                        auto it=std::find(list.begin()+i+1,list.end(),y);
                        assert(it!=list.end());*it=-1;put(x);
                        allow.insert(key(prod(words[x],inv(words[y]))));
                    }
                }
                if(edges.size()<N/2)++hidden;
                if(local==1)rebuild(trace,edges);
                while(int(edges.size())>depth){
                    auto [x,y]=edges.back();edges.pop_back();remove(trace,x,y);
                }
                assert(trace.target==s.target&&trace.degree==s.degree);
                ++checked;
                if(reverse||local%16!=1)return;
                // The real search may accept earlier because of a budget.
                // It cannot exclude this completion even if all other
                // equations are vetoed. A long inherited equation disables
                // the memo so the truth table is local to this matching.
                Engine::Basis base;base.r=3;base.n=n;base.k=k;
                auto save=[&](V& v){base.words.push_back({v.data(),int(v.size())});};
                for(auto& row:rows)save(row);
                for(int j=0;j<k;j++)save(cols[j]);
                V rel(23,1);rel.back()=3;save(rel);
                Tail tail;EquationCache memo;
                auto prove=[&](const Engine::Basis&,Word w,const EquationCache::Key*){
                    ++trials;return !allow.count(key(V(w.begin(),w.end())));
                };
                assert(!tail.deferred<5>(base,m,depth,0,trace,charts,memo,prove));
                assert(tail.checks==1&&tail.probes>0);
                assert(!tail.reject(base,n,m,depth,0,trace,charts,memo,true,prove));
                assert(tail.checks==2);
                // The mock whitelists geometric completions even if their
                // equations force identical support labels. Check real
                // distinctness separately against a slow word oracle.
                auto clashes=[&](const V* words,int count){
                    for(int i=1;i<count;++i)for(int j=0;j<i;++j){
                        auto w=key(prod(words[i],inv(words[j])));
                        if(!w.empty()&&allow.count(w))return true;
                    }
                    return false;
                };
                bool inconsistent=clashes(rows,n)||clashes(cols.data(),k);
                tail.distinct=true;
                bool blocked=tail.deferred<5>(base,m,depth,0,trace,charts,memo,prove);
                if(!inconsistent){assert(!blocked);++independent;}
                if(blocked)++invalid;
                assert(tail.checks==3);
                rebuild(trace,prefix);
                ++oracle;sameOracle+=repeated;
            };
            // Enumerate on an independent copy. The replay starts with
            // exactly the fixed matching and uses no future pairing data.
            auto old=s;
            auto enumerateFull=[&](auto&& self,int x)->void{
                if(local>=32)return;
                while(x<N&&mate[x]>=0)++x;
                if(x==N){++completed;++local;replay(false);replay(true);return;}
                for(int y=x+1;y<N;y++)if(mate[y]<0&&fits(old,x,y)){
                    mate[x]=y;mate[y]=x;add(old,x,y);self(self,x+1);
                    remove(old,x,y);mate[x]=mate[y]=-1;
                }
            };
            enumerateFull(enumerateFull,0);
        }
    }
    assert(same&&sameOracle&&trials&&independent);
    std::cout<<"Consistent mocks "<<independent<<", inconsistent rejections "<<invalid<<"\n";
    std::cout<<"Replays "<<checked<<", same-column anchor pairs "<<same
             <<", hidden "<<hidden<<", actual reserved checks "<<2*oracle
             <<", including same-column "<<2*sameOracle<<", mock probes "<<trials<<"\n";
}
