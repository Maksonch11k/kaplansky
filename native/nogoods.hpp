#pragma once
#include "kap_engine.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <cstdint>
#include <memory>
#include <vector>

namespace kap {
// A clause forbids the conjunction of its X edges. No column number,
// symmetry score, choice ordinal or particular width is a premise.
// "allRows" restricts a solvability proof to the entire row support.
// Only a collision of marked coordinates can omit that restriction.
struct PairRule {
    static constexpr int limit=18, labels=limit*2;
    int count=0,rows=0,cols=0;
    bool allRows=false;
    int32_t edge[4*limit]{};
    using Mask=uint64_t;
    static int low(Mask m){return __builtin_ctzll(m);}
    static int bits(Mask m){return __builtin_popcountll(m);}
    // First occurrence gives dense names. This is for replay only.
    // The actual matcher below permits arbitrary simultaneous renaming.
    bool select(const int32_t* E,Mask take){
        count=rows=cols=0;allRows=false;
        if(!take||bits(take)>limit)return false;
        int R[labels],C[labels];
        auto index=[](int* ids,int &used,int id){
            int k=0;
            while(k<used&&ids[k]!=id)++k;
            if(k==used)ids[used++]=id;
            return k;
        };
        for(;take;take&=take-1){
            auto e=E+4*low(take);
            auto d=edge+4*count++;
            d[0]=index(C,cols,e[0]);d[1]=index(C,cols,e[1]);
            d[2]=index(R,rows,e[2]);d[3]=index(R,rows,e[3]);
        }
        return true;
    }
    // A compact identifier for a bucket, NEVER a proof of equality.
    static uint64_t seed(int count,int rows,int cols){
        return uint64_t(count+37*(cols+37*rows))*0x9e3779b97f4a7c15ull;
    }
    static uint64_t mix(unsigned u,unsigned v){
        uint64_t x=(std::min(u,v)*2048+std::max(u,v))*0xbf58476d1ce4e5b9ull;
        return (x^(x>>31))*0x94d049bb133111ebull;
    }
    uint64_t shape()const{
        unsigned a[labels]{},b[labels]{};
        for(int i=0;i<4*count;i+=4)for(int j=0;j<2;j++){
            ++a[edge[i+j]];++b[edge[i+2+j]];
        }
        uint64_t h=seed(count,rows,cols);
        for(int i=0;i<4*count;i+=4){
            unsigned u=a[edge[i]]*37+b[edge[i+2]],v=a[edge[i+1]]*37+b[edge[i+3]];
            h+=mix(u,v);
        }
        return h;
    }
    int tag()const{
        auto x=shape();
        return int((x^(x>>32))&0x7fffffffu);
    }
    static constexpr int stride=labels+1, extent=stride*stride;
    // Visit subsets in ascending mask order, without re-labelling every
    // vertex on every mask. Only degrees and support sizes enter shape().
    // An optional snapshot records which (rows,cols,count) occur at all.
    // It may contain stale positives. Exact matching is still compulsory.
    template<class Maybe>
    int tags(int32_t* out,const uint32_t* shapes,Maybe maybe)const{
        unsigned a[labels]{},b[labels]{};
        const int32_t* selected[limit];
        int n=0;
        unsigned available=~0u;
        if(shapes){
            available=0;
            for(int r=2;r<=rows;r++)for(int c=2;c<=cols;c++)
                available|=shapes[r*stride+c];
        }
        available&=(1u<<count)-1;
        auto visit=[&](auto&& self,int end,int k,int r,int c)->void{
            if(k>=2&&(available&(1u<<k))&&(!shapes||(shapes[r*stride+c]&(1u<<k)))){
                uint64_t h=seed(k,r,c);
                for(int d=0;d<k;d++){
                    auto x=selected[d];
                    h+=mix(a[x[0]]*37+b[x[2]],a[x[1]]*37+b[x[3]]);
                }
                int t=int((h^(h>>32))&0x7fffffffu);
                if(maybe(t))out[n++]=t;
            }
            unsigned possible=available>>(k+1);
            if(!possible)return;
            // Taking edge i leaves i lower positions. If even the next
            // allowed size cannot be reached this whole prefix is empty.
            for(int i=__builtin_ctz(possible);i<end;i++){
                auto x=edge+4*i;
                selected[k]=x;
                // decode requires distinct row and column endpoints.
                const int nc=c+(a[x[0]]==0)+(a[x[1]]==0);
                const int nr=r+(b[x[2]]==0)+(b[x[3]]==0);
                ++a[x[0]];++a[x[1]];++b[x[2]];++b[x[3]];
                self(self,i,k+1,nr,nc);
                --a[x[0]];--a[x[1]];--b[x[2]];--b[x[3]];
            }
        };
        if(available)visit(visit,count,0,0,0);
        // Equal edge count can still relax an all-rows premise.
        if(allRows&&(!shapes||(shapes[rows*stride+cols]&(1u<<count))))out[n++]=tag();
        return n;
    }
    // Exact subgraph embedding. Each of the two maps is injective, and
    // both endpoints of every matched edge must be the same two cells.
    bool embeds(const PairRule& host,int& fuel)const{
        if(count>host.count||rows>host.rows||cols>host.cols||fuel<=0)return false;
        return embedsIn(host.edge,host.count,fuel,false);
    }
    // A dense prefix has up to 50 pairs. The learned rule remains bounded
    // by limit. Anchoring is an optional shortcut, never an approximate hit.
    bool embedsIn(const int32_t* edges,int length,int& fuel,bool anchor)const{
        if(count<2||count>length||length>50||fuel<=0)return false;
        int A[2*labels],B[2*labels];
        std::fill_n(A,2*labels,-1);std::fill_n(B,2*labels,-1);
        Mask avail[2*labels]{};
        for(int i=0;i<length;i++)for(int j=0;j<4;j++)
            avail[edges[4*i+j]+(j>=2?labels:0)]|=Mask(1)<<i;
        auto visit=[&](auto&& self,int l,Mask free)->bool{
            if(!l)return true;
            if(--fuel<0)return false;
            const auto s=edge+4*(l-1);
            Mask cand=(anchor&&l==count)?Mask(1)<<(length-1):free;
            int x[4]={s[0],s[1],s[2]+labels,s[3]+labels};
            for(int j:x)if(A[j]>=0)cand&=avail[A[j]];
            for(;cand;cand&=cand-1){
                const int i=low(cand);
                const auto t=edges+4*i;
                for(int rev=0;rev<2;++rev){
                    if(--fuel<0)return false;
                    int fresh=0,j=0;
                    for(;j<4;++j){
                        int a=x[j],b=t[j^rev]+(j>=2?labels:0);
                        if(A[a]==b)continue;
                        if(A[a]!=-1||B[b]!=-1)break;
                        A[a]=b;B[b]=a;fresh|=1<<j;
                    }
                    if(j==4&&self(self,l-1,free^(Mask(1)<<i)))return true;
                    for(;fresh;fresh&=fresh-1){
                        int a=x[low(fresh)];B[A[a]]=-1;A[a]=-1;
                    }
                    if(fuel<=0)return false;
                }
            }
            return false;
        };
        return visit(visit,count,(Mask(1)<<length)-1);
    }
    // Reconstruct from the submitted edges only. In particular NO
    // ambient DFS facts, placement tests, or host memo are consulted.
    int proof(Engine& pure,bool allowScoped=true)const{
        if(count<2||rows<2||cols<2)return 0;
        int code=pure.pattern(rows,cols,edge,count);
        if(code==1)return 1;
        // An unscoped proposal can only use a collision. A subgroup
        // certificate would require all rows and must be discarded.
        if(code==3&&allowScoped)code=pure.certificate(true);
        return (code==2||code==4)?2:0;
    }
    int pack(int32_t* buf)const{
        buf[0]=allRows?rows:0;
        std::copy_n(edge,4*count,buf+1);return 1+4*count;
    }
    bool decode(const int32_t* p,size_t size){
        if(size<9||size>1+4*limit||(size-1)%4)return false;
        int n=(int(size)-1)/4;
        for(int a=0;a<n;++a){
            auto u=p+1+4*a;
            for(int j=0;j<4;++j)if(u[j]<0||u[j]>=labels)return false;
            if(u[0]==u[1]||u[2]==u[3])return false;
            for(int b=0;b<a;++b)for(int i=0;i<2;++i)for(int j=0;j<2;++j){
                auto v=p+1+4*b;
                if(u[i]==v[j]&&u[2+i]==v[2+j])return false;
            }
        }
        if(!select(p+1,(Mask(1)<<n)-1)||!std::equal(edge,edge+4*n,p+1))return false;
        allRows=p[0]!=0;
        return !allRows||rows==p[0];
    }
};

// Immutable, process-wide index. The archive is a set of hints only.
// An exact match from this index still needs a proof in the running engine.
class PairArchive {
    static constexpr unsigned bins=1<<18;
    struct Ref {uint32_t tag,offset;};
    std::vector<uint8_t> data;
    std::vector<Ref> order;
    std::vector<uint32_t> starts;
    static uint32_t tag(uint64_t h){return uint32_t(h^(h>>32));}
    static unsigned bin(uint32_t t){return t&(bins-1);}
    // The constructor validates all length fields before indexing them.
    void unpack(size_t at,PairRule& p)const{
        auto header=data[at++];
        p.count=header&31;p.allRows=header&64;p.rows=p.cols=0;
        for(int i=0;i<2*p.count;++i){
            int x=data[at++],k=4*(i/2)+(i&1);
            p.edge[k]=x&15;p.edge[k+2]=x>>4;
            p.cols=std::max(p.cols,(x&15)+1);p.rows=std::max(p.rows,(x>>4)+1);
        }
    }
public:
    unsigned sizes=0;
    PairArchive(const uint8_t* src,size_t len){
        if(!src||len<8||len>24000000||std::memcmp(src,"KNG1",4))throw std::invalid_argument("archive");
        unsigned total=src[4]+(src[5]<<8)+(src[6]<<16)+(unsigned(src[7])<<24);
        if(!total||total>600000||total>(len-8)/5)throw std::invalid_argument("count");
        data.assign(src,src+len);
        starts.resize(bins+1);
        std::vector<Ref> refs;refs.reserve(total);
        uint32_t pos=8;
        PairRule p;
        for(unsigned j=0;j<total;++j){
            if(pos>=len)throw std::invalid_argument("record");
            int n=data[pos]&31;
            if((data[pos]&~95)||n<2||n>18||pos+1+2*n>len)throw std::invalid_argument("edges");
            unpack(pos,p);
            auto t=tag(p.shape());
            refs.push_back({t,pos});
            sizes|=1u<<n;
            ++starts[bin(t)+1];
            pos+=1+2*n;
        }
        if(len-pos>=4)throw std::invalid_argument("trailing bytes");
        for(unsigned i=1;i<=bins;i++)starts[i]+=starts[i-1];
        auto index=starts;
        order.resize(total);
        for(auto item:refs)order[index[bin(item.tag)]++]=item;
    }
    int size()const{return int(order.size());}
    bool record(int i,PairRule& p)const{
        if(i<0||i>=size())return false;
        PairRule raw;
        unpack(order[i].offset,raw);
        int32_t buf[73];int n=raw.pack(buf);
        return p.decode(buf,n);
    }
    bool find(const PairRule& host,int n,PairRule& found,const std::vector<uint32_t>* hidden=nullptr)const{
        if(!(sizes&(1u<<host.count)))return false;
        uint32_t t=tag(host.shape()),k=bin(t);
        int budget=900;
        for(uint32_t i=starts[k];i<starts[k+1]&&budget>0;i++){
            if(hidden&&i/32<hidden->size()&&((*hidden)[i/32]&(1u<<(i%32))))continue;
            if(order[i].tag!=t||!record(i,found)||found.count!=host.count||
               (found.allRows&&found.rows!=n))continue;
            if(found.embeds(host,budget))return true;
        }
        return false;
    }
};

class RuleBank {
    static constexpr int slots=4096,ways=3;
    struct Slot { uint64_t tag=0; PairRule rule; };
    struct Bucket { Slot line[ways]; unsigned next=0; };
    std::unique_ptr<Bucket[]> table;
    std::unique_ptr<Engine> verifier;
    static int slot(uint64_t h){return int((h^(h>>37)^(h>>17))&(slots-1));}
    unsigned sizes=0;
    const PairArchive* archive=nullptr;
    // The last few rules also receive a bounded arbitrary-subgraph
    // search. This catches cores with unrelated extra pairs.
    std::array<PairRule,8> recent{};
    unsigned write=0;
public:
    // A hit carries its original verified premises, even after relabelling.
    PairRule winner;
    std::vector<uint32_t> hidden;
    bool record(int i,PairRule& p)const{return archive&&archive->record(i,p);}
    void attach(const PairArchive* bank){archive=bank;}
    bool present(int k)const{return k>=2&&k<=PairRule::limit&&((sizes|(archive?archive->sizes:0))&(1u<<k));}
    bool empty()const{return !sizes&&!archive;}
    bool historic(const PairRule& candidate,int n){
        if(!archive)return false;
        PairRule p;
        if(!archive->find(candidate,n,p,&hidden))return false;
        int code=prove(p);
        if(code!=1&&!(code==2&&p.allRows&&p.rows==n))return false;
        admit(p);winner=p;
        return true;
    }
    bool match(const PairRule& pattern,int n,bool generalOnly=false,PairRule* found=nullptr)const{
        if(!table||!(sizes&(1u<<pattern.count)))return false;
        uint64_t h=pattern.shape();
        for(const auto& entry:table[slot(h)].line){
            const auto& r=entry.rule;
            if(entry.tag!=h||r.count!=pattern.count||
               (r.allRows&&(generalOnly||r.rows!=n)))continue;
            int budget=600;
            if(r.embeds(pattern,budget)){if(found)*found=r;return true;}
        }
        return false;
    }
    bool contains(const PairRule& pattern,int n,PairRule* found=nullptr)const{
        int budget=512;
        for(unsigned j=0;j<recent.size()&&budget>0;++j){
            auto& r=recent[(write-1-j)%recent.size()];
            if(!r.count||r.count>=pattern.count||(r.allRows&&r.rows!=n))continue;
            if(r.embeds(pattern,budget)){if(found)*found=r;return true;}
        }
        return false;
    }
    bool denseRecent(const int32_t* edges,int depth,int rows){
        int fuel=144;
        for(unsigned j=0;j<recent.size()&&fuel>0;j++){
            const auto& r=recent[(write-1-j)%recent.size()];
            if(!r.count||r.cols>10||r.rows>rows||(r.allRows&&r.rows!=rows))continue;
            if(r.embedsIn(edges,depth,fuel,true)){winner=r;return true;}
        }
        return false;
    }
    bool hasLocal()const{return sizes!=0;}
    int prove(const PairRule& p,bool allowScoped=true){
        if(!verifier)verifier.reset(new Engine);
        return p.proof(*verifier,allowScoped);
    }
    bool admit(const PairRule& p){
        if(match(p,p.rows,!p.allRows))return false;
        if(!table)table.reset(new Bucket[slots]);
        uint64_t h=p.shape();
        auto& b=table[slot(h)];
        auto& e=b.line[b.next++%ways];
        e.tag=h;e.rule=p;sizes|=1u<<p.count;
        recent[write++%recent.size()]=p;
        return true;
    }
    bool import(const int32_t* data,size_t len,bool save){
        PairRule p;
        if(!p.decode(data,len))return false;
        int result=prove(p,p.allRows);
        if(result!=1&&!(result==2&&p.allRows))return false;
        if(save)admit(p);
        return true;
    }
};

struct Nogoods {
    using U=PairRule::Mask;
    int checks=0,hits=0,learned=0,removed=0,proofs=0,jumps=0,portable=0;
    int attempts=0,seen=0,visited=0,archived=0;
    // The 2-core and its one-edge deletions are candidate sets, never
    // proofs. Losing a tree leaf here only limits which clauses we try.
    struct Graph {
        U incident[512]{};
        const int32_t* E;
        int len;
        Graph(const int32_t* edges,int depth):E(edges),len(depth){
            for(int i=0;i<len;++i){
                incident[E[4*i]]|=U(1)<<i;
                incident[E[4*i+1]]|=U(1)<<i;
            }
        }
        U peel(U set,U check)const{
            while(check){
                int j=PairRule::low(check);check&=check-1;
                for(int t=0;t<2;++t){
                    U a=incident[E[4*j+t]]&set;
                    if(a&&!(a&(a-1))){set^=a;check|=a;}
                }
            }
            return set;
        }
        U core()const{
            U mask=~U(0)>>(64-len);
            return peel(mask,mask);
        }
    };
    // A proved clause may move the DFS back to the last premise. Do
    // not modify the parent choice array or the numbering of a cursor.
    template<class Pull=std::nullptr_t>
    int check(RuleBank& bank,int n,const int32_t* edges,int depth,bool extra,Pull pull=nullptr,bool cold=false){
        if((!cold&&bank.empty())||depth<2)return 0;
        const int offset=std::max(0,depth-64),len=depth-offset;
        Graph g(edges+4*offset,len);
        U set=g.core();
        if(!set||PairRule::bits(set)>PairRule::limit+2)return 0;
        auto query=[&](U mask){
            if(PairRule::bits(mask)<2||(!cold&&!bank.present(PairRule::bits(mask))))return 0;
            PairRule candidate;
            if(!candidate.select(g.E,mask))return 0;
            ++checks;
            if(!bank.match(candidate,n,false,&bank.winner)){
                if(bank.historic(candidate,n))++archived;
                else{
                    if constexpr(std::is_same_v<Pull,std::nullptr_t>)return 0;
                    else if(!cold||!pull(candidate.tag())||
                       !bank.match(candidate,n,false,&bank.winner))return 0;
                }
            }
            ++hits;
            int last=offset+64-__builtin_clzll(mask);
            if(last<depth)++jumps;
            return last;
        };
        if(int d=query(set))return d;
        if(extra){
            if((++visited&15)==1){
                PairRule host;
                if(host.select(g.E,set)&&bank.contains(host,n,&bank.winner)){
                    ++checks;++hits;
                    return offset+64-__builtin_clzll(set);
                }
            }
            int tries=2;
            for(U rest=set;rest&&tries--;rest&=rest-1){
                U bit=rest&-rest;
                U smaller=g.peel(set^bit,bit);
                if(int d=query(smaller))return d;
            }
        }
        return 0;
    }
    // A conflict is only a hint to start learning. Reduce by deleting
    // individual pairs and re-proving on the remaining edges. Restart
    // after each deletion, since proof search is deliberately bounded.
    template<class Emit>
    int learn(RuleBank& bank,int n,const int32_t* edges,int depth,Emit emit,bool force=false){
        if(depth<2)return 0;
        if(!force&&(++seen%32!=1||attempts>=24))return 0;
        const int offset=std::max(0,depth-64),len=depth-offset;
        Graph g(edges+4*offset,len);
        U set=g.core();
        PairRule best;
        if(!best.select(g.E,set)||best.count<2)return 0;
        ++attempts;
        int budget=48;
        auto certify=[&](PairRule& p){
            ++proofs;
            int r=bank.prove(p);
            if(r==2&&n!=p.rows)return false;
            p.allRows=r==2;
            return r!=0;
        };
        if(!certify(best))return 0;
        int start=best.count;
        auto highest=[](U x){return 63-__builtin_clzll(x);};
        for(;;){
            bool changed=false;
            for(U it=set;it;){
                U bit=U(1)<<highest(it);it^=bit;
                PairRule sub;
                if(!sub.select(g.E,set^bit)||sub.count<2)continue;
                if(--budget<0)return 0;
                if(certify(sub)){
                    best=sub;set^=bit;changed=true;break;
                }
            }
            if(!changed)break;
        }
        if(bank.admit(best)){
            ++learned;removed+=start-best.count;portable+=!best.allRows;
            emit(best);
        }
        int last=offset+highest(set)+1;
        if(last<depth)++jumps;
        return last;
    }
};
}
