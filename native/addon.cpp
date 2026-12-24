// Use completed support proofs for reductions in the generic walk only.
// Independent proof executables never include this translation unit.
#define KAP_DERIVED_BOUNDS64 1
#include "kap_engine.hpp"
#include "filters.hpp"
#include "nogoods.hpp"
#include "apply74.hpp"
#include "lemmas.hpp"
#include "families65.hpp"
#include <chrono>
#include <string>
#include <unordered_map>
#include <atomic>
#include "aliases.hpp"
#include "shifts.hpp"
#include "recheck.hpp"
#include "orbits.hpp"
#include "modular.hpp"
#include "cubic.hpp"
#include "map_state.hpp"
#include "residual.hpp"
#include "coverage.hpp"
#include "charts.hpp"
#include "tail.hpp"
#include "packing.hpp"
#include "star.hpp"
#include "normal.hpp"
#include "polynomial.hpp"
#include "siblings.hpp"
#include "iso66.hpp"
#include "layers.hpp"
#include "subgroup64.hpp"
#include "s4gap64.hpp"
#include "s4all64.hpp"
#include "p12564.hpp"
#include "p43764.hpp"
#include "p51164.hpp"
#include "joint64.hpp"
#include "mining65.hpp"
#include "differences.hpp"
#include "dense67.hpp"
#if defined(_WIN32)
# define WIN32_LEAN_AND_MEAN
# ifndef NOMINMAX
#  define NOMINMAX
# endif
# include <windows.h>
# define EXPORT extern "C" __declspec(dllexport)
# define API(name, signature) using fn_##name=int(*)signature; \
    static const auto name=reinterpret_cast<fn_##name>(GetProcAddress(GetModuleHandleW(nullptr), #name))
#else
# define EXPORT extern "C" __attribute__((visibility("default")))
# define API(name, signature) extern "C" int name signature
#endif
// Minimal ABI subset of Node-API v3. Avoid linking a specific Node version.
// Opaque handles are pointer-sized, napi_int32_array has enum value 5.
using Env=struct napi_env__*;
using Value=struct napi_value__*;
using Info=struct napi_callback_info__*;
using Callback=Value(*)(Env,Info);
API(napi_get_cb_info,(Env,Info,size_t*,Value*,Value*,void**));
API(napi_get_typedarray_info,(Env,Value,int*,size_t*,void**,Value*,size_t*));
API(napi_get_value_double,(Env,Value,double*));
API(napi_create_int32,(Env,int32_t,Value*));
API(napi_create_function,(Env,const char*,size_t,Callback,void*,Value*));
API(napi_add_env_cleanup_hook,(Env,void(*)(void*),void*));
API(napi_set_named_property,(Env,Value,const char*,Value));

