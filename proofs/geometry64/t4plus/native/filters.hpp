#pragma once
#include "kap_engine.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace kap {
namespace filter_detail {
inline bool solved(Engine& engine,int code) {
    if(code==3) code=engine.certificate();
    if(code<0) throw std::runtime_error("native cycle checker exhausted");
    return code>0;
}

// IDs are assigned in exactly the same enumeration order as in cycles.cjs.
// In particular, keep the first orientation observed for each word ID.
class Tables {
    int n;
    struct Label {
        int32_t w[12]{};
        int len=0;
        uint16_t rep=0,best=0,transform[24]{};
        std::vector<uint8_t> pairs;
    };
    std::vector<Label> labels{1};
    static int power(int n,int k) {
        int x=1;
        while(k--) x*=n;
        return x;
    }
    int canon(const int32_t* w,int len,bool permute) const {
        int best=INT32_MAX;
        for(int i=0;i<len;i+=2) for(int dir:{-1,1}) {
            int k=1,next=0,id[4]={-1,-1,-1,-1};
            int pos=dir<0?(i?i-1:len-1):i;
            for(int j=0;j<len;j++) {
                int p=w[pos];
                if(permute) {
                    if(id[p]<0) id[p]=next++;
                    p=id[p];
                }
                k=k*n+p;
                pos+=dir;
                if(pos<0) pos=len-1;
                if(pos==len) pos=0;
            }
            best=std::min(best,k);
        }
        return best;
    }
    void build(Engine& eng,int edges,std::unordered_map<int,uint16_t>& ids) {
        const int len=edges*2;
        auto& table=mask[edges];
        auto& tag=tags[edges];
        table.resize(power(n,len-1));
        tag.resize(table.size()*n);
        int32_t w[12]{},path[12]{};
        std::unordered_map<int,bool> memo;
        auto go=[&](auto&& self,int d,int code)->void {
            for(int p=0;p<n;p++) {
                if(d && path[d-1]==p) continue;
                path[d]=p;
                if(d<len-1) {self(self,d+1,code*n+p); continue;}
                if(p==path[0]) continue;
                std::copy_n(path+1,len-1,w);
                w[len-1]=path[0];
                int key=canon(w,len,true);
                auto it=memo.find(key);
                if(it==memo.end()) {
                    Word word{w,len};
                    it=memo.emplace(key,solved(eng,eng.classifyBouquet(n,&word,1))).first;
                }
                if(it->second) {table[code]|=uint8_t(1u<<p); continue;}
                auto& index=ids[canon(w,len,false)];
                if(!index) {
                    if(labels.size()>=65536) throw std::runtime_error("cycle label overflow");
                    index=uint16_t(labels.size());
                    labels.emplace_back();
                    auto& label=labels.back();
                    if(n==3) {
                        for(int i=0;i<len;i++) if(w[i]) label.w[label.len++]=(i&1)?w[i]:-w[i];
                    } else {
                        label.len=len;
                        std::copy_n(w,len,label.w);
                    }
                }
                tag[n*code+p]=index;
            }
        };
        go(go,0,0);
    }
    void prepare(const std::unordered_map<int,uint16_t>& ids) {
        for(size_t i=1;i<labels.size();i++) {
            auto& w=labels[i];
            w.rep=uint16_t(i);
            int32_t perm[4]={0,1,2,3},v[12];
            int j=0;
            do {
                for(int h=0;h<w.len;h++) v[h]=perm[w.w[h]];
                auto id=ids.at(canon(v,w.len,false));
                w.transform[j]=id;
                if(id<w.rep) {w.rep=id; w.best=uint16_t(j);}
                ++j;
            } while(std::next_permutation(perm,perm+4));
        }
    }
public:
    std::vector<uint8_t> mask[7];
    std::vector<uint16_t> tags[7];
    Tables(int n,Engine& eng):n(n) {
        std::unordered_map<int,uint16_t> ids;
        for(int k=2;k<=(n==3?6:4);k++) build(eng,k,ids);
        if(n==4) prepare(ids);
    }
    bool impossible(Engine& eng,int a,int b) {
        if(!a || !b || a==b) return false;
        if(n==4) {
            if(labels[a].rep>labels[b].rep || (labels[a].rep==labels[b].rep && a>b))
                std::swap(a,b);
            b=labels[b].transform[labels[a].best];
            a=labels[a].rep;
        } else if(a>b) std::swap(a,b);
        auto& x=labels[a]; const auto& y=labels[b];
        if(x.pairs.empty()) x.pairs.resize(labels.size());
        auto& hit=x.pairs[b];
        if(!hit) {
            if(n==3) {
                int32_t rel[28]={2,2,x.len};
                std::copy_n(x.w,x.len,rel+3);
                rel[3+x.len]=y.len;
                std::copy_n(y.w,y.len,rel+4+x.len);
                hit=solved(eng,eng.certificate(rel,4+x.len+y.len))?2:1;
            } else {
                Word words[2]={{x.w,x.len},{y.w,y.len}};
                hit=solved(eng,eng.classifyBouquet(4,words,2))?2:1;
            }
        }
        return hit==2;
    }
};

struct BouquetMemo {
    // At most 5 short cycles per cached entry. Longer inputs bypass the
    // cache, never a proof. Equality includes rank, lengths and all letters.
    struct Entry {uint8_t n,len,result,packed[35];};
    std::unique_ptr<Entry[]> table;
    bool reject(Engine& eng,int n,Word* list,int count) {
        if(count>5) return solved(eng,eng.classifyBouquet(n,list,count));
        if(!table) table.reset(new Entry[131072]());
        uint32_t h=uint32_t(n);
        uint8_t bytes[35];
        int size=0;
        for(int i=0;i<count;i++) {
            h=h*67u+(bytes[size++]=uint8_t(list[i].size()));
            for(int x:list[i]) h=h*67u+(bytes[size++]=uint8_t(x));
        }
        Entry& e=table[(h*0x9e3779b9u)>>15];
        if(e.n==n && e.len==size && !std::memcmp(e.packed,bytes,size)) return e.result;
        bool bad=solved(eng,eng.classifyBouquet(n,list,count));
        e.n=uint8_t(n); e.len=uint8_t(size); e.result=bad;
        std::memcpy(e.packed,bytes,size);
        return bad;
    }
};
} // namespace filter_detail

