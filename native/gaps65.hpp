#pragma once
#include <algorithm>
#include <cstdint>
#include <array>
#include "kap_engine.hpp"
namespace kap {
struct Gaps65{
  using U=uint64_t;
  struct Rule{int n,m,k,comm,area;const char* a[7];const char* b[15];};
  inline static constexpr Rule table[]={
    #include "gaps65_data.hpp"
  };
  struct Text{
    int len=0;int32_t p[128];
    bool put(int x){
      if(len&&p[len-1]==-x){--len;return true;}
      if(len==128)return false;
      p[len++]=x;return true;
    }
    bool append(Word v,bool inv=false){
      if(inv){for(int i=v.n;i;)if(!put(-v[--i]))return false;}
      else for(int i=0;i<v.n;++i)if(!put(v[i]))return false;
      return true;
    }
    Word view()const{return {p,len};}
    bool eq(Word v)const{return len==v.n&&std::equal(p,p+len,v.p);}
    U code()const{
      if(len>31)return 0;
      U x=1;
      for(int i=0;i<len;++i){
        if(p[i]<-2||p[i]>2||p[i]==0)return 0;
        x=4*x+2*(std::abs(p[i])-1)+(p[i]<0);
      }
      return x;
    }
  };
  struct Pending{
    U want[15];
    unsigned mask[16];
  };
  Pending cand[24];
  int active=0,width=0;
  static bool make(Text& v,const char* s,const Text* frame){
    for(;*s;++s){
      const bool inv=*s<'a';
      if(!v.append(frame[*s-(inv?'A':'a')].view(),inv))return false;
    }
    return true;
  }
  static int area(const Word *w,int n,int* x,int* y){
    for(int i=0;i<n;++i){
      if(w[i].n<0||w[i].n>24)return -1;
      x[i]=y[i]=0;
      for(int z:w[i]){
        if(z==1||z==-1)x[i]+=z;
        else if(z==2||z==-2)y[i]+=z/2;
        else return -1;
      }
    }
    int64_t s=0;
    for(int i=0;i<n;++i)for(int j=0;j<i;++j)for(int k=0;k<j;++k){
      int a=(x[i]-x[k])*(y[j]-y[k])-(y[i]-y[k])*(x[j]-x[k]);
      s+=int64_t(a)*a;
    }
    return s>INT32_MAX?-1:int(s);
  }
  bool match(const Rule& r,const Word* A,const Word* B,int k,int i,const Text* frame){
    unsigned taken=0;
    for(int j=0;j<r.n;++j){
      Text w;
      if(!w.append(A[i])||!make(w,r.a[j],frame))return false;
      int h=0;
      while(h<r.n&&((taken>>h&1)||!w.eq(A[h])))++h;
      if(h==r.n)return false;
      taken|=1u<<h;
    }
    Text W[15];
    for(int j=0;j<r.k;++j){
      if(!make(W[j],r.b[j],frame))return false;
      for(int h=0;h<j;++h)if(W[j].eq(W[h].view()))return false;
    }
    for(int d=0;d<k;++d){
      U missing[15];int count=0;bool valid=true;
      for(int j=0;j<r.k;++j){
        Text w;
        if(!w.append(W[j].view())||!w.append(B[d])){valid=false;break;}
        int h=0;while(h<k&&!w.eq(B[h]))++h;
        if(h==k){
          const U code=w.code();
          if(!code||k+count>=width){valid=false;break;}
          missing[count++]=code;
        }
      }
      if(!valid)continue;
      if(count==0)return true;
      if(active<24){
        auto &slot=cand[active++];
        std::copy(missing,missing+count,slot.want);
        slot.mask[k]=(1u<<count)-1;
      }
    }
    return false;
  }
  bool prepare(const Word* A,int n,const Word* B,int k,int m){
    active=0;width=m;
    if((n!=6&&n!=7)||m>15||k<1||k>m)return false;
    int x[7],y[7];
    int sig=area(A,n,x,y);
    if(sig<=0)return false;
    for(int j=0;j<k;++j)if(B[j].n<0||B[j].n>96)return false;
    for(const auto& r:table){
      if(r.n!=n||r.m!=m||(!r.comm&&sig!=r.area))continue;
      for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(i!=j)
      for(int q=0;q<n;++q)if(q!=i&&q!=j){
        int u=x[j]-x[i],v=y[j]-y[i];
        if(std::abs(u*(y[q]-y[i])-v*(x[q]-x[i]))!=1)continue;
        Text frame[3];
        if(!frame[0].append(A[i],true)||!frame[0].append(A[j])||
           !frame[1].append(A[i],true)||!frame[1].append(A[q]))continue;
        if(!r.comm){
          if(match(r,A,B,k,i,frame))return true;
        }else for(int h=0;h<n;++h)if(h!=i&&h!=q&&h!=j&&u*(y[h]-y[i])==v*(x[h]-x[i])){
          frame[2].len=0;
          if(!frame[2].append(A[i],true)||!frame[2].append(A[h]))continue;
          Text l,z;
          if(make(l,"ac",frame)&&make(z,"ca",frame)&&l.eq(z.view())&&match(r,A,B,k,i,frame))return true;
        }
      }
    }
    return false;
  }
  // DFS only. k old columns, B[k] is the new column, in Residue64::W::code format.
  bool advance(int k,U code){
    for(int i=0;i<active;++i){
      auto &p=cand[i];unsigned a=p.mask[k];
      if(!a){p.mask[k+1]=0;continue;}
      if(code)for(unsigned b=a;b;b&=b-1){
        int j=__builtin_ctz(b);
        if(code==p.want[j]){a^=1u<<j;break;}
      }
      if(!a)return true;
      p.mask[k+1]=unsigned(__builtin_popcount(a))>unsigned(width-k-1)?0:a;
    }
    return false;
  }
};
}
