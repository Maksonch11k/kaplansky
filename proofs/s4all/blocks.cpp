#include "verify_base.hpp"
#ifdef NDEBUG
#error "Assertions required"
#endif
struct Search: Audit{
 int rem[4],rmax;
 int F[80],kind[8];bool right[80];
 W label[80],value[80],tmp[32];
 long levels[9]{};
 // Five possible exponents in all but the last profile; allow 0..5.
 int append(int k,int z,const W& numer,int pos){
    int base=10*k,j=base;
    kind[k]=z;
    int c[]={1,3,5,7};
    for(int side=0;side<2;++side){
        unsigned mask=0;
        for(int p=0;p<3;++p)if((c[z]>>p)&1)mask^=(side?9:15)<<p;
        for(;mask;mask&=mask-1){
            auto& w=label[j];w.n=0;
            right[j]=side;
            if(side)w.put(2);
            F[j]=__builtin_ctz(mask);
            for(int i=0;i<F[j];++i)w.put(1);
            ++j;
        }
    }
    assert(j<=base+10);
    if(k>0&&pos>=0){
        B[k].invprod(label[base+pos],numer);
        for(int i=0;i<k;++i)if(B[i].equal(B[k]))return -1;
    }
    for(int i=base;i<j;++i)value[i].product(label[i],B[k]);
    return j-base;
 }
 void go(int k,Mask m,int depth){
    ++calls;++levels[k];
    if((calls&8191)==0&&getenv("SEC")&&clock()>CLOCKS_PER_SEC*atof(getenv("SEC"))){
        cout<<"incomplete "<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<endl; exit(2);}
    if(!m){if(k==rmax)opens++;else shorts++;return;}
    int i=low(m);
    for(Mask l=m;l;l&=l-1){int q=low(l);if(value[q].n<value[i].n)i=q;}
    m^=Mask(1)<<i;
    for(Mask l=m;l;l&=l-1){
        int j=low(l);if(right[i]==right[j]||i/10==j/10)continue;
        Word w=tmp[depth].relation(value[i],value[j]);
        if(w.n&&eliminate(w))continue;
        if(w.n)eq.words.push_back(w);
        go(k,m^(Mask(1)<<j),depth+1);
        if(w.n)eq.words.pop_back();
    }
    if(k==rmax)return;
    for(int z=0;z<4;++z)if(rem[z]){
        int count=append(k,z,value[i],-1);
        for(int j=0;j<count;++j)if(right[10*k+j]!=right[i]){
            if(append(k,z,value[i],j)<0)continue;
            --rem[z];go(k+1,m|((((Mask(1)<<count)-1)^(Mask(1)<<j))<<(10*k)),depth+1);++rem[z];
        }
    }
 }
 void solve(int a,int b,int c,int d){
    r=eq.r=2;rmax=a+b+c+d;rem[0]=a;rem[1]=b;rem[2]=c;rem[3]=d;
    int root=d?3:c?2:1;
    --rem[root];int count=append(0,root,B[0],-1);
    go(1,(Mask(1)<<count)-1,0);
    for(auto x:levels)cout<<x<<" ";
    cout<<calls<<" "<<trials<<" "<<hits<<" "<<opens<<" "<<shorts<<" "<<clock()/1.e6<<endl;
 }
};
int main(){
 static_assert(sizeof(Mask)==16);
 auto s=make_unique<Search>();
 int a,b,c,d;cin>>a>>b>>c>>d;
 s->solve(a,b,c,d);
 return s->opens!=0||s->shorts!=0;
}
