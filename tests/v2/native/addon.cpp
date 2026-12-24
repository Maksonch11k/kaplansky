#include "kap_engine.hpp"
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
    e.small.clear(); e.large.clear();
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
    if(!napi_add_env_cleanup_hook || !napi_get_cb_info || !napi_get_typedarray_info || !napi_get_value_double ||
       !napi_create_int32 || !napi_create_function || !napi_set_named_property) return exports;
#endif
    Context* ctx;
    try { ctx=new Context(); } catch(...) { return exports; }
    if(napi_add_env_cleanup_hook(env,cleanup,ctx)) { delete ctx; return exports; }
    Value fn;
    if(napi_create_function(env,"classify",8,classify<false>,ctx,&fn) ||
       napi_set_named_property(env,exports,"classify",fn) ||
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