API(napi_open_handle_scope,(Env,void**));
API(napi_close_handle_scope,(Env,void*));
API(napi_throw_error,(Env,const char*,const char*));
API(napi_call_function,(Env,Value,Value,size_t,const Value*,Value*));
namespace {
// Direct-mapped exact cache. A hash collision can only evict an entry.
// Native generators are <= 8192; relations too long to store are misses.
// Two size classes bound storage at 4.15 MiB per loaded environment.
template<size_t Slots,size_t Length>
class Memo {
    struct Entry {
        uint16_t length;
        int16_t answer;
        int16_t key[Length];
    };
    std::unique_ptr<Entry[]> entries;
public:
    void clear() { entries.reset(); }
    int access(const int32_t *p,size_t n,int answer) {
        if(n>Length || (!entries && answer==3)) return 3;
        uint32_t hash=2166136261u;
        for(size_t i=0;i<n;i++) {
            if(p[i]<INT16_MIN || p[i]>INT16_MAX) return 3;
            hash=(hash^uint32_t(p[i]))*16777619u;
        }
        if(!entries) entries.reset(new Entry[Slots]());
        auto& e=entries[(hash^(hash>>16))&(Slots-1)];
        if(answer==3) {
            if(e.length!=n) return 3;
            for(size_t i=0;i<n;i++) if(e.key[i]!=p[i]) return 3;
            return e.answer;
        }
        e.length=uint16_t(n);
        e.answer=int16_t(answer);
        for(size_t i=0;i<n;i++) e.key[i]=int16_t(p[i]);
        return answer;
    }
};
struct Prefix72 {
    std::unique_ptr<kap::Engine> engine;
    std::unique_ptr<kap::Differences> diff;
    int rows=0,cols=0,kept=0;
    int32_t prior[2048]{};
    int check(int n,int m,const int32_t* edges,int depth,int sealed,int h){
        int peer[1024],overlap[1024]{};
        std::fill_n(peer,n*m,m);
        int active=2;
        for(int t=0;t<depth;t++){
            auto e=edges+4*t;
            if(unsigned(e[0])>=unsigned(m)||unsigned(e[1])>=unsigned(m)||e[0]>=e[1]||
               unsigned(e[2])>=unsigned(n)||unsigned(e[3])>=unsigned(n)||e[2]==e[3])return -1;
            const int a=e[0]*n+e[2],b=e[1]*n+e[3];
            if(peer[a]!=m||peer[b]!=m)return -1;
            peer[a]=e[1];peer[b]=e[0];active=std::max(active,1+e[1]);
        }
        if(!diff||n!=rows||m!=cols){
            diff=std::make_unique<kap::Differences>(true);
            rows=n;cols=m;kept=0;
        }
        int same=0;
        while(same<kept&&same<depth&&!std::memcmp(edges+4*same,prior+4*same,4*sizeof(int32_t)))++same;
        diff->rewind(same);kept=same;
        if(diff->check(n,m,m,edges,depth)){
            diff->rewind(same);
            return 1;
        }
        std::copy(edges+4*same,edges+4*depth,prior+4*same);
        kept=depth;
        const int* next=diff->overlay(active,depth);
        if(next)for(int x=0;x<n*active;x++)for(int y=next[x];y>=0;y=next[y]){
            const int i=x/n,j=y/n;
            if(i==j||x%n==y%n)return 1;
            if(++overlap[i*m+j]>h)return 3;
            if(i<sealed&&peer[x]>i&&peer[y]>i)return 2;
        }
        if(sealed==active&&m-active<=6){
            if(!engine)engine=std::make_unique<kap::Engine>();
            if(kap::Cosets72::check(*engine,n,active,edges,depth,m))return 4;
        }
        return 0;
    }
};
struct Context:kap::Engine {
    Prefix72 prefix72;
    // Lifetime belongs to the N-API worker environment, including on
    // Windows where the loader can unload a worker DLL before TLS teardown.
    std::unique_ptr<kap::Blocks73> blockState;
    kap::Blocks73& blocks(){
        if(!blockState)blockState=std::make_unique<kap::Blocks73>();
        return *blockState;
    }
    kap::Mining65 mining;
    kap::iso66::StarSelector selector66;
    std::unique_ptr<kap::Engine> runner,alternate,standard;
    uint32_t cubicSolved=0;
    kap::Orbits orbits;
    kap::PrePair pre;
    kap::RuleBank bans;
    std::unordered_map<int,std::shared_ptr<kap::apply74::Index>> indexes;
    std::unique_ptr<kap::apply74::Matcher> matcher;
    kap::Lemmas lemmas;
    // Private to this N-API environment. Keep only the preceding lesson.
    // The full ordered input (rank, lengths and letters) is the identity.
    using Lesson=std::unordered_map<std::string,kap::Lemmas::Key>;
    Lesson lesson;
    kap::Charts charts;
    kap::EquationCache equations,eq3;
    int projectionBudget=kap::Families65::configured();
    uint64_t projectionStats[6]{};
    std::unique_ptr<kap::TailCosets> tailCosets;
    std::unique_ptr<kap::TrialTable<2,7680>> pairTrial;
    std::unique_ptr<kap::TrialTable<3,3072>> tripleTrial;
    std::unique_ptr<kap::Aliases> aliases;
    kap::FilterCache filters;
    bool walking=false,pulling=false,deferRules=false;
    // A two-bit membership hint. Neither a positive nor a negative
    // filter lookup can establish a mathematical contradiction.
    std::vector<uint32_t> hints,pairHints,reductionShapes;
    static uint32_t fingerprint(const int32_t* key,size_t len){
        uint32_t h=2166136261u;
        for(size_t i=0;i<len;i++)h=(h^uint32_t(key[i]))*16777619u;
        return h&0x7fffffffu;
    }
    bool maybe(uint32_t t,bool pair=false)const{
        const auto& bits=pair&&!pairHints.empty()?pairHints:hints;
        auto bit=[&](uint32_t x){return bits[(x&0xffffffu)>>5]&(1u<<(x&31));};
        return !bits.empty()&&bit(t)&&bit((t^(t>>16))*0x9e3779b1u);
    }
    std::unique_ptr<kap::Engine> proofEngine;
    int reprove(const int32_t *p,size_t size){
        if(!proofEngine)proofEngine.reset(new kap::Engine);
        auto &e=*proofEngine;
        int r=e.certificate(p,size);
        if(r!=0)return r;
        if(e.rank==2&&e.R.size()<=8){
            if(!pairTrial)pairTrial.reset(new kap::TrialTable<2,7680>);
            if(pairTrial->quick(e.R,7680)||pairTrial->run(e.R,7680,true))return 4;
        }
        if(e.rank==3&&e.R.size()<=8){
            if(!tripleTrial)tripleTrial.reset(new kap::TrialTable<3,3072>);
            if(tripleTrial->run(e.R,3072,true))return 4;
        }
        // Below rank 17 both paths of Engine::check use the same
        // possibleMarkers<16>(), sorted relators and fixed 96 rows.
        // In rank 2 improve() was already tried and failed. Trying it
        // after the same unsuccessful enumeration cannot add a proof.
        if(e.rank<=16)return 0;
        return e.certificate(true);
    }
    Memo<8192,32> figureMemo;
    Memo<32768,32> small;
    Memo<4096,256> large;
    int access(const int32_t* p,size_t n,int answer=3) {
        return n<=32 ? small.access(p,n,answer) : large.access(p,n,answer);
    }
};
void cleanup(void* p) { kap_free66(); delete static_cast<Context*>(p); }
Value number(Env env,int result) {
    Value v=nullptr;
    napi_create_int32(env,result,&v);
    return v;
}
bool integer(Env env,Value v,int& x) {
    double d=0;
    if(napi_get_value_double(env,v,&d) || !(d>=0 && d<=INT32_MAX)) return false;
    x=int(d); return x==d;
}
struct Buffer {
    int32_t* data=nullptr;
    size_t size=0;
    bool read(Env env,Value v) {
        int type=-1;
        void* ptr=nullptr;
        if(napi_get_typedarray_info(env,v,&type,&size,&ptr,nullptr,nullptr)
           || type!=5 || (!ptr && size)) return false;
        data=static_cast<int32_t*>(ptr);
        return true;
    }
};
// An index is owned by a calculation, shared by its V8 environments.
// A single compiler appends new instructions. Readers pin a generation
// between cursor boundaries. They never hold a lock while traversing.
using Index74=kap::apply74::Index;
struct Directory74 {
    std::atomic_flag flag=ATOMIC_FLAG_INIT;
    std::unordered_map<int,std::weak_ptr<Index74>> slots;
    int serial=0;
    struct Guard{
        std::atomic_flag& flag;
        Guard(std::atomic_flag& f):flag(f){while(flag.test_and_set(std::memory_order_acquire)){}}
        ~Guard(){flag.clear(std::memory_order_release);}
    };
    int add(const std::shared_ptr<Index74>& item){
        Guard lock(flag);
        for(auto it=slots.begin();it!=slots.end();)
            if(it->second.expired())it=slots.erase(it);else ++it;
        if(serial==INT32_MAX)throw std::overflow_error("pair index ID");
        slots.emplace(++serial,item);return serial;
    }
    std::shared_ptr<Index74> get(int id){
        Guard lock(flag);
        auto it=slots.find(id);
        return it==slots.end()?nullptr:it->second.lock();
    }
};
static Directory74 directory74;
Value index74(Env env,Info info){
    Value args[3];size_t argc=3;void* opaque=nullptr;
    Buffer input;int op,id;
    if(napi_get_cb_info(env,info,&argc,args,nullptr,&opaque)||argc!=3||
       !integer(env,args[0],op)||!integer(env,args[1],id)||!input.read(env,args[2]))return number(env,-1);
    auto& c=*static_cast<Context*>(opaque);
    if(c.walking)return number(env,-1);
    try{
        if(op==0){
            if(input.size!=2||input.data[0]<2||input.data[1]<2||input.data[0]>1000||input.data[1]>1000)return number(env,-1);
            auto idx=std::make_shared<Index74>(input.data[0],input.data[1]);
            int token=directory74.add(idx);
            c.indexes.emplace(token,idx);
            return number(env,token);
        }
        if(op==1)return number(env,int(c.indexes.erase(id)));
        if(op==2){
            if(id==0){c.matcher.reset();return number(env,0);}
            auto idx=directory74.get(id);
            if(!idx)return number(env,-1);
            c.matcher=std::make_unique<kap::apply74::Matcher>(idx);
            c.matcher->refresh();return number(env,1);
        }
        if(op==3){
            if(!c.matcher||input.size<2)return number(env,-1);
            c.matcher->refresh();
            input.data[0]=int(c.matcher->generation());
            input.data[1]=int(c.matcher->watchCount());
            return number(env,1);
        }
        auto idx=directory74.get(id);
        if(!idx)return number(env,-1);
        if(op==4)return number(env,int(idx->published.load(std::memory_order_acquire)));
        if(op!=5&&op!=6)return number(env,-1);
        Directory74::Guard lock(idx->writing);
        kap::PairRule r;
        if(op==5){
            for(size_t p=0;p<input.size;){
                int len=input.data[p++];
                if(len<9||len>73||p+len>input.size||!r.decode(input.data+p,len))return number(env,-1);
                idx->add(r);p+=len;
            }
        }else{
            if(input.size!=2||input.data[0]<0||input.data[1]<input.data[0]||input.data[1]>383271)return number(env,-1);
            for(int i=input.data[0];i<input.data[1];i++){
                if(c.bans.hidden.size()>size_t(i/32)&&(c.bans.hidden[i/32]&(1u<<(i%32))))continue;
                if(!c.bans.record(i,r))return number(env,-1);
                idx->add(r);
            }
        }
        idx->publish();
        return number(env,int(idx->proofs.last));
    }catch(...){return number(env,-1);}
}
Value match74(Env env,Info info){
    Value args[6];size_t argc=6;void* opaque=nullptr;
    Buffer input,out;int n,m,d,mode;
    if(napi_get_cb_info(env,info,&argc,args,nullptr,&opaque)||argc!=6||
       !integer(env,args[0],n)||!integer(env,args[1],m)||!integer(env,args[2],d)||!integer(env,args[3],mode)||
       !input.read(env,args[4])||!out.read(env,args[5])||n<2||m<2||m>1000||n>1000||
       d>n*m/2||input.size<size_t(4*d)||out.size<73||mode>1)return number(env,-1);
    auto& c=*static_cast<Context*>(opaque);
    if(c.walking||!c.matcher)return number(env,-1);
    try{
        if(!c.matcher->check(n,m,input.data,d,c.bans,mode==1))return number(env,0);
        return number(env,c.bans.winner.pack(out.data));
    }catch(...){return number(env,-1);}
}
struct Host {
    Env env;
    Value fn,exchange,self;
    int call(int op,int active,int depth,const int32_t* data=nullptr,int count=0){
        Buffer buf;
        if(!buf.read(env,exchange) || buf.size<size_t(count+3))throw std::runtime_error("invalid exchange");
        buf.data[0]=op;buf.data[1]=active;buf.data[2]=depth;
        if(count)std::copy_n(data,count,buf.data+3);
        void* scope=nullptr;
        if(napi_open_handle_scope(env,&scope))throw std::runtime_error("callback scope");
        Value value=nullptr;
        int code=0;
        bool ok=!napi_call_function(env,self,fn,0,nullptr,&value)&&integer(env,value,code);
        napi_close_handle_scope(env,scope);
        if(!ok)throw std::runtime_error("callback failed");
        return code;
    }
};
#include "walk.hpp"
#include "learning67.hpp"
Value dense67(Env env,Info info) {
    Value argv[4],self=nullptr;
    size_t argc=4;
    Buffer param,codes,exchange;
    void* opaque=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,&self,&opaque)||argc!=4||
       !param.read(env,argv[0])||param.size<7||param.size>320||
       !codes.read(env,argv[1])||!codes.size||codes.size>76311||
       !exchange.read(env,argv[2])||exchange.size<512)return number(env,-1);
    auto& c=*static_cast<Context*>(opaque);
    if(c.walking)return number(env,-2);
    struct Guard{bool& flag;~Guard(){flag=false;}} guard{c.walking};c.walking=true;
    try{
        Host host{env,argv[3],argv[2],self};
        std::vector<int32_t> cfg(param.data,param.data+param.size);
        std::vector<int32_t> tree(codes.data,codes.data+codes.size),out;
        if(!c.runner)c.runner.reset(new kap::Engine);
        DenseTraining training(c,host,cfg[0]==1?0:cfg[3]);
        kap::Dense67 walk(*c.runner,training,cfg,tree,c.blocks());
        bool done=walk.run([&](int op,int n,const int32_t* e){
            return host.call(op,10,n,e,4*n);
        },out);
        if(!exchange.read(env,argv[2])||exchange.size<out.size())return number(env,-1);
        std::copy(out.begin(),out.end(),exchange.data);
        return number(env,done?1:0);
    }catch(const std::exception& e){napi_throw_error(env,nullptr,e.what());return nullptr;}
    catch(...){napi_throw_error(env,nullptr,"dense67 failed");return nullptr;}
}
// mode 0 = full diagram, 1 = rooted diagram, 2 = rooted pivot,
// 3 = canonical exterior-column word for a catalogue star.
// mode 4 = unrooted pivot (independent verifier). Results for modes
// 0/1/2/4 are labels, vertex orbits and joint cell orbits, in that order.
Value iso66(Env env,Info info){
    size_t argc=3;
    Value argv[3];
    Buffer config,edges,out;
    void *opaque=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&opaque)||argc!=3||
       !config.read(env,argv[0])||config.size!=4||!edges.read(env,argv[1])||
       !out.read(env,argv[2]))return number(env,-1);
    const int n=config.data[0],m=config.data[1],mode=config.data[2],pivot=config.data[3];
    if(n<1||n>128||m<1||m>512||n*m>16384||mode<0||mode>4||
       edges.size%4||edges.size>size_t(2*n*m)||
       ((mode==2||mode==4)&&(pivot<0||pivot>=n*m)))return number(env,-1);
    try{
        const int count=int(edges.size/4),size=n+m+2*count;
        std::vector<uint8_t> taken(n*m);
        int width=1;
        for(int i=0;i<count;++i){
            auto e=edges.data+4*i;
            if(unsigned(e[0])>=unsigned(m)||unsigned(e[1])>=unsigned(m)||
               unsigned(e[2])>=unsigned(n)||unsigned(e[3])>=unsigned(n)||
               e[0]==e[1]||e[2]==e[3]||taken[e[0]*n+e[2]]++||
               taken[e[1]*n+e[3]]++)return number(env,-1);
            if(mode==3&&(e[0]||e[2]!=i||e[1]>width))return number(env,-1);
            width=std::max(width,e[1]+1);
        }
        if(mode==3){
            if(count!=n||out.size<size_t(n))return number(env,-1);
            auto colours=static_cast<Context*>(opaque)->selector66.representative(n,width,edges.data);
            std::copy(colours.begin(),colours.end(),out.data);
            return number(env,n);
        }
        if(out.size<size_t(2*size+n*m))return number(env,-1);
        kap::iso66::Graph g(n,m,edges.data,count,mode==1||mode==2,(mode==2||mode==4)?pivot:-1);
        kap::iso66::Cells cells(n,m);
        g.run(true,&cells);
        std::copy(g.lab.begin(),g.lab.end(),out.data);
        std::copy(g.orbit.begin(),g.orbit.end(),out.data+size);
        for(int i=0;i<n*m;++i)out.data[2*size+i]=cells.find(i);
        return number(env,size);
    }catch(const std::exception& e){napi_throw_error(env,nullptr,e.what());return nullptr;}
}
template<bool useIso> Value walk(Env env,Info info) {
    Value argv[4],self=nullptr;
    size_t argc=4;
    Buffer param,root,exchange;
    void* opaque=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,&self,&opaque)||argc!=4||
       !param.read(env,argv[0])||param.size<7||!root.read(env,argv[1])||
       !exchange.read(env,argv[2])||exchange.size<8195)return number(env,-1);
    auto& c=*static_cast<Context*>(opaque);
    if(c.walking)return number(env,-2);
    struct Guard{bool& flag;~Guard(){flag=false;}} guard{c.walking};
    c.walking=true;
    try{
        int d=param.data[5],s=param.data[6];
        if(d<0||d>8192||s<0||s>8192||param.size!=size_t(7+d+s)||root.size>512)return number(env,-1);
        std::vector<int32_t> conf(param.data,param.data+param.size);
        int n=conf[0],m=conf[1];
        if(n<3||n>128||n>m||m>512||n*m>16384||exchange.size<size_t(2*n*m+3)||(n*m&1)||conf[2]<=0||conf[2]>500000||
           conf[4]<0||conf[4]>n*m/2||root.size!=size_t(4*n)||
           conf[5]!=d||conf[6]!=s||std::max(d,s)>n*m/2-n)return number(env,-1);
        std::vector<int32_t> star(root.data,root.data+4*n);
        std::vector<uint8_t> taken(n*m);
        int seen=0;
        for(int p=0;p<n;p++){
            auto e=star.data()+4*p;
            int j=e[1],q=e[3];
            if(e[0]!=0||e[2]!=p||j<=0||j>=m||j>seen+1||q<0||q>=n||q==p||taken[j*n+q]++)return number(env,-1);
            seen=std::max(seen,j);
        }
        if(!c.runner)c.runner.reset(new kap::Engine);
        if(!c.aliases)c.aliases.reset(new kap::Aliases);
        Host host{env,argv[3],argv[2],self};
        Walk tree(c,host,conf,star,useIso);
        std::vector<int32_t> out;
        bool done=tree.run(out);
        if(!exchange.read(env,argv[2])||exchange.size<out.size())return number(env,-1);
        std::copy(out.begin(),out.end(),exchange.data);
        return number(env,done?1:0);
    }catch(const std::exception& e){
        napi_throw_error(env,nullptr,e.what());return nullptr;
    }catch(...){napi_throw_error(env,nullptr,"native traversal failed");return nullptr;}
}

