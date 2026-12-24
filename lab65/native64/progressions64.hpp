#pragma once
// Each comparison here is equality of group elements. No probabilistic
// fingerprints, star numbers, or assumptions about the column ordering.
// For the proofs see proofs/triples64 and proofs/batch6.
namespace kap {
struct Progressions64 {
    // Given a,b,c,d with a^-1 b = b^-1 c and a^-1 d = d^-1 c.
    // After translation they are 1,t,t^2,v with t^2=v^2.
    // eq(i,j,k,l) certifies A[i]^-1 A[j] = A[k]^-1 A[l].
    template<class Equal>
    static bool klein(int n,int m,int a,int b,int c,int d,Equal eq){
        if(!((n==6&&(m==10||m==12))||(n==7&&m==10)))return false;
        int x[]={a,b,c,d,-1,-1};
        unsigned core=(1u<<a)|(1u<<b)|(1u<<c)|(1u<<d);
        if(__builtin_popcount(core)!=4)return false;
        // A right translate of two different rows in the square.
        // EXTERNAL_RU, EXTERNAL12_RU.
        if(n==6){
            unsigned rest=63u^core;
            int p=__builtin_ctz(rest),q=__builtin_ctz(rest&(rest-1));
            for(int i=0;i<4;i++)for(int j=0;j<4;j++)if(i!=j&&eq(x[i],p,x[j],q))return true;
        }
        // FIVE_RU, FOURTH_RU and p5, SEVEN_RU. For seven rows the
        // second extension can use the first as its starting point.
        auto step=[&](int i,int j){
            return eq(i,j,a,b)||eq(i,j,a,d)||eq(j,i,a,b)||eq(j,i,a,d);
        };
        int size=4;
        for(int i=0;i<size;i++)for(int j=0;j<n;j++)
            if(!(core>>j&1)&&step(x[i],j)){
                x[size++]=j;core|=1u<<j;
                if(size==n-1)return true;
            }
        return false;
    }
    template<class Equal>
    static bool test(int n,int m,int a,int b,int c,Equal eq){
        if(!((n==6&&(m==10||m==12))||(n==7&&m==10)))return false;
        unsigned core=(1u<<a)|(1u<<b)|(1u<<c);
        if(__builtin_popcount(core)!=3)return false;
        unsigned rest=((1u<<n)-1)^core;
        for(unsigned f=rest;f;f&=f-1){
            int d=__builtin_ctz(f);
            if(eq(a,d,d,c)&&klein(n,m,a,b,c,d,eq))return true;
            if(n!=6||m!=10)continue;
            // See batch6/UNRESTRICTED_RU. d represents t, with a=1
            // in the first form and b=1 in the second.
            for(unsigned g=rest^(1u<<d);g;g&=g-1){
                int e=__builtin_ctz(g);
                int h=__builtin_ctz(rest^(1u<<d)^(1u<<e));
                // 706: (a,b,c)=(1,s,s^2), e=s^-1 t, h=t^-1.
                if(eq(a,e,b,d)&&eq(h,a,a,d))return true;
                // 1196: (a,b,c)=(s^-1,1,s), e=s^-1 t, h=t s^-1.
                if(eq(b,e,c,d)&&eq(h,d,b,c))return true;
            }
        }
        return false;
    }
};
}
