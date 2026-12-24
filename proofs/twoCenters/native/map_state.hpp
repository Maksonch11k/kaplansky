#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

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
    int bad=0;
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
    void seal(){rank=score(0);}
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

