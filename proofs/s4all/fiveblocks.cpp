#include "verify_base.hpp"
struct Search: Audit{
 int mode,kmax;int C[8];bool used[8];long cnt[8]{},jobs=0;
 W label[8][36],val[48],tmp[28];int side[8][36],count[8],kind[48],id[48],in[8],weight[8];
 long timed=0;
 void prepare(int j){
    int c=C[j],mask=c^(c<<1)^(c<<2)^(c<<3)^(c<<4);
    count[j]=0;weight[j]=__builtin_popcount(c);
    auto step=[&](int sideval,int n,int left,int v){
        int l=count[j]++;side[j][l]=sideval;
        auto& w=label[j][l];w.n=0;
        for(int p=0;p<left;p++)w.put(1);
        if(v)w.put(v);
        for(int p=0;p<n;p++)w.put(1);
    };
    for(int z=mask;z;z&=z-1)step(0,__builtin_ctz(z),0,0);
    for(int z=c;z;z&=z-1){
        int n=__builtin_ctz(z);
        step(1,n,0,2);
        step(2,n+(mode==0?4:0),mode==0?0:4,-2);
    }
 }
 bool add(int j,int k,int base,int match,int pos){
    if(k){
        B[k].invprod(label[j][pos],val[match]);
        for(int i=0;i<k;++i)if(B[i].equal(B[k]))return false;
    }
    for(int p=0;p<count[j];++p){
        int l=p+base;id[l]=k;kind[l]=side[j][p];val[l].product(label[j][p],B[k]);
    }
    return true;
 }
 void go(int depth,int k,int base,uint64_t U){
    ++calls;++cnt[k];
    if((calls&8191)==0&&timed&&clock()>CLOCKS_PER_SEC*timed){
        cout<<"incomplete "<<jobs<<" "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<endl; exit(2);}
    if(!U){if(k==kmax)opens++;else shorts++;return;}
    int i=__builtin_ctzll(U);
    for(auto z=U;z;z&=z-1){
        int j=__builtin_ctzll(z);
        if((!kind[j]&&kind[i])||(bool(kind[j])==bool(kind[i])&&val[j].n<val[i].n))i=j;
    }
    U^=1ull<<i;
    for(auto z=U;z;z&=z-1){
        int j=__builtin_ctzll(z);
        if(kind[j]==kind[i]||((!kind[j]||!kind[i])&&id[j]==id[i]))continue;
        Word w=tmp[depth].relation(val[i],val[j]);
        if(w.n&&eliminate(w))continue;
        if(w.n)eq.words.push_back(w);
        go(depth+1,k,base,U^(1ull<<j));
        if(w.n)eq.words.pop_back();
    }
    if(k==kmax)return;
    for(int j=1;j<kmax;++j)if(!used[j]&&(j==1||C[j]!=C[j-1]||used[j-1])){
        used[j]=true;
        for(int p=0;p<count[j];p++)if(side[j][p]!=kind[i]){
            if(add(j,k,base,i,p))
                go(depth+1,k+1,base+count[j],U|((((1ull<<count[j])-1)^(1ull<<p))<<base));
        }
        used[j]=false;
    }
 }
 void solve(){
    timed=getenv("SEC")?atoi(getenv("SEC")):0;
    eq.r=r=2;
    while(cin>>mode>>kmax){
        for(int j=0;j<kmax;j++){cin>>C[j];prepare(j);}
        ++jobs;
        add(0,0,0,0,0);go(0,1,count[0],(1ull<<count[0])-1);
        if(opens||shorts){cerr<<"open ";for(int j=0;j<kmax;j++)cerr<<C[j]<<" ";cerr<<endl;return;}
    }
    cout<<jobs<<" "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<" "<<shorts<<" "<<clock()/1.e6<<endl;
 }
};
int main(){
 auto s=make_unique<Search>();
 s->solve();return s->opens||s->shorts;
}
