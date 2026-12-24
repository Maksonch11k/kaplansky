#include "kap_engine.hpp"
#include "filters.hpp"
#include "aliases.hpp"
#include "map_state.hpp"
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
struct Context:kap::Engine {
    std::unique_ptr<kap::Engine> runner;
    std::unique_ptr<kap::Aliases> aliases;
    kap::FilterCache filters;
    bool walking=false;
    Memo<8192,32> figureMemo;
    Memo<32768,32> small;
    Memo<4096,256> large;
    int access(const int32_t* p,size_t n,int answer=3) {
        return n<=32 ? small.access(p,n,answer) : large.access(p,n,answer);
    }
};
void cleanup(void* p) { delete static_cast<Context*>(p); }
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
Value walk(Env env,Info info) {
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
        if(d<0||d>2048||s<0||s>2048||param.size!=size_t(7+d+s)||root.size>256)return number(env,-1);
        std::vector<int32_t> conf(param.data,param.data+param.size);
        int n=conf[0],m=conf[1];
        if(n<3||n>64||n>m||m>512||n*m>4096||(n*m&1)||conf[2]<=0||conf[2]>500000||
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
        Walk tree(c,host,conf,star);
        std::vector<int32_t> out;
        bool done=tree.run(out);
        if(!exchange.read(env,argv[2])||exchange.size<out.size())return number(env,-1);
        std::copy(out.begin(),out.end(),exchange.data);
        return number(env,done?1:0);
    }catch(const std::exception& e){
        napi_throw_error(env,nullptr,e.what());return nullptr;
    }catch(...){napi_throw_error(env,nullptr,"native traversal failed");return nullptr;}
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
Value reset(Env env,Info info) {
    void* context=nullptr;
    if(napi_get_cb_info(env,info,nullptr,nullptr,nullptr,&context)) return number(env,-1);
    auto& e=*static_cast<Context*>(context);
    e.figureMemo.clear(); e.small.clear(); e.large.clear();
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
    if(napi_create_function(env,"walk",4,walk,ctx,&fn) ||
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
       napi_create_function(env,"reset",5,reset,ctx,&fn) ||
       napi_set_named_property(env,exports,"reset",fn) ||
       napi_create_function(env,"certificate",11,certificate,ctx,&fn) ||
       napi_set_named_property(env,exports,"certificate",fn)) return nullptr;
    return exports;
}