Value blocks73(Env env,Info info){
    Value argv[7];size_t argc=7;
    int n,m,d,k,mode;
    Buffer edges,out;
    void* context=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&context)||argc!=7||
       !integer(env,argv[0],n)||!integer(env,argv[1],m)||!edges.read(env,argv[2])||
       !integer(env,argv[3],d)||!integer(env,argv[4],k)||!integer(env,argv[5],mode)||
       !out.read(env,argv[6])||out.size<8||mode>2||size_t(d)>edges.size/4)return number(env,-1);
    try{
        kap::Blocks73::Stats stats;
        int code=static_cast<Context*>(context)->blocks().test(n,m,k,edges.data,d,false,mode,stats);
        std::vector<int32_t> v;
        stats.append(v);
        std::copy(v.begin(),v.end(),out.data);
        return number(env,code);
    }catch(...){return number(env,-1);}
}
Value prefix72(Env env,Info info){
    Value argv[6];size_t argc=6;
    int n,m,d,sealed,h;
    Buffer edges;
    void* context=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&context)||argc!=6||
       !integer(env,argv[0],n)||!integer(env,argv[1],m)||!edges.read(env,argv[2])||
       !integer(env,argv[3],d)||!integer(env,argv[4],sealed)||!integer(env,argv[5],h)||
       n<3||m<3||n>32||m>32||d<1||d>n*m/2||size_t(d)>edges.size/4||
       sealed<2||sealed>m||h<1||h>=n)return number(env,-1);
    auto& p=static_cast<Context*>(context)->prefix72;
    try{
        int code=p.check(n,m,edges.data,d,sealed,h);
        auto& solver=static_cast<Context*>(context)->blockState;
        if(!code&&solver&&solver->current&&
           solver->current->genericConflict(n,m,edges.data,d,sealed))code=5;
        return number(env,code);
    }
    catch(...){p=Prefix72{};return number(env,-1);}
}
template<bool probe>
Value classify(Env env,Info info) {
    Value argv[5]; size_t argc=5;
    int n,k,depth;
    Buffer edges,out;
    void* context=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&context) || argc!=5 ||
       !integer(env,argv[0],n) || !integer(env,argv[1],k) ||
       !integer(env,argv[3],depth) || !edges.read(env,argv[2]) ||
       !out.read(env,argv[4]) || size_t(depth)>edges.size/4) return number(env,-1);
    try {
        auto& e=*static_cast<Context*>(context);
        int result=e.classify(n,k,edges.data,depth);
        if(probe && out.size) out.data[0]=0;
        if(result==3) {
            if(out.size<2) return number(env,-1);
            out.data[0]=e.rank; out.data[1]=int(e.R.size());
            size_t i=2;
            for(auto w:e.R) {
                if(i+w.size()>=out.size) return number(env,-1);
                out.data[i++]=w.size();
                std::copy(w.begin(),w.end(),out.data+i);
                i+=w.size();
            }
            if(probe) result=e.access(out.data,i);
        }
        return number(env,result);
    } catch(...) { return number(env,-1); }
}
int solveBouquet(Context& ctx,int n,const kap::Word* words,int count) {
    int code=ctx.classifyBouquet(n,words,count);
    if(code!=3) return code;
    int32_t key[32];
    key[0]=ctx.rank; key[1]=int32_t(ctx.R.size());
    size_t i=2;
    for(auto w:ctx.R) {
        if(i+size_t(w.size())>=32) return ctx.certificate();
        key[i++]=w.size();
        std::copy(w.begin(),w.end(),key+i);
        i+=w.size();
    }
    int hit=ctx.figureMemo.access(key,i,3);
    if(hit!=3) return hit;
    code=ctx.certificate();
    if(code>=0) ctx.figureMemo.access(key,i,code);
    return code;
}
Value figure(Env env,Info info) {
    Value argv[3]; size_t argc=3;
    int n; Buffer a,b;
    void* data=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&data) || argc!=3 ||
       !integer(env,argv[0],n) || !a.read(env,argv[1]) || !b.read(env,argv[2]) ||
       a.size>131072 || b.size>131072) return number(env,-1);
    kap::Word words[]={{a.data,int(a.size)},{b.data,int(b.size)}};
    try { return number(env,solveBouquet(*static_cast<Context*>(data),n,words,2)); }
    catch(...) { return number(env,-1); }
}
Value bouquet(Env env,Info info) {
    Value argv[2]; size_t argc=2;
    int n; Buffer buf;
    void* data=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&data) || argc!=2 ||
       !integer(env,argv[0],n) || !buf.read(env,argv[1]) || !buf.size)
       return number(env,-1);
    const int count=buf.data[0];
    if(count<1 || count>65536) return number(env,-1);
    try {
        kap::Word scratch[16];
        std::unique_ptr<kap::Word[]> more;
        if(count>16) more.reset(new kap::Word[count]);
        auto* words=more?more.get():scratch;
        size_t pos=1;
        for(int i=0;i<count;i++) {
            if(pos>=buf.size) return number(env,-1);
            int len=buf.data[pos++];
            if(len<2 || (len&1) || size_t(len)>buf.size-pos) return number(env,-1);
            words[i]={buf.data+pos,len};
            pos+=len;
        }
        // Permit an unused tail for callers reusing a larger scratch buffer.
        return number(env,solveBouquet(*static_cast<Context*>(data),n,words,count));
    } catch(...) { return number(env,-1); }
}
// A batch only predicts results of deterministic group calls, never writes
// to the memo or invokes host hooks. Slot 0 means "use the ordinary path".
// Nonzero codes refer to direct answers or exact cache hits. Read the
// answers in DFS order to keep budgets, stops and checkpoint paths intact.
Value siblings(Env env,Info info) {
    Value argv[2]; size_t argc=2;
    Buffer edges,buf;
    void* opaque=nullptr;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&opaque) || argc!=2 ||
       !edges.read(env,argv[0]) || !buf.read(env,argv[1]) || buf.size<7) return number(env,0);
    int32_t* b=buf.data;
    const int n=b[0],m=b[1],active=b[2],depth=b[3],u=b[4],p=b[5],len=b[6];
    if(n<1||n>32||m<1||m>512||active<1||active>m||u<0||u>=m||p<0||p>=n||
       depth<0||depth>2048||size_t(depth+1)>edges.size/4||
       len<1||len>n*m||size_t(len)>(buf.size-7)/2) return number(env,0);
    // The exported function can be called with overlapping typed arrays.
    // Avoid clobbering metadata or input edges in that case.
    auto a0=reinterpret_cast<uintptr_t>(edges.data),b0=reinterpret_cast<uintptr_t>(b);
    if(a0<=b0 ? b0-a0<4*edges.size : a0-b0<4*buf.size) return number(env,0);
    auto& ctx=*static_cast<Context*>(opaque);
    int32_t *edge=edges.data+4*depth;
    int32_t *slots=b+7,*codes=slots+len;
    size_t tail=7+2*len;
    edge[0]=u; edge[2]=p;
    const int base=std::max(active,u+1);
    try {
        for(int i=0;i<len;i++){
            codes[i]=0;
            const int slot=slots[i];
            if(slot<0||slot>=n*m)continue;
            const int v=slot/n,q=slot%n;
            if(v<=u || q==p)continue;
            edge[1]=v; edge[3]=q;
            int code=ctx.classify(n,std::max(base,v+1),edges.data,depth+1);
            if(code==3){
                int32_t key[256];
                key[0]=ctx.rank; key[1]=int32_t(ctx.R.size());
                size_t pos=2;
                for(auto w:ctx.R){
                    if(pos+size_t(w.size())>=256){pos=0;break;}
                    key[pos++]=w.size();
                    std::copy(w.begin(),w.end(),key+pos);
                    pos+=w.size();
                }
                if(!pos)continue;
                int hit=ctx.access(key,pos);
                if(hit!=3) codes[i]=hit==0?-2:hit+8;
                else if(tail+pos<=buf.size && tail<=INT32_MAX-3){
                    // The packed relations still need a host lookup. Reuse
                    // them when their turn arrives, without classifying twice.
                    codes[i]=-3-int(tail);
                    std::copy_n(key,pos,b+tail);
                    tail+=pos;
                }
            }else if(code>=0) codes[i]=code?code:-1;
        }
    } catch(...) {return number(env,0);}
    return number(env,len);
}
Value remember(Env env,Info info) {
    Value argv[2]; size_t argc=2;
    Buffer out;
    void* context=nullptr;
    int answer;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&context) || argc!=2 ||
       !integer(env,argv[1],answer) || (answer!=0 && answer!=2 && answer!=4) ||
       !out.read(env,argv[0]) || out.size<2 || out.data[0]<2 || out.data[1]<1)
        return number(env,-1);
    size_t i=2;
    for(int j=0;j<out.data[1];j++) {
        if(i>=out.size || out.data[i]<1 || size_t(out.data[i])>=out.size-i) return number(env,-1);
        i+=size_t(out.data[i])+1;
    }
    try { return number(env,static_cast<Context*>(context)->access(out.data,i,answer)); }
    catch(...) { return number(env,-1); }
}
// Every submitted rule, including one read from a previous session,
// must be proved again from just its packed premises.
Value rule(Env env,Info info){
    Value argv[2];size_t argc=2;void* opaque=nullptr;
    Buffer buf;int install;
    if(napi_get_cb_info(env,info,&argc,argv,nullptr,&opaque)||argc!=2||
       !buf.read(env,argv[0])||!integer(env,argv[1],install)||install>2)return number(env,0);
    auto& ctx=*static_cast<Context*>(opaque);
    if(ctx.walking&&!ctx.pulling)return number(env,0);
    if(install==2){
        kap::PairRule x;
        return number(env,x.decode(buf.data,buf.size)?x.tag():-1);
    }
    try{return number(env,ctx.bans.import(buf.data,buf.size,install!=0));}
    catch(...){return number(env,0);}
}
// V8 workers in this process share one immutable index. Proof caches
// remain local. A zero-length buffer attaches an existing index only.
Value archive(Env env,Info info){
    Value arg;size_t argc=1;void* opaque=nullptr;
    Buffer buf;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&opaque)||argc!=1||!buf.read(env,arg))return number(env,0);
    auto& ctx=*static_cast<Context*>(opaque);
    if(ctx.walking)return number(env,0);
    try{
        static std::atomic<const kap::PairArchive*> current{nullptr};
        const auto* bank=current.load();
        if(!bank){
            if(!buf.size)return number(env,0);
            static const kap::PairArchive shared(reinterpret_cast<const uint8_t*>(buf.data),buf.size*4);
            bank=&shared;
            current.store(bank);
        }
        ctx.bans.attach(bank);
        return number(env,bank->size());
    }catch(...){return number(env,0);}
}
template<bool Deferred> Value teach(Env env,Info info){
    Value arg;size_t argc=1;void* opaque=nullptr;
    Buffer buf;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&opaque)||argc!=1||!buf.read(env,arg))return number(env,-1);
    auto& ctx=*static_cast<Context*>(opaque);
    if(ctx.walking||buf.size>4000000)return number(env,-1);
    try{
        kap::Lemmas next;
        Context::Lesson keep;
        std::vector<std::vector<int32_t>> cold;
        size_t pos=0;int id=0;
        while(pos<buf.size){
            int size=buf.data[pos++];
            if(size<4||size>256||size_t(size)>buf.size-pos||id>=32768)return number(env,-1);
            // The input can be shared. Validate and prove the same private
            // copy that is used as the key. IDs and usage counters are new.
            int32_t src[256];
            std::copy_n(buf.data+pos,size,src);
            if(src[0]<2||src[0]>3||src[1]<1||src[1]>3)return number(env,-1);
            std::string raw(reinterpret_cast<const char*>(src),size*sizeof(int32_t));
            if constexpr(Deferred){
                cold.emplace_back();
                if(auto prior=ctx.lesson.find(raw);prior!=ctx.lesson.end()){
                    next.install(src[0],prior->second,id);
                    next.state.push_back(1);
                    keep.emplace(std::move(raw),prior->second);
                }else{
                    // Build a tentative lookup key only. No entry may
                    // answer until the independent verifier succeeded.
                    int at=2;
                    kap::Lemmas::Key key;
                    bool valid=true;
                    for(int i=0;i<src[1];++i){
                        if(at>=size){valid=false;break;}
                        int n=src[at++];
                        if(n<1||n>size-at||n>(src[0]==2?31:20)){valid=false;break;}
                        for(int j=0;j<n;++j)if(!src[at+j]||src[at+j]<-src[0]||src[at+j]>src[0])valid=false;
                        if(!valid||!kap::EquationCache::extend(key,{src+at,n},src[0])){valid=false;break;}
                        at+=n;
                    }
                    if(valid&&at==size){
                        cold.back().assign(src,src+size);
                        next.install(src[0],key,id);
                        next.state.push_back(0);
                    }
                }
                ++id;pos+=size;continue;
            }
            const auto prior=ctx.lesson.find(raw);
            if(prior!=ctx.lesson.end()){
                next.install(src[0],prior->second,id);
            }else{
                int answer=ctx.reprove(src,size);
                if((answer!=2&&answer!=4)||!next.add(src[0],ctx.proofEngine->R,id)){
                    ++id;pos+=size;continue;
                }
            }
            keep.emplace(std::move(raw),next.entries.back().k);
            ++id;pos+=size;
        }
        if constexpr(Deferred){
            next.verify=[&ctx,items=std::move(cold)](int id,const kap::Lemmas::Key& key){
                const auto& input=items[id];
                int answer=ctx.reprove(input.data(),input.size());
                if(answer!=2&&answer!=4)return false;
                kap::Lemmas::Key verified;
                for(auto w:ctx.proofEngine->R)
                    if(!kap::EquationCache::extend(verified,w,input[0]))return false;
                if(verified.a!=key.a||verified.b!=key.b||verified.c!=key.c)return false;
                ctx.lesson.emplace(std::string(reinterpret_cast<const char*>(input.data()),input.size()*sizeof(int32_t)),key);
                return true;
            };
        }
        ctx.lemmas=std::move(next);ctx.lesson=std::move(keep);
        return number(env,int(ctx.lemmas.entries.size()));
    }catch(...){return number(env,-1);}
}
Value hints(Env env,Info info){
    Value arg;size_t argc=1;void* opaque=nullptr;
    Buffer buf;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&opaque)||argc!=1||!buf.read(env,arg))return number(env,0);
    auto& ctx=*static_cast<Context*>(opaque);
    if(ctx.walking||buf.size!=(1u<<19))return number(env,0);
    try{ctx.hints.assign(buf.data,buf.data+buf.size);return number(env,1);}
    catch(...){return number(env,0);}
}
// Private worker operations. A reduction can only weaken the row
// requirement. Scope zero is a claim for every admissible row count.
Value refine(Env env,Info info){
    Value args[3];size_t argc=3;void* opaque=nullptr;
    Buffer in,out;int op;
    if(napi_get_cb_info(env,info,&argc,args,nullptr,&opaque)||argc!=3||
       !in.read(env,args[0])||!integer(env,args[1],op)||!out.read(env,args[2]))return number(env,-1);
    auto& c=*static_cast<Context*>(opaque);
    if(c.walking)return number(env,-1);
    try{
        kap::PairRule p;
        if(op==4){
            if(in.size!=1||out.size<73||!c.bans.record(in.data[0],p))return number(env,-1);
            return number(env,p.pack(out.data));
        }
        if(op==5){
            if(in.size<1||in.size>18750)return number(env,-1);
            c.bans.hidden.assign(in.data,in.data+in.size);
            return number(env,1);
        }
        if(op==6){
            if(in.size!=1)return number(env,-1);
            c.deferRules=in.data[0]!=0;
            return number(env,1);
        }
        if(op==7){
            if(in.size!=kap::PairRule::extent)return number(env,-1);
            c.reductionShapes.assign(in.data,in.data+in.size);
            return number(env,1);
        }
        if(op==8){
            if(in.size!=(1u<<19))return number(env,-1);
            c.pairHints.assign(in.data,in.data+in.size);
            return number(env,1);
        }
        if(in.size<9||in.size>73)return number(env,-1);
        if(op==1){
            if(out.size<73)return number(env,-1);
            int32_t copy[73];std::copy_n(in.data,in.size,copy);
            const int scope=copy[0];copy[0]=0;
            if(scope<0||scope>512||!p.decode(copy,in.size))return number(env,-1);
            auto proof=[&](kap::PairRule& r){
                int a=c.bans.prove(r,scope==r.rows);
                if(a!=1&&!(a==2&&scope&&scope==r.rows))return false;
                r.allRows=a==2;
                return true;
            };
            // Exhaust the single-deletion neighbourhood on every pass.
            // Retest the original independently, even for an archive hit.
            if(!proof(p))return number(env,0);
            for(;;){
                bool changed=false;
                for(int i=p.count-1;i>=0&&p.count>2;--i){
                    kap::PairRule q;
                    unsigned mask=((1u<<p.count)-1)^(1u<<i);
                    if(q.select(p.edge,mask)&&proof(q)){
                        p=q;changed=true;break;
                    }
                }
                if(!changed)break;
            }
            return number(env,p.pack(out.data));
        }
        if(!p.decode(in.data,in.size))return number(env,-1);
        if(op==2){
            kap::PairRule host;
            if(!host.decode(out.data,out.size))return number(env,-1);
            if(p.allRows&&(!host.allRows||p.rows!=host.rows))return number(env,0);
            if(p.count>=host.count&&!(p.count==host.count&&!p.allRows&&host.allRows))return number(env,0);
            int fuel=INT32_MAX;
            return number(env,p.embeds(host,fuel)?1:0);
        }
        if(op==3){
            // Enumerate the shapes of all proper edge subsets. The filter
            // can only select candidates. Exact embedding is required later.
            unsigned full=(1u<<p.count)-1;
            if(out.size<full)return number(env,-1);
            const auto* shapes=c.reductionShapes.empty()?nullptr:c.reductionShapes.data();
            return number(env,p.tags(out.data,shapes,[&](int t){return c.maybe(t);}));
        }
        return number(env,-1);
    }catch(...){return number(env,-1);}
}
Value reprove(Env env,Info info){
    Value arg;size_t argc=1;void* opaque=nullptr;
    Buffer buf;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&opaque)||argc!=1||!buf.read(env,arg)||buf.size>4096)return number(env,-1);
    try{return number(env,static_cast<Context*>(opaque)->reprove(buf.data,buf.size));}
    catch(...){return number(env,-1);}
}
Value project65(Env env,Info info){
    Value arg; size_t argc=1; Buffer dst;void* ptr=nullptr;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&ptr)||argc!=1||
       !dst.read(env,arg)||dst.size<6)return number(env,-1);
    auto& ctx=*static_cast<Context*>(ptr);
    for(int i=0;i<6;++i)dst.data[i]=int(ctx.projectionStats[i]&0x7fffffffu);
    return number(env,ctx.projectionBudget);
}
Value mining65(Env env,Info info){
    Value arg; size_t argc=1; Buffer dst;void* ptr=nullptr;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&ptr)||argc!=1||
       !dst.read(env,arg)||dst.size<32)return number(env,-1);
    auto& tab=static_cast<Context*>(ptr)->mining;
    for(int i=0;i<32;++i)dst.data[i]=int(tab.stats[i]&0x7fffffffu);
    return number(env,tab.mode);
}
Value reset(Env env,Info info) {
    void* context=nullptr;
    if(napi_get_cb_info(env,info,nullptr,nullptr,nullptr,&context)) return number(env,-1);
    auto& e=*static_cast<Context*>(context);
    if(e.walking)return number(env,-1);
    e.projectionBudget=kap::Families65::configured();
    std::fill_n(e.projectionStats,6,0);
    e.mining=kap::Mining65{};e.deferRules=false;e.hints.clear();e.pairHints.clear();e.reductionShapes.clear();e.bans={};e.lemmas={};e.lesson.clear();
    e.matcher.reset();e.indexes.clear();
    e.figureMemo.clear(); e.small.clear(); e.large.clear(); e.cubicSolved=0; e.orbits={};e.pre={};e.equations={};e.eq3={};
    return number(env,0);
}
Value certificate(Env env,Info info) {
    Value arg; size_t argc=1;
    Buffer out;
    void* context=nullptr;
    if(napi_get_cb_info(env,info,&argc,&arg,nullptr,&context) || argc!=1 ||
       !out.read(env,arg)) return number(env,-1);
    try { return number(env,static_cast<Context*>(context)->certificate(out.data,out.size)); }
    catch(...) { return number(env,-1); }
}
}
EXPORT Value napi_register_module_v1(Env env,Value exports) {
#if defined(_WIN32)
    if(!napi_call_function || !napi_open_handle_scope || !napi_close_handle_scope || !napi_throw_error || !napi_add_env_cleanup_hook || !napi_get_cb_info || !napi_get_typedarray_info || !napi_get_value_double ||
       !napi_create_int32 || !napi_create_function || !napi_set_named_property) return exports;
#endif
    Context* ctx;
    try { ctx=new Context(); } catch(...) { return exports; }
    if(napi_add_env_cleanup_hook(env,cleanup,ctx)) { delete ctx; return exports; }
    Value fn;
    if(napi_set_named_property(env,exports,"cosets72",number(env,1)) ||
       napi_set_named_property(env,exports,"lazy72",number(env,1)) ||
       napi_set_named_property(env,exports,"hierarchy7",number(env,1)) ||
       napi_set_named_property(env,exports,"denseTraining67",number(env,1)) ||
       napi_create_function(env,"index74",7,index74,ctx,&fn) ||
       napi_set_named_property(env,exports,"index74",fn) ||
       napi_create_function(env,"match74",7,match74,ctx,&fn) ||
       napi_set_named_property(env,exports,"match74",fn) ||
       napi_create_function(env,"blocks73",8,blocks73,ctx,&fn) ||
       napi_set_named_property(env,exports,"blocks73",fn) ||
       napi_create_function(env,"prefix72",8,prefix72,ctx,&fn) ||
       napi_set_named_property(env,exports,"prefix72",fn) ||
       napi_create_function(env,"dense67",7,dense67,ctx,&fn) ||
       napi_set_named_property(env,exports,"dense67",fn) ||
       napi_create_function(env,"iso66",5,iso66,ctx,&fn) ||
       napi_set_named_property(env,exports,"iso66",fn) ||
       napi_create_function(env,"walk66",6,walk<true>,ctx,&fn) ||
       napi_set_named_property(env,exports,"walk66",fn) ||
       napi_create_function(env,"walk",4,walk<false>,ctx,&fn) ||
       napi_set_named_property(env,exports,"walk",fn) ||
       napi_create_function(env,"siblings",8,siblings,ctx,&fn) ||
       napi_set_named_property(env,exports,"siblings",fn) ||
       napi_create_function(env,"classify",8,classify<false>,ctx,&fn) ||
       napi_set_named_property(env,exports,"classify",fn) ||
       napi_create_function(env,"figure",6,figure,ctx,&fn) ||
       napi_set_named_property(env,exports,"figure",fn) ||
       napi_create_function(env,"bouquet",7,bouquet,ctx,&fn) ||
       napi_set_named_property(env,exports,"bouquet",fn) ||
       napi_create_function(env,"probe",5,classify<true>,ctx,&fn) ||
       napi_set_named_property(env,exports,"probe",fn) ||
       napi_create_function(env,"remember",8,remember,ctx,&fn) ||
       napi_set_named_property(env,exports,"remember",fn) ||
       napi_create_function(env,"prepareLessons",14,teach<true>,ctx,&fn) ||
       napi_set_named_property(env,exports,"prepareLessons",fn) ||
       napi_create_function(env,"teach",5,teach<false>,ctx,&fn) ||
       napi_set_named_property(env,exports,"teach",fn) ||
       napi_create_function(env,"hints",5,hints,ctx,&fn) ||
       napi_set_named_property(env,exports,"hints",fn) ||
       napi_create_function(env,"refine",6,refine,ctx,&fn) ||
       napi_set_named_property(env,exports,"refine",fn) ||
       napi_create_function(env,"reprove",7,reprove,ctx,&fn) ||
       napi_set_named_property(env,exports,"reprove",fn) ||
       napi_create_function(env,"archive",7,archive,ctx,&fn) ||
       napi_set_named_property(env,exports,"archive",fn) ||
       napi_create_function(env,"rule",4,rule,ctx,&fn) ||
       napi_set_named_property(env,exports,"rule",fn) ||
       napi_create_function(env,"project65",9,project65,ctx,&fn) ||
       napi_set_named_property(env,exports,"project65",fn) ||
       napi_create_function(env,"mining65",8,mining65,ctx,&fn) ||
       napi_set_named_property(env,exports,"mining65",fn) ||
       napi_create_function(env,"reset",5,reset,ctx,&fn) ||
       napi_set_named_property(env,exports,"reset",fn) ||
       napi_create_function(env,"certificate",11,certificate,ctx,&fn) ||
       napi_set_named_property(env,exports,"certificate",fn)) return nullptr;
    return exports;
}
