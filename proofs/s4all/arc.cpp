#include "verify_base.hpp"
struct Search: Audit{
 int mode,kmax;int C[10];bool used[10];long cnt[10]{},jobs=0;
 W label[10][36],val[48],tmp[28];int side[10][36],count[10],kind[48],id[48],in[10],weight[10];
 long timed=0;
 void prepare(int j){
    int c=C[j],mask=c^(c<<1)^(c<<2)^(c<<3);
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
        step(1,n,3,-2);
        step(2,n,0,2);
    }
 }
 bool add(int j,int k,int base,int match,int pos){
    if(k>=3){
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

    while(cin>>kmax){
        int base=0;
        for(int j=0;j<kmax;j++){cin>>C[j];prepare(j);if(j<3)base+=count[j];}
        used[1]=used[2]=true;
        for(unsigned p=C[0]&(C[0]>>1);p;p&=p-1)
        for(unsigned q=C[1]&(C[1]>>1);q;q&=q-1)
        for(unsigned l=C[2];l;l&=l-1){
            auto set=[&](int j,int a,int g){
                B[j].n=0;
                for(int t=0;t<a;++t)B[j].put(-1);
                if(g)B[j].put(g);
            };
            ++jobs;
            set(0,__builtin_ctz(p),0);
            set(1,__builtin_ctz(q)+1,-2);
            set(2,__builtin_ctz(l)+1,2);
            add(0,0,0,0,0);
            add(1,1,count[0],0,0);
            add(2,2,count[0]+count[1],0,0);
            uint64_t U=(1ull<<base)-1;
            for(int i=0;i<base;++i)if((U>>i)&1){
                for(int j=0;j<i;++j)if((U>>j&1)&&val[i].equal(val[j])){
                    U^=(1ull<<i)|(1ull<<j);break;
                }
            }
            go(0,3,base,U);
            if(opens||shorts){cerr<<"open ";for(int j=0;j<kmax;j++)cerr<<C[j]<<" ";cerr<<endl;return;}
        }
    }
    cout<<jobs<<" "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<" "<<shorts<<" "<<clock()/1.e6<<endl;
 }
};
int main(){
 auto s=make_unique<Search>();
 s->solve();return s->opens||s->shorts;
}
