#pragma once
struct Shear {
  struct Cycle {
    int s[8],e[8],n=0;
    bool load(Word w){
        int init=0;
        for(int x:w){
            if(x==1||x==-1){
                if(n)e[n-1]+=x;else init+=x;
            }else{
                if((x!=2&&x!=-2)||n==8)return false;
                s[n]=x/2;e[n++]=0;
            }
        }
        if(!n)return false;
        e[n-1]+=init;return true;
    }
    void balance(int& p,int& q)const{
        int prev=s[n-1];
        for(int i=0;i<n;++i){
            if(prev==s[i]){p+=prev*e[i?i-1:n-1];q++;}
            prev=s[i];
        }
    }
    U code(int b,int u,int v)const{
        U forward=0,reverse=0;
        for(int i=0;i<n;i++){
            int next=s[i+1<n?i+1:0];
            int x=e[i]-(s[i]==next?b*s[i]:0);
            x*=v;
            if(x< -31||x>31)return 0;
            forward=(forward<<7)|(unsigned(s[i]*u<0)<<6)|(x+31);
            reverse|=(U(unsigned(next*u>0)<<6)|U(31-x))<<(7*i);
        }
        int k=7*n-7;
        U best=std::min(forward,reverse);
        for(int i=1;i<n;i++){
            forward=(forward>>7)|((forward&127)<<k);
            reverse=(reverse>>7)|((reverse&127)<<k);
            best=std::min(best,std::min(forward,reverse));
        }
        return best|(U(1)<<(k+7));
    }
  };
  struct Pair {
    U x=0,y=0;
    bool prepare(Word a,Word b){
        Cycle A,B;
        if(!A.load(a)||!B.load(b))return false;
        int p=0,q=0;
        A.balance(p,q);B.balance(p,q);
        int d=q?(p>=0?(p+q/2)/q:-((-p+q/2)/q)):0;
        for(int i:{1,-1})for(int j:{1,-1}){
            U c=A.code(d,i,j),e=B.code(d,i,j);
            if(!c||!e)return false;
            if(c>e)std::swap(c,e);
            if(!x||std::tie(c,e)<std::tie(x,y)){x=c;y=e;}
        }
        return true;
    }
    U slot()const{return (x*0x9e3779b97f4a7c15ull+y*0x94d049bb133111ebull)>>44;}
  };
  Pair table[1<<20]{};
  long probes=0,found=0;
  bool known(Pair k){
     auto z=table[k.slot()];
     ++probes;
     if(z.x==k.x&&z.y==k.y){++found;return true;}
     return false;
  }
  void save(Pair k){table[k.slot()]=k;}
};
