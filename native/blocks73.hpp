#pragma once
#include "kap_engine.hpp"
#include <algorithm>
#include <memory>
#include <array>
#include "differences.hpp"
#include <chrono>
#include <functional>
namespace kap {
// Re-express a column forest as simple cycles. The common base of
// each cycle has its own normalization. No inequality between
// different cycles is assumed. The marks left by ordinary elimination
// are nonidentity row elements. No change of free basis is used here.
struct Cycles73 {
 Engine g;
 std::unique_ptr<TrialTable<2,32768>> low;
 std::unique_ptr<TrialTable<3,16384>> high;
 bool trial(int c,int lim){
   if(c==3){
    c=g.certificate();
    if(c==0&&g.R.size()<=8&&g.R.size()>=2){
     if(g.rank==2){
       if(!low)low=std::make_unique<TrialTable<2,32768>>();
       return low->quick(g.R,std::min(lim,32768))||low->run(g.R,std::min(lim,32768),true);
     }else if(g.rank==3){
       if(!high)high=std::make_unique<TrialTable<3,16384>>();
       return high->run(g.R,std::min(lim,16384),true);
     }
    }
   }
   return c>0;
 }
 int32_t ed[2048]{},nums[32768];
 Word loops[512];
 int bouquet(int n,int k,const int32_t* input,int d){
   int len=0,r=0;
   int pos[32][32];for(auto& row:pos)std::fill_n(row,32,-1);
   // Each edge closing a forest cycle creates one loop.
   for(int z=0;z<d;z++){
     auto e=input+4*z;
     int a=e[0],b=e[1];
     int que[32],back[32];std::fill_n(back,k,-1);
     int tail=1;que[0]=b;back[b]=b;
     for(int head=0;head<tail&&back[a]<0;head++){
       int i=que[head];
       for(int j=0;j<k;j++)if(back[j]<0&&pos[i][j]>=0){
        que[tail++]=j;back[j]=i;
       }
     }
     if(back[a]<0){pos[a][b]=pos[b][a]=z;continue;}
     int start=len;
     nums[len++]=e[3];nums[len++]=e[2];
     while(a!=b){
      int t=back[a];auto f=input+4*pos[a][t];int dir=f[0]!=a;
      nums[len++]=f[2+dir];nums[len++]=f[3-dir];
      a=t;
     }
     loops[r++]={nums+start,len-start};
   }
   return r?g.classifyBouquet(n,loops,r,true):-1;
 }
 int plan(int n,int k,const int32_t* input,int d,int variants,int lim){
   if(n>32||k>32||d>512)return 0;
   int c=g.classify(n,k,input,d);
   if(trial(c,lim))return 1;
   if(c==0)return 0;
   // Fixed permutations only change proof attempts, never the main DFS.
   int64_t rand=23411281;
   for(int i=1;i<=variants;i++){
     int order[512];
     for(int z=0;z<d;z++){
        order[z]=z;
        rand=rand*48271%2147483647;
        if(i>1)std::swap(order[z],order[rand%(z+1)]);
     }
     for(int z=0;z<d;z++){
       int* target=ed+4*z;
       std::copy_n(input+4*order[z],4,target);
       int zero=(i-1)%n;
       for(int h=2;h<4;h++)target[h]=target[h]==0?zero:target[h]==zero?0:target[h];
     }
     int v=bouquet(n,k,ed,d);
     if(trial(v,i<2?lim:std::min(lim,1024)))return 1+i;
     if(!v)return 0;
   }
   return 0;
 }
};

// An unsuccessful covering proof can still prove incompatibility of
// two individual assignments to the SAME future column. Rows in this
// table refer only to the exact sealed prefix. Unknown entries must
// never be treated as contradictions, so publish only a finished table.
struct LinkSupport73 {
    using U=uint32_t;
    int n,m,k,d,u;
    std::vector<int32_t> prefix;
    int ids[1024]{};
    U single[32]{},partners[32]{};
    std::vector<U> rows;
    LinkSupport73(int n,int m,int k,int d,int u,const int* S,const int32_t* e)
      :n(n),m(m),k(k),d(d),u(u),prefix(e,e+4*d),rows(n*u*u){
        for(int i=0;i<u;i++)ids[S[i]]=i;
    }
    U& at(int x,int q,int b){return rows[(x*n+q)*u+b];}
    U choices(int x,int q,int b)const{return rows[(x*n+q)*u+b];}
    // Called with validated edges ordered from an older to a newer
    // column. Additional internal edges would change the premise.
    bool acceptsLast(const int32_t* e,int h,int forced=-1)const{
        if(h<=d)return true;
        const int* w=e+4*(h-1);
        if(w[0]>=k||w[1]<k)return true;
        int x=ids[w[0]*n+w[2]],q=w[3];
        if(!(single[x]>>q&1))return false;
        if(forced>=0&&!choices(x,q,ids[forced]))return false;
        for(int z=4*d;z<4*(h-1);z+=4)if(e[z+1]==w[1]&&e[z]<k){
            int b=ids[e[z]*n+e[z+2]];
            if(!(choices(x,q,b)>>e[z+3]&1))return false;
        }
        return true;
    }
    bool genericConflict(int a,int b,const int32_t* e,int h,int sealed)const{
        if(a!=n||b!=m||sealed<k||h<=d||e[4*(h-1)]>=k||
           !std::equal(prefix.begin(),prefix.end(),e))return false;
        for(int i=d;i<h;i++)if(e[4*i+1]<k)return false;
        return !acceptsLast(e,h);
    }
    // With no empty column left, a free anchor must be able to join
    // some named column or one of the deferred singleton columns.
    // Unknown rows for deferred columns are allowed independently.
    bool possible(const int32_t* e,int h,int active,uint64_t wait,int forced)const{
        if(!acceptsLast(e,h,forced))return false;
        if(active+__builtin_popcountll(wait)<m)return true;
        U pending=0,free=(1u<<u)-1;
        for(auto y=wait;y;y&=y-1)pending|=1u<<ids[__builtin_ctzll(y)];
        free&=~pending;
        for(int z=4*d;z<4*h;z+=4){
            if(e[z]>=k)return true;
            free&=~(1u<<ids[e[z]*n+e[z+2]]);
        }
        for(;free;free&=free-1){
            int b=__builtin_ctz(free);
            if(partners[b]&pending)continue;
            U v[32];
            std::fill(v+k,v+active,single[b]);
            for(int z=4*d;z<4*h;z+=4){
                int a=ids[e[z]*n+e[z+2]];
                v[e[z+1]]&=choices(a,e[z+3],b);
            }
            if(std::none_of(v+k,v+active,[](U bits){return bits!=0;}))return false;
        }
        return true;
    }
};


// Project a sealed prefix onto all possible future columns. A packet
// is a set of currently odd products paired into one column. The base
// calculation proves only exclusions. Every possible cover, overrun,
// or inconclusive group test leaves the ordinary search available.
struct Cover73 {
   int n,m,k,d,r,u,S[32],e[2048],jumps=0,probes=0,groups=0,clash=0,pairs=0,budget=0,maxSize=0;
   int joins=0,blocked=0;
   int dn=0,dm=0;
   using Clock=std::chrono::steady_clock;
   Clock::time_point deadline;
   bool exhausted(){
     ++probes;
     if(probes<=budget&&((probes&255)||Clock::now()<deadline))return false;
     timeout=true;
     return true;
   }
   bool timeout=false;
   Cycles73 proof;
   std::unique_ptr<Differences> state;
   using U=uint32_t;
   struct Packet{U mask;int len;int8_t q[32];};
   std::vector<Packet> set;
   std::vector<int> by[32];
   int8_t qs[32];
   bool optimal=false;
   // For T in the exterior with |T|=q and a incident core links:
   // e(other exterior) = (n*r-u)/2 + e(T) + a - n*q.
   // Split the core by every possible exchange with T. When the prefix
   // is maximal, e(kept core)+e(T)+links(kept,T) cannot beat it.
   struct Exchange {U keep;int inside;};
   std::vector<Exchange> swaps[33];
   int maximum(int q) const {
     if(q<2)return 0;
     int v=n*q/2;
     if(optimal&&q==k)v=std::min(v,d);
     return v;
   }
   bool part(int q,U mask){
     int links=pop(mask);
     int delta=(n*r-u)/2+links-n*q;
     int lo=std::max(0,-delta);
     int hi=std::min({(n*q-links)/2,maximum(q),maximum(r-q)-delta});
     if(lo>hi||n*q<links)return false;
     if(optimal)for(auto w:swaps[q])
        if(w.inside+lo+pop(w.keep&mask)>d)return false;
     return true;
   }
   bool split(int q,U mask){
      ++joins;
      if(part(q,mask)&&part(r-q,((1u<<u)-1)^mask))return true;
      ++blocked;return false;
   }
   void prepare(){
     for(auto& list:swaps)list.clear();
     if(!optimal||k>10)return;
     // Use only the original core pairs. An alternative pairing
     // inside the retained columns could consume a crossing endpoint.
     U source[32]{};
     for(int j=0;j<u;j++)source[S[j]/n]|=1u<<j;
     for(U keep=0;keep<(1u<<k);++keep){
       int q=k-pop(keep);
       if(q>r)continue;
       U mask=0;int inside=0;
       for(int i=0;i<k;i++)if(keep>>i&1)mask|=source[i];
       for(int j=0;j<4*d;j+=4)
         if((keep>>e[j]&1)&&(keep>>e[j+1]&1))++inside;
       swaps[q].push_back({mask,inside});
     }
   }
   // In a completion, take any still unnamed column containing the
   // pivot. Assign ALL uncovered core products occurring in it. The
   // remaining occurrences of each assigned product have even parity,
   // so there is always a representative of this form. A later equation
   // forcing a missed product only contradicts this representative.
   // Preserve the logical order for deferred singletons as well.
   U denied[32]{}, after[32]{};
   bool canonical(int active){
     for(int col=k;col<active;col++){
       U mask=denied[col];
       for(;mask;mask&=mask-1){
         int x=state->productId(S[__builtin_ctz(mask)]);
         for(int q=0;q<n;q++)if(x==state->productId(n*col+q))return false;
       }
     }
     return true;
   }
   bool validateRemaining(int col,int h,U exterior){
     if(++jumps>budget){timeout=true;return true;}
     // Recompute the parity of the known exterior. Every odd residual
     // product needs a mate. For each unsupported residual reserve a
     // slot in a column that has not been materialised yet.
     int V[1024],num=0;
     int taken[32]{};
     for(int z=4*d;z<4*h;z+=4)if(e[z+1]>=k)taken[e[z+1]]|=1u<<e[z+3];
     for(int i=k;i<col;i++)for(int q=0;q<n;q++)if(!(taken[i]>>q&1)){
        int x=i*n+q;
        int y=0;
        for(;y<num;y++)if(state->productId(V[y])==state->productId(x))break;
        if(y==num)V[num++]=x;else V[y]=V[--num];
     }
     int r=m-col;
     int spare=n*r-pop(exterior);
     if(!num&&!exterior&&r>0&&r<Chains63::minimum(n))return false;
     if(num<=spare)return true;
     bool ok[1024]{};
     for(int i=0;i<num;i++)if(!ok[i]){
        for(int j=0;j<num;j++)if(V[i]%n!=V[j]%n&&V[i]/n!=V[j]/n){
          int* w=e+4*h;
          w[0]=V[i]/n;w[1]=V[j]/n;w[2]=V[i]%n;w[3]=V[j]%n;
          if(exhausted())return true;
          bool possible=!state->check(n,m,col,e,h+1);
          if(possible){
            for(int i=1;i<u;i++)for(int j=0;j<i;j++)
               if(state->productId(S[i])==state->productId(S[j]))possible=false;
            if(possible&&proof.trial(proof.g.classify(n,col,e,h+1),384))possible=false;
          }
          state->rewind(h);
          if(possible){ok[i]=ok[j]=true;break;}
        }
        if(!ok[i]&&--spare<0)return false;
     }
     return true;
   }
   bool add(int h,int col,int a,int q,int mode){
      if(exhausted())return false;
      int* w=e+4*h;
      w[0]=S[a]/n;w[1]=col;w[2]=S[a]%n;w[3]=q;
      if(state->check(n,m,col+1,e,h+1))return false;
      for(int i=1;i<u;i++)for(int j=0;j<i;j++)
         if(state->productId(S[i])==state->productId(S[j])){clash++;return false;}
      if(mode){
        ++groups;
        int code=proof.g.classify(n,col+1,e,h+1);
        if(proof.trial(code,mode))return false;
      }
      return true;
   }
   static int pop(U b){return __builtin_popcount(b);}
   std::shared_ptr<LinkSupport73> support;
   void buildSupport(){
      // No split or maximum-density assumption is used here. Failure
      // must apply even when more anchors join these same two later.
      auto table=std::make_shared<LinkSupport73>(n,m,k,d,u,S,e);
      for(int a=u-1;a>=0;a--){
         for(int q=0;q<n;q++)if(q!=S[a]%n){
            if(add(d,k,a,q,0)){
               table->single[a]|=1u<<q;
               for(int b=a+1;b<u;b++)for(U bits=table->single[b]&~(1u<<q);bits;bits&=bits-1){
                  int t=__builtin_ctz(bits);
                  if(add(d+1,k,b,t,384)){
                     table->at(a,q,b)|=1u<<t;
                     table->at(b,t,a)|=1u<<q;
                     table->partners[a]|=1u<<b;
                     table->partners[b]|=1u<<a;
                  }
                  if(timeout)return;
                  state->rewind(d+1);
               }
            }
            if(timeout)return;
            state->rewind(d);
         }
      }
      support=std::move(table);
   }
   void packet(int next,int h,U mask,U rows){
     if(mask&&split(1,mask)){
       int count=pop(mask);
       maxSize=std::max(maxSize,count);
       if(count==2)pairs++;
       for(U y=mask;y;y&=y-1)by[__builtin_ctz(y)].push_back(set.size());
       Packet p{};p.mask=mask;p.len=count;
       std::copy_n(qs,u,p.q);
       set.push_back(p);
       if(set.size()>=16000){timeout=true;return;}
     }
     for(int a=next;a<u;a++){
       U can=((1u<<n)-1)&~(rows|(1u<<(S[a]%n)));
       if(support){
         can&=support->single[a];
         for(U y=mask;y&&can;y&=y-1){
            int b=__builtin_ctz(y);
            can&=support->choices(b,qs[b],a);
         }
         if(!can)continue;
       }
       if(mask){
         int x=state->productId(S[a]);
         for(int q=0;q<n;q++)if(state->productId(k*n+q)==x){can&=1u<<q;break;}
       }
       for(;can;can&=can-1){
         int q=__builtin_ctz(can);
         if(add(h,k,a,q,mask&&(!support||(mask&(mask-1)))?384:0)){
           qs[a]=q;
           packet(a+1,h+1,mask|(1u<<a),rows|(1u<<q));
         }
         if(timeout)return;
         state->rewind(h);
       }
     }
   }
   bool singles(U left,int active,int h){
      if(!canonical(active))return false;
      if(!validateRemaining(active,h,left)||timeout)return timeout;
      if(!left)return true;
      int x=__builtin_ctz(left);
      denied[active]=after[x];
      for(int pi:by[x])if(set[pi].len==1){
        if(add(h,active,x,set[pi].q[x],0)&&singles(left^(1u<<x),active+1,h+1))return true;
        if(timeout)return true;
        state->rewind(h);
      }
      return false;
   }
   bool cover(U left,int active,int h,int slack,U hold=0){
      if(++jumps>budget){timeout=true;return true;}
      if(!left)return singles(hold,active,h);
      if(!slack||pop(left)>slack*maxSize)return false;
      int best=-1,nopt=1000000;
      int minSize=std::max(1,pop(left)-(slack-1)*maxSize);
      for(U y=left;y;y&=y-1){
         int i=__builtin_ctz(y),count=0;
         for(int pi:by[i]){
           const auto&p=set[pi];
           if((p.mask&~left)||p.len<minSize)continue;
           if(++count>=nopt)break;
         }
         if(count<nopt){best=i;nopt=count;if(!nopt)return false;}
      }
      for(int pi:by[best]){
        const auto&p=set[pi];
        if((p.mask&~left)||p.len<minSize)continue;
        // Minimum branching first. Singletons are one-child blocks
        // whose row choices can be postponed until the other joins.
        U assigned=((1u<<u)-1)^(left^p.mask);
        if(!split(r-slack+1,assigned))continue;
        after[best]=left^p.mask;
        if(p.len==1){if(cover(left^p.mask,active,h,slack-1,hold|p.mask))return true;break;}
        denied[active]=left^p.mask;
        int hit=0;
        for(U y=p.mask;y;y&=y-1){
          int a=__builtin_ctz(y);
          if(!add(h+hit,active,a,p.q[a],hit+1==p.len&&active>k?1024:0))break;
          hit++;
        }
        if(timeout)return true;
        if(hit==p.len&&canonical(active+1)&&cover(left^p.mask,active+1,h+hit,slack-1,hold))return true;
        state->rewind(h);
      }
      return false;
   }
   bool reject(int nr,int nc,int block,const int32_t* input,int depth,int cap,bool best=false,int ms=0){
      n=nr;m=nc;k=block;d=depth;budget=cap;r=m-k;optimal=best;
      joins=blocked=0;
      support.reset();
      deadline=ms?Clock::now()+std::chrono::milliseconds(ms):Clock::time_point::max();
      if(n<3||n>30||m>32||k<2||r<=0||n*k-2*d>31||n*k-2*d<=r||
         d<0||d>n*k/2||n*m%2||n*k-2*d>n*r)return false;
      timeout=false;jumps=probes=clash=groups=maxSize=pairs=0;
      bool hit[1024]{};
      std::copy_n(input,4*d,e);
      for(int z=0;z<4*d;z+=4)hit[n*e[z]+e[z+2]]=hit[n*e[z+1]+e[z+3]]=1;
      u=0;
      for(int j=0;j<k*n;j++)if(!hit[j])S[u++]=j;
      set.clear();
      for(int i=0;i<u;i++)by[i].clear();
      if(dn!=n||dm!=m){
         state=std::make_unique<Differences>(true);
         dn=n;dm=m;
      }
      state->rewind(0);
      if(state->check(n,m,m,e,d))return true;
      prepare();
      if(n*u<=270)buildSupport();
      if(timeout)return false;
      std::fill_n(qs,32,-1);
      packet(0,d,0,0);
      if(timeout)return false;
      for(int i=0;i<u;i++)std::stable_sort(by[i].begin(),by[i].end(),[&](int a,int b){return set[a].len>set[b].len;});
      return !cover((1u<<u)-1,k,d,r);
   }
};

// This auxiliary proof search never changes an ordinal. Only a complete
// contradiction can skip a suffix. A retained hit must match the full
// ordered edge list, dimensions, and maximum-block assumption.
struct Blocks73 {
    struct Stats {
        int calls=0, equations=0, forests=0, covers=0, cuts=0, trials=0, stops=0, visits=0;
        void append(std::vector<int32_t>& v) const {
            v.insert(v.end(),{calls,equations,forests,covers,cuts,trials,stops,visits});
        }
    };
    Cover73 work;
    struct Record {
        std::vector<int32_t> key;
        int reason=0;
        unsigned retry=0;
        std::shared_ptr<LinkSupport73> support;
    };
    std::shared_ptr<LinkSupport73> current;
    std::array<Record,16> memo;
    unsigned slot=0;
    // 0 = cheap group check, 1 = expensive prefix in a running job,
    // 2 = reproducible test without a wall-clock deadline.
    int test(int n,int m,int k,const int32_t* e,int d,bool optimal,int mode,Stats& stats){
        if(mode)current.reset();
        if(n<3||m<3||n>32||m>32||k<2||k>=m||d<1||d>n*k/2||n*m%2)return 0;
        bool used[1024]{};
        for(int i=0;i<4*d;i+=4){
            if(unsigned(e[i])>=unsigned(k)||unsigned(e[i+1])>=unsigned(k)||
               e[i]==e[i+1]||unsigned(e[i+2])>=unsigned(n)||
               unsigned(e[i+3])>=unsigned(n)||e[i+2]==e[i+3])return 0;
            int x=e[i]*n+e[i+2],y=e[i+1]*n+e[i+3];
            if(used[x]||used[y])return 0;
            used[x]=used[y]=true;
        }
        const int residual=n*k-2*d,r=m-k;
        if(!mode){
            ++stats.calls;
            int c=work.proof.plan(n,k,e,d,0,320);
            if(c){++stats.equations;return 1;}
            return 0;
        }
        std::vector<int32_t> key={n,m,k,optimal};
        key.insert(key.end(),e,e+4*d);
        // Retry an interrupted proof only if the ordinary DFS has
        // stayed inside exactly the same core for many more slices.
        // Never repeat this larger attempt for a resident key.
        Record* repeat=nullptr;
        if(mode==1)for(auto& old:memo)if(old.key==key){
            current=old.support;
            if(!old.retry||--old.retry)return old.reason;
            repeat=&old;
            break;
        }
        ++stats.calls;
        int reason=repeat?0:work.proof.plan(n,k,e,d,12,32768);
        unsigned retry=0;
        if(reason==1)++stats.equations;
        if(reason>1){++stats.forests;reason=2;}
        if(!reason&&residual>r&&residual<=31&&residual<=n*r&&n<=30){
            ++stats.visits;
            const int ms=mode==1?(repeat?3200:1600):0;
            bool failed=work.reject(n,m,k,e,d,repeat?200000:60000,optimal,ms);
            if(work.timeout&&!repeat&&work.set.size()<16000)retry=12;
            if(!failed&&work.support)current=work.support;
            stats.trials+=work.probes;
            stats.cuts+=work.blocked;
            if(work.timeout)++stats.stops;
            if(failed&&!work.timeout){++stats.covers;reason=3;}
        }
        if(reason)current.reset();
        if(repeat){repeat->reason=reason;repeat->support=current;}
        else if(mode==1)memo[slot++%memo.size()]={std::move(key),reason,retry,current};
        return reason;
    }
};
}