// One cache per synchronous worker, shared between its sequential slices.
struct FilterCache {
    std::unique_ptr<Engine> checker;
    std::unique_ptr<filter_detail::Tables> small[2];
    filter_detail::BouquetMemo bouquet;
    Engine& engine() {
        if(!checker) checker.reset(new Engine);
        return *checker;
    }
    filter_detail::Tables* get(int n) {
        auto& entry=small[n-3];
        if(!entry) entry.reset(new filter_detail::Tables(n,engine()));
        return entry.get();
    }
};

class Filters {
    const int n,m,size,cycles;
    int depth=0;
    FilterCache own;
    FilterCache* cache;
    filter_detail::Tables* tab=nullptr;
    Engine* eng=nullptr;
    std::vector<int16_t> target,other,degree;
    struct Frame {
        int pivot=-1;
        uint16_t first=0,second=0;
        uint8_t used=0,selected=0;
        bool bad=false;
    };
    std::vector<Frame> path;
    std::vector<uint8_t> masks,visited,rowMaps;
    std::vector<uint16_t> label;
    std::vector<std::array<int32_t,6>> words;
    std::vector<Word> spans;

    template<int N>
    void walk(int col,int code,int length,uint8_t* banned,uint16_t* current,int prior,int second) {
        visited[col]=1;
        for(int p=0;p<N;p++) {
            int x=N*col+p,j=other[x];
            if(j<0 || visited[j]) continue;
            int word=(code*N+p)*N+target[x];
            if(degree[j]<N) {
                banned[j]|=tab->mask[length][word];
                if(N==4 || length>=4) for(int q=0;q<N;q++) {
                    int y=N*j+q;
                    if(target[y]>=0 || (banned[j]>>q&1)) continue;
                    int c=tab->tags[length][word*N+q];
                    if(!c) continue;
                    if(tab->impossible(*eng,c,prior) ||
                       (N==4 && tab->impossible(*eng,c,second)) ||
                       tab->impossible(*eng,c,current[y])) banned[j]|=uint8_t(1u<<q);
                    else if(!current[y] || c<current[y]) current[y]=uint16_t(c);
                }
            }
            if(length<(N==3?6:4) && degree[j]>1)
                walk<N>(j,word,length+1,banned,current,prior,second);
        }
        visited[col]=0;
    }
    void scan(int i,int p) {
        auto& f=path[depth];
        if(f.pivot==i*n+p) return;
        auto* banned=masks.data()+m*depth;
        auto* current=label.data()+size*depth;
        std::fill_n(banned,m,0);
        std::fill_n(current,size,0);
        if(n==3) walk<3>(i,p,2,banned,current,f.first,0);
        else walk<4>(i,p,2,banned,current,f.first,f.second);
        f.pivot=i*n+p;
    }
    bool bouquet(int i,int j,int p,int q,Frame* child) {
        const Frame& old=path[depth];
        int a=i*n,b=j*n,l=0;
        int32_t raw[6]={p,q};
        for(int r=0;r<n;r++) if(other[a+r]==j) {
            raw[2]=target[a+r]; raw[3]=r; l=4; break;
        }
        if(!l) for(int r=0;r<n && !l;r++) {
            const int v=other[b+r];
            if(v<0) continue;
            for(int s=0;s<n;s++) if(other[a+s]==v) {
                raw[2]=r; raw[3]=target[b+r]; raw[4]=target[a+s]; raw[5]=s;
                l=6; break;
            }
        }
        if(!l || (!child && old.selected+1<cycles)) return true;
        int used=old.used,idx=old.selected;
        uint8_t map[128];
        std::memcpy(map,rowMaps.data()+n*idx,n);
        auto& out=words[idx];
        for(int t=0;t<l;t++) {
            int x=raw[t];
            if(!map[x]) map[x]=uint8_t(++used);
            out[t]=map[x]-1;
        }
        spans[idx]={out.data(),l};
        if(idx+1==cycles) return !cache->bouquet.reject(*eng,n,spans.data(),cycles);
        // Only nonterminal transitions commit the next canonical row map.
        std::memcpy(rowMaps.data()+n*(idx+1),map,n);
        child->selected=uint8_t(idx+1); child->used=uint8_t(used);
        return true;
    }

