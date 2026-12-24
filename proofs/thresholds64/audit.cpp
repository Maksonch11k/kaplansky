#include "extension.hpp"
#include <vector>
#include <cassert>
#include <iostream>
using namespace small_support;
using U=__uint128_t;
inline U mul(Mask x,Mask y){
    U r=0;
    for(int j=0;j<64;j++)if((y>>j)&1)r^=U(x)<<j;
    return r;
}
int main(){
    int running=1000000;
    for(int n=1;n<=512;n++){
        running=std::min(running,min_exact(n));
        assert(min_under(n)==running);
        int first=1000000;
        for(int m=1;m<=512;m++){
            bool ruledout=(m*n)%2||m<3||n<3||(std::min(n,m)==3&&std::max(n,m)<=36)
              ||(std::min(n,m)==4&&std::max(n,m)<=15)||n+m<16;
            if(!ruledout)first=std::min(first,m);
            if(m<min_exact(n))assert(ruledout);
        }
        assert(first==min_exact(n));
    }
    int tested=0;
    for(Mask p=1;p<1024;p+=2)for(Mask q=1;q<1024;q+=2){
        Mask d=small_support::gcd(p,q);
        Mask r=p,s=q,a=divrem(r,d),b=divrem(s,d);
        assert(!r&&!s&&mul(d,a)==p&&mul(d,b)==q&&small_support::gcd(a,b)==1);
        for(int j=1;j<=10;j++){
           Mask c=1+(Mask(1)<<j);
           assert(size(mul(c,a))+size(mul(c,b))==2*(size(a)+size(b)-size(a&(a>>j))-size(b&(b>>j))));
        }
        ++tested;
    }
    std::cout<<"checked masks "<<tested<<"\n";
    int cases=0;
    int A[100]{},B[100]{};
    for(int low=3;low<=16;low++)for(int mid=0;mid<=10;mid++)for(int high=3;high<=16;high++){
        int n=low+mid+high;
        for(int j=0;j<n;j++)A[j]=j<low?0:j<low+mid?1:2;
        bool even=(low|high|mid)&1;
        for(int single=0;single<=1;single++){
            int u=single?std::max({min_exact(low),mid?min_exact(mid):0,min_exact(high)}):min_exact(low);
            int v=single?0:min_exact(high);
            if(u>80)continue;
            for(int middle=0;middle<=3;middle++){
                if(single&&middle)continue;
                int a=u+(u&even),b=v+(v&even),c=middle+(middle&even);
                int m=a+b+c;
                if(single&&(low<min_exact(m)||high<min_exact(m)||(mid&&mid<min_exact(m))))continue;
                for(int l=0;l<=a;l+=std::max(1,a/3))for(int h=0;h<=b;h+=std::max(1,b/3)){
                    int k=l+c+h;
                    if(!k)continue;
                    for(int j=0;j<k;j++)B[j]=j<l?0:j<l+c?1:2;
                    assert(!reject_grading(A,n,B,k,m));++cases;
                }
            }
        }
    }
    std::cout<<"abstract compatible grade samples "<<cases<<"\n";
}
