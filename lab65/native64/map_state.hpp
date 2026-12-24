#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "chains63.hpp"
#include "triples64.hpp"
#include "progressions64.hpp"
#include <array>

namespace kap {
// Same integer score, eligibility and two-sided marked-cell tests as
// engine/state.cjs.  Arrays are column major, including incoming columns.
class MapState {
    using V=std::vector<int>;
    static bool twoPaths(int a,int b){
        return b<8 || (a==4&&b<=15) || (a>=5&&a<=8&&b<=10);
    }
    const int n,m,need,want,hard,hardDual;
    const bool square,dual;
    V other,rows,closedR,closedC,unmarkedR,unmarkedC,inR,inC;
    V links,repeated,duplicate,mutual,links2,incoming2,rowLinks,rowScore,rowDefect,chains,mates;
    int rowRepeated[128]{};
    int bad=0;
    int initialProgression=0;
    static int signature5(int a,int b,int c){
        return (1<<a)|(1<<(5+b))|(1<<c);
    }
    int pair5(int p,int q,int r,int t)const{
        if(q==r)return signature5(p,q,t);
        if(t==p)return signature5(r,t,q);
        return 0;
    }
    void markColumn(int i,int d){
        int base=i*n;
        for(int p=0;p<n;p++){
            int u=base+p;
            if(target[base+target[u]]==p && inR[u]==1){
                if((unmarkedR[p]+=d)==(d>0?m-2:m-3))bad+=d;
            }
        }
    }
    void markRow(int p,int d){
        for(int i=0;i<m;i++){
            int u=i*n+p;
            if(other[other[u]*n+p]==i && inC[u]==1){
                if((unmarkedC[i]+=d)==(d>0?n-2:n-3))bad+=d;
            }
        }
    }
    template<int D> void arrow(int i,int j,int p,int q){
        int u=i*n+p,a=i*n+q,b=j*n+p;
        if constexpr(D<0){
            if(degree[i]==n)markColumn(i,-1);
            if(rows[p]==m)markRow(p,-1);
        }
        chains[i]+=D*(inR[u]+(target[a]>=0));
        if(target[a]==p){closedR[p]+=D;closedR[q]+=D;mutual[i]+=2*D;}
        if(other[b]==i){closedC[i]+=D;closedC[j]+=D;}
        int r=inR[a]+=D,c=links[i*m+j]+=D;
        constexpr int t=D>0?1:0;
        duplicate[i]+=D*(r>t);repeated[i]+=D*(c>t);
        incoming2[i]+=D*(r==t+1);links2[i]+=D*(c==t+1);
        int inc=inC[b]+=D;
        if(dual)rowLinks[p*n+q]+=D;
        if(square){
            int count=rowLinks[p*n+q],diff=other[b]==i?116:0;
            rowRepeated[p]+=D*(count>t);
            if(inc>t)diff+=inc==t+1?5:2;
            if(count>t)diff+=count==t+1?34:28;
            rowScore[p]+=D*diff;
            rowDefect[p]+=D*((inc>t)+inC[u]+(other[b]>=0)-2*(other[b]==i));
        }
        degree[i]+=D;rows[p]+=D;
        target[u]=D>0?q:-1;other[u]=D>0?j:-1;
        if constexpr(D>0){
            if(degree[i]==n)markColumn(i,1);
            if(rows[p]==m)markRow(p,1);
        }
    }
    bool outranks(int i,int p,int a,int bonus)const{
        int freq=inR[a],both=target[a]==p;
        if(score(i)+bonus+(freq==1?(square?5:21):freq>1?2:0)+both*(square?116:8)<=rank)return false;
        if(n&1)return want<=2;
        return duplicate[i]||freq||chains[i]-mutual[i]+inR[i*n+p]+(target[a]>=0)>2*both;
    }
    bool rowOutranks(int p,int i,int j,int b,int bonus)const{
        int freq=inC[b],both=other[b]==i;
        if(rowScore[p]+bonus+(freq==1?5:freq>1?2:0)+both*116<=rank)return false;
        return rowDefect[p]+(freq>0)+inC[i*n+p]+(other[b]>=0)>2*both;
    }
    bool eligible(int i){
        if(!(n&1))return duplicate[i]||chains[i]>mutual[i];
        if(want<=2||duplicate[i]>1)return true;
        for(int leaf=0;leaf<n;leaf++){
            std::fill(mates.begin(),mates.end(),-1);
            bool ok=true;
            for(int p=0;p<n;p++){
                int q=target[i*n+p];
                if(q<0||p==leaf)continue;
                if(q==leaf||(mates[p]>=0&&mates[p]!=q)||(mates[q]>=0&&mates[q]!=p)){ok=false;break;}
                mates[p]=q;mates[q]=p;
            }
            if(ok)return false;
        }
        return true;
    }
    bool regular(int i,int j)const{
        const int k=links[i*m+j];
        if(k>=hard)return true;
        if(k<n-2||(n&1))return false;
        for(int p=0;p<n;p++){
            if(other[j*n+p]==i)continue;
            int len=1,x=p;
            while(other[i*n+x]==j){if(++len>n)return true;x=target[i*n+x];}
            if(len*2!=n)return false;
        }
        return true;
    }
    bool rowBeaten(int p)const{return rowScore[p]>rank&&rowDefect[p]>0;}
    bool beaten(int i){return score(i)>rank&&eligible(i);}
public:
    V target,degree;
    int rank=0;
    MapState(int n,int m):n(n),m(m),need(n==6&&m==10?3:2),want((3*n+m-1)/m),
      hard(n-(twoPaths(n,m)?2:1)),hardDual(m-(twoPaths(m,n)?2:1)),
      square(n==m),dual(twoPaths(m,n)||square),other(n*m,-1),rows(n),closedR(n),closedC(m),
      unmarkedR(n),unmarkedC(m),inR(n*m),inC(n*m),links(m*m),repeated(m),duplicate(m),mutual(m),
      links2(m),incoming2(m),rowLinks(n*n),rowScore(n),rowDefect(n),chains(m),mates(n),
      target(n*m,-1),degree(m){}
    void add(int i,int j,int p,int q){arrow<1>(i,j,p,q);arrow<1>(j,i,q,p);}
    void remove(int i,int j,int p,int q){arrow<-1>(i,j,p,q);arrow<-1>(j,i,q,p);}
    int score(int i)const{
        return square?28*repeated[i]+2*duplicate[i]+58*mutual[i]+6*links2[i]+3*incoming2[i]:
                      14*repeated[i]+2*duplicate[i]+4*mutual[i]+20*links2[i]+19*incoming2[i];
    }
    bool upgrade(int p,int q,int j)const{
        int old=target[p],from=other[p];
        if(p==q||old==q||from==j)return false; // no change or an actual collision
        auto edge=[&](int k){return k>1?(square?28:14):k?34:0;};
        auto freq=[&](int k){return k>1?2:k?(square?5:21):0;};
        int delta=(target[q]==p)-(target[old]==p);
        int gain=edge(links[j])-edge(links[from]-1)
             +freq(inR[q])-freq(inR[old]-1)+delta*(square?116:8);
        if(gain<=0)return false;
        int dup=duplicate[0]+(inR[q]>0)-(inR[old]>1);
        if(n&1)return want<=2||dup>1;
        return dup||mutual[0]+2*delta<n;
    }
    void seal(){
        rank=score(0);
        // Only a shape with exactly one double link supplies a root
        // progression. A simple star has no preferred progression.
        initialProgression=0;
        if(n==5&&m==12&&repeated[0]==1){
            for(int p=0;p<5;++p)for(int r=0;r<p;++r)
                if(other[p]>=0&&other[p]==other[r])
                    initialProgression=pair5(p,target[p],r,target[r]);
        }
    }
    bool fits(int i,int j,int p,int q)const{
        int a=i*n+q,b=j*n+p,k=links[i*m+j];
        if(k+1>=hard||(dual&&rowLinks[p*n+q]+1>=hardDual))return false;
        int bonus=k==1?34:k>1?(square?28:14):0;
        if(outranks(i,p,a,bonus)||outranks(j,q,b,bonus))return false;
        if(square){
            int t=rowLinks[p*n+q],rb=t==1?34:t>1?28:0;
            if(rowOutranks(p,i,j,b,rb)||rowOutranks(q,j,i,a,rb))return false;
        }
        int r=(target[a]==p)+(target[b]==q),s=(other[b]==i)+(other[a]==j);
        if(r+std::max(closedR[p],closedR[q])>m-need ||
           s+std::max(closedC[i],closedC[j])>n-need)return false;
        int x=q;
        while(other[i*n+x]==j){x=target[i*n+x];if(x==p)return false;}
        x=j;
        while(target[x*n+p]==q){x=other[x*n+p];if(x==i)return false;}
        return true;
    }
    // Only the triples containing both endpoints can change on add.
    // With no i-k link their internal size is at most degree[j] <= n.
    // See proofs/quotient/triples. This is a cut, never a choice filter.
    bool manyInThree(int i,int j)const{
        int limit=n==6&&m<=20?6:n==7?(m==10?7:8):0;
        if(!limit)return false;
        int a=links[i*m+j];
        if(degree[i]+degree[j]-a<=limit)return false;
        for(int p=0;p<n;p++){
            int k=other[i*n+p];
            if(k>=0&&k!=j&&a+links[i*m+k]+links[j*m+k]>limit)return true;
        }
        return false;
    }
    // If a smallest offending set of 4 (5) has 10 (13) edges, each
    // vertex has degree >=4 by the bound 6 (9) on its complement.
    // Test only sets containing the newly added edge. See proofs/quotient/four.
    bool manyInBlock(int i,int j,int active)const{
        if(n!=6||m>12||degree[i]<4||degree[j]<4)return false;
        int idx[12],weight[12],size=0;
        for(int k=0;k<active;k++)if(k!=i&&k!=j&&degree[k]>=4){
            idx[size]=k;weight[size++]=links[i*m+k]+links[j*m+k];
        }
        const int a=links[i*m+j];
        for(int u=1;u<size;u++)for(int v=0;v<u;v++){
            const int s=a+weight[u]+weight[v]+links[idx[u]*m+idx[v]];
            if(s>=10)return true;
            if(s<7)continue; // a fifth vertex can contribute at most six
            for(int t=0;t<v;t++)
                if(s+weight[t]+links[idx[u]*m+idx[t]]+links[idx[v]*m+idx[t]]>=13)return true;
        }
        return false;
    }
    bool midpoints(int col)const{
        if(n!=6||(m!=10&&m!=12)||repeated[col]<3)return false;
        int offset=6*col;
        for(int k=0;k<6;k++){
            int j=other[offset+k];
            if(j<0||links[col*m+j]!=3)continue;
            int from[3],to[3],count=0;
            for(int p=0;p<6;p++)if(other[offset+p]==j){
                from[count]=p;to[count++]=target[offset+p];
            }
            if(count==3&&Chains63::twoMidpoints(from,to,[&](int a,int d,int c){
                return target[offset+c]==d&&target[offset+d]==a&&
                       other[offset+c]==other[offset+d];
            }))return true;
        }
        return false;
    }
    bool extendedStar(int col)const{
        if(!((n==6&&(m==10||m==12))||(n==7&&m==10))||repeated[col]<2)return false;
        const int* to=target.data()+n*col;
        const int* leaf=other.data()+n*col;
        auto pair=[&](int a,int b,int c,int d){
            return to[a]==b&&to[c]==d&&leaf[a]==leaf[c];
        };
        auto eq=[&](int a,int b,int c,int d){
            return pair(a,b,c,d)||pair(b,a,d,c);
        };
        for(int a=0;a<n;a++){
            int b=to[a];if(b<0)continue;
            int c=to[b];if(c<0||c==a||leaf[a]!=leaf[b])continue;
            if(Progressions64::test(n,m,a,b,c,eq))return true;
        }
        return false;
    }
    bool forbiddenSix(int col)const{
        if(n!=6||(m!=10&&m!=12))return false;
        // The physical star supplies h,t^-1 h,vh at once. The proof
        // for twelve columns also covers any one t-pair. See proofs/twelve.
        if(midpoints(col))return true;
        if(m!=10)return false;
        if(degree[col]!=6||repeated[col]<2)return false;
        int32_t star[24];
        for(int p=0;p<6;p++){
            int u=6*col+p;
            star[4*p]=col;star[4*p+1]=other[u];
            star[4*p+2]=p;star[4*p+3]=target[u];
        }
        return Triples64::excluded(n,m,star);
    }
    // A word in traversal order. The proof file lists the fifth edge
    // in the opposite direction. Include both orientations and all roots.
    static int pentagonLimit(const int *w){
        static const auto bound=[]{
            std::array<unsigned char,59049> table{};
            constexpr char codes[][11]={"0101010220","0101201021","0101210120"};
            int perm[3]={0,1,2};
            do{
                for(int h=0;h<3;h++)for(int k=0;k<10;k++){
                    int val=0;
                    for(int j=0;j<10;j++){
                        int d=(k%2?(k+10-j)%10:(k+j)%10);
                        val=3*val+perm[codes[h][d>=8?17-d:d]-'0'];
                    }
                    table[val]=std::max<int>(table[val],h==1?36:40);
                }
            }while(std::next_permutation(perm,perm+3));
            return table;
        }();
        int val=0;
        for(int t=0;t<10;t++)val=3*val+w[t];
        return bound[val];
    }
    bool closesPentagon(int i,int j,int p,int q)const{
        if(n!=3||m>40||i==j)return false;
        for(int a=3*j;a<3*j+3;++a){
            int k=other[a];if(k<0||k==i)continue;
            for(int b=3*k;b<3*k+3;++b){
                int l=other[b];if(l<0||l==j||l==i)continue;
                for(int c=3*l;c<3*l+3;++c){
                    int h=other[c];
                    if(h<0||h==i||h==j||h==k||!links[h*m+i])continue;
                    for(int d=3*h;d<3*h+3;++d)if(other[d]==i){
                        const int w[]={p,q,a%3,target[a],b%3,target[b],c%3,target[c],d%3,target[d]};
                        if(m<=pentagonLimit(w))return true;
                    }
                }
            }
        }
        return false;
    }
    // A new edge i--j closes a four-cycle if two different
    // neighbours k,l are already joined. Either insertion order is OK.
    bool closesSquare(int i,int j)const{
        if(n!=3||m>40||i==j)return false;
        for(int p=0;p<3;++p){
            int k=other[3*i+p];
            if(k<0||k==j)continue;
            for(int q=0;q<3;++q){
                int l=other[3*j+q];
                if(l>=0&&l!=i&&k!=l&&links[m*k+l])return true;
            }
        }
        return false;
    }
    // A double edge in 5 x 12 cannot be in a triangle, even if a
    // different pairing of equal products exists. See proofs/noCommon.
    // Test only the three possible positions of the newest edge.
    bool doubleTriangle(int i,int j,bool before)const{
        if(n!=5||m!=12)return false;
        int a=links[i*m+j]+int(before);
        if(a<2&&!repeated[i]&&!repeated[j])return false;
        for(int k=0;k<m;++k){
            int b=links[i*m+k],c=links[j*m+k];
            if(b&&c&&(a>=2||b>=2||c>=2))return true;
        }
        return false;
    }
    // Two links between columns must use just three rows. Three links
    // are impossible (two paths), as are two double links with a common
    // column. See proofs/four and proofs/adjacent. Use only after fits()
    // or on actual edges. All four row labels are in 0..4.
    bool forbiddenFive(int i)const{
        if(n!=5||m!=12||!repeated[i])return false;
        if(repeated[i]>1)return true;
        int seen=-1;
        for(int p=i*5;p<i*5+5;++p){
            int j=other[p];
            if(j<0||links[i*m+j]<2)continue;
            if(seen>=0){
                int code=pair5(p%5,target[p],seen%5,target[seen]);
                return !code||(initialProgression&&code!=initialProgression);
            }
            seen=p;
        }
        return false;
    }
    bool newDoubleFive(int i,int j,int p,int q)const{
        if(n!=5||m!=12||!links[i*m+j])return false;
        if(repeated[i]||repeated[j])return true;
        for(int x=5*i;x<5*i+5;++x)if(other[x]==j){
            int code=pair5(p,q,x%5,target[x]);
            return !code||(initialProgression&&code!=initialProgression);
        }
        return false;
    }
    // More restrictive than fits(). Never used to assign a cursor digit.
    bool triangleProof=false;
    bool prospect(int i,int j,int p,int q)const{
        return fits(i,j,p,q)&&(!triangleProof||(!newDoubleFive(i,j,p,q)&&!doubleTriangle(i,j,true)));
    }
    // A full line on an even square has n neighbours counted with
    // multiplicity and only n-1 possible destinations. If no repetition
    // has been counted yet, the first one contributes at least 34.
    // These are precisely the irreversible defects used by excluded().
    // Keep this separate from fits() and excluded() for v4 ordinals.
    // At (i,p), the incoming column arrows and the incoming row
    // arrows both witness intersections of a_p^-1 A and B b_i^-1.
    // The target cell itself contributes the identity. If the smaller
    // set is contained and the difference has size <=1, the trace of
    // every 2-power gives a contradiction. See proofs/TRACE64_RU.md.
    bool traceBound(int i,int p)const{
        if(m>n+1||n>m+1)return false;
        int a=n*i+p;
        return std::max(inR[a],inC[a])>=std::min(n,m)-1;
    }
    bool squareBound(int i,int p)const{
        if(!square||n<4||(n&1))return false;
        return (!repeated[i]&&(duplicate[i]||chains[i]>mutual[i])&&score(i)+34>rank)||
               (!rowRepeated[p]&&rowDefect[p]>0&&rowScore[p]+34>rank);
    }
    bool excluded(int i,int j,int p,int q){
        if(bad)return true;
        if(i<0){
            if(square)for(int z=0;z<n;z++)if(rowBeaten(z))return true;
            if(dual)for(int d:rowLinks)if(d>=hardDual)return true;
            for(int r:closedR)if(r>m-need)return true;
            for(int s:closedC)if(s>n-need)return true;
            for(int k=1;k<m;k++)if(beaten(k)||regular(0,k))return true;
            return false;
        }
        return (links[i*m+j]>=n-2&&regular(i,j))||
               (square&&(rowBeaten(p)||rowBeaten(q)))||beaten(i)||beaten(j);
    }
};
}