    // BFS comparisons need only fully occupied columns. Compute their
    // rooted star embeddings lazily if the group check lets the node pass.
    struct Mapping {int16_t row[8]{},rev[8]{},start[9]{};};
    struct FullColumn {bool ready=false; std::vector<Mapping> maps;};
    int width=0,competitors=0;
    int16_t f[8]{},color[8]{};
    std::vector<int16_t> col,seen,full;
    std::vector<int32_t> code;
    std::vector<FullColumn> columns;
    void find(int x) {
        auto& entry=columns[x];
        Mapping map;
        std::fill_n(map.row,n,-1);
        std::fill_n(map.rev,n,-1);
        std::fill_n(map.start,width,-1);
        std::fill_n(seen.data(),m,-1);
        map.start[0]=int16_t(x); seen[x]=0;
        auto go=[&](auto&& self,int p)->void {
            if(entry.maps.size()>=128) return;
            if(p==n) {
                if(!x) {
                    int j=0;
                    while(j<n && map.row[j]==j) ++j;
                    if(j==n) return;
                }
                entry.maps.push_back(map);
                return;
            }
            int q=f[p],j=color[p];
            for(int r=0;r<n;r++) {
                if(map.row[p]!=-1?map.row[p]!=r:map.rev[r]!=-1) continue;
                int v=other[n*x+r],s=target[n*x+r];
                if(map.start[j]!=-1?map.start[j]!=v:seen[v]!=-1) continue;
                if(map.row[q]!=-1?map.row[q]!=s:map.rev[s]!=-1) continue;
                bool a=map.row[p]<0,b=map.row[q]<0,c=map.start[j]<0;
                map.row[p]=int16_t(r); map.row[q]=int16_t(s);
                map.rev[r]=int16_t(p); map.rev[s]=int16_t(q);
                map.start[j]=int16_t(v); seen[v]=int16_t(j);
                self(self,p+1);
                if(a) map.row[p]=map.rev[r]=-1;
                if(b) map.row[q]=map.rev[s]=-1;
                if(c) map.start[j]=seen[v]=-1;
            }
        };
        go(go,0);
        entry.ready=true;
        competitors+=!entry.maps.empty();
    }
    void drop(int x) {
        if(width && degree[x]==n) {
            full.pop_back();
            auto& e=columns[x];
            competitors-=!e.maps.empty();
            e.maps.clear(); e.ready=false;
        }
    }
    int prefix() {
        std::fill_n(seen.data(),m,-1);
        for(int j=0;j<width;j++) seen[j]=col[j]=int16_t(j);
        int next=width;
        for(int u=1;u<next;u++) for(int p=0;p<n;p++) {
            int x=n*col[u]+p,v=other[x];
            if(v<0) return n*u+p;
            if(seen[v]<0) { col[next]=int16_t(v); seen[v]=int16_t(next++); }
            code[u*n+p]=seen[v]*n+target[x];
        }
        return n*next;
    }
    bool wins(int limit,const Mapping& map) {
        std::fill_n(seen.data(),m,-1);
        for(int j=0;j<width;j++) { col[j]=map.start[j]; seen[col[j]]=int16_t(j); }
        int next=width;
        for(int u=1;u<next;u++) for(int p=0;p<n;p++) {
            if(n*u+p==limit) return false;
            int x=n*col[u]+map.row[p],v=other[x];
            if(v<0) return false;
            if(seen[v]<0) { col[next]=int16_t(v); seen[v]=int16_t(next++); }
            int value=seen[v]*n+map.rev[target[x]],orig=code[u*n+p];
            if(value!=orig) return value<orig;
        }
        return false;
    }
public:
    // The DFS must add all physical edges including the initial star and
    // remove in exact reverse order. Slots must be valid unoccupied cells.
    Filters(int n,int m,bool canonical,const int32_t* star,int bouquetCount=0,
            FilterCache* shared=nullptr)
        :n(n),m(m),size(n*m),cycles(n>=5?bouquetCount:0),cache(shared?shared:&own) {
        if(n<1 || m<1 || n>128 || m>512 || size>16384 || cycles<0 || cycles>64)
            throw std::invalid_argument("filter dimensions");
        if(canonical && n<=8) {
            if(!star) throw std::invalid_argument("missing canonical star");
            width=1;
            for(int i=0;i<n;i++) {
                auto e=star+4*i;
                if(e[0]!=0 || e[1]<1 || e[1]>width || e[1]>=m || e[2]!=i ||
                   (unsigned)e[3]>=(unsigned)n || e[3]==i)
                    throw std::invalid_argument("invalid canonical star");
                if(e[1]==width) ++width;
                f[i]=int16_t(e[3]); color[i]=int16_t(e[1]);
            }
            col.resize(m); seen.resize(m); code.resize(size); columns.resize(m); full.reserve(m);
        }
        const int levels=size/2+1;
        if((n==3 && m>=4) || n==4) {
            tab=cache->get(n); eng=&cache->engine();
            visited.resize(m);
            masks.resize(m*levels); label.resize(size*levels);
        } else if(cycles) {
            eng=&cache->engine();
            rowMaps.resize(n*cycles);
            words.resize(cycles); spans.resize(cycles);
        }
        if(width || tab || cycles) {
            target.assign(size,-1); other.assign(size,-1);
            degree.resize(m); path.resize(levels);
        }
    }
    bool fits(int i,int j,int p,int q) {
        if(!tab && !cycles) return true;
        if(path[depth].bad) return false;
        if(!degree[i] || !degree[j]) return true;
        if(tab) {
            scan(i,p);
            return !(masks[depth*m+j]>>q&1);
        }
        return bouquet(i,j,p,q,nullptr);
    }
    void add(int i,int j,int p,int q) {
        if(path.empty()) return;
        auto& child=path[depth+1];
        child=path[depth]; child.pivot=-1;
        if(!child.bad && degree[i] && degree[j]) {
            if(tab) {
                scan(i,p);
                child.bad=(masks[depth*m+j]>>q)&1;
                auto c=label[depth*size+j*n+q];
                if(n==3) { if(!child.first) child.first=c; }
                else if(c && c!=child.first && c!=child.second) {
                    if(!child.first || c<child.first) {
                        child.second=child.first; child.first=c;
                    } else if(!child.second || c<child.second) child.second=c;
                }
            } else if(cycles) child.bad=!bouquet(i,j,p,q,&child);
        }
        int x=n*i+p,y=n*j+q;
        target[x]=int16_t(q); target[y]=int16_t(p);
        other[x]=int16_t(j); other[y]=int16_t(i);
        if(++degree[i]==n && width) full.push_back(int16_t(i));
        if(++degree[j]==n && width) full.push_back(int16_t(j));
        ++depth;
    }
    void remove(int i,int j,int p,int q) {
        if(path.empty()) return;
        drop(j); drop(i);
        --degree[i]; --degree[j]; --depth;
        int x=n*i+p,y=n*j+q;
        target[x]=target[y]=other[x]=other[y]=-1;
    }
    bool bad() const { return !path.empty() && path[depth].bad; }
    bool passed() {
        if(!width) return true;
        for(int x:full) if(!columns[x].ready) find(x);
        if(!competitors) return true;
        int limit=prefix();
        for(int x:full) for(auto& map:columns[x].maps) if(wins(limit,map)) return false;
        return true;
    }
};
} // namespace kap
