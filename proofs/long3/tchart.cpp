#include <bits/stdc++.h>
using namespace std;
using W=vector<int>;
int inv(int a){return a^1;}
W reverseW(W a){reverse(a.begin(),a.end());for(auto& u:a)u=inv(u);return a;}
W reduced(W a){
    W w;
    for(int u:a){if(w.size()&&w.back()==inv(u))w.pop_back();else w.push_back(u);}
    while(w.size()>1&&w.front()==inv(w.back()))w.pop_back(),w.erase(w.begin());
    for(int d=1;d<w.size();d++)if(!(w.size()%d)){
        bool repeat=true;
        for(int i=d;i<w.size();i++)repeat&=w[i]==w[i%d];
        if(repeat){w.resize(d);break;}
    }
    return w;
}
#ifndef WIDTH
#define WIDTH 4
#endif
struct Chart{
    int tab[220][WIDTH],p[220],n,base;
    bool bad;
    int get(int i){return p[i]==i?i:p[i]=get(p[i]);}
    void merge(int i,int j){
        i=get(i);j=get(j);
        if(i==j||bad)return;
        if(i>j)swap(i,j);
        if(j<base){bad=true;return;}
        p[j]=i;
        for(int a=0;a<WIDTH;a++)if(tab[j][a]>=0){
            i=get(i);
            if(tab[i][a]<0)tab[i][a]=tab[j][a];
            else merge(tab[i][a],tab[j][a]);
        }
    }
    void link(int i,int a,int j){
        i=get(i);j=get(j);
        if(tab[i][a]<0)tab[i][a]=j;
        else merge(tab[i][a],j);
        i=get(i);j=get(j);a^=1;
        if(tab[j][a]<0)tab[j][a]=i;
        else merge(tab[j][a],i);
    }
    void init(int b){
        base=n=b;bad=false;memset(tab,-1,sizeof tab);iota(p,p+220,0);
    }
    bool relations(vector<W>&R){
        W words[220];vector<int>Q={0};
        bool have[220]={true};
        for(int i=0;i<Q.size();i++)for(int a=0;a<4;a++){
            int u=Q[i],v=tab[u][a];
            if(v<0)continue;
            if(!have[v]){
                have[v]=true;Q.push_back(v);
                words[v]=words[u];words[v].push_back(a);
            }
        }
        if(Q.size()!=base)return false;
        for(int i=0;i<base;i++)for(int a:{0,2}){
            int j=tab[i][a];if(j<0)continue;
            W w=words[i];w.push_back(a);
            for(int q:reverseW(words[j]))w.push_back(q);
            w=reduced(w);
            if(w.size())R.push_back(w);
        }
        return true;
    }
    bool test(vector<W>&R,int lim){
        while(!bad){
            bool progress=false,full=true;int root=-1,b=-1;
            for(int i=0;i<n&&!bad;i++)if(get(i)==i){
                for(auto& w:R){
                    int j=get(i),k=j,l=0,r=w.size();
                    while(l<r&&tab[j][w[l]]>=0)j=get(tab[j][w[l++]]);
                    while(l<r&&tab[k][inv(w[r-1])]>=0)k=get(tab[k][inv(w[--r])]);
                    if(l==r&&j!=k){merge(j,k);progress=true;}
                    if(l+1==r){link(j,w[l],k);progress=true;}
                    if(bad)return false;
                }
                int j=get(i);
                for(int a=0;a<WIDTH;a++)if(tab[j][a]>=0){
                    if(!a&&tab[j][2]>=0){
                        int q=get(tab[j][0]),t=get(tab[j][2]);
                        if(tab[q][2]>=0&&tab[t][0]>=0&&get(tab[q][2])==get(tab[t][0]))return false;
                    }
                    int u=j,r=0;
                    while(tab[u][a]>=0&&r++<n){
                        u=get(tab[u][a]);if(u==j)return false;
                    }
                }else if(full){full=false;root=j;b=a;}
            }
            if(bad||full)return false;
            if(progress)continue;
            if(n>=lim)return true;
            link(root,b,n++);
        }
        return false;
    }
};
#ifndef EXTERNAL
#include "shape.hpp"
int main(int argc,char**argv){
 readJ(argv[2]);
 setup();
 int m,v,k;int lines[12]{},dis[12]{},surv[12]{};
 while(cin>>m>>v>>k){
    Chart g;
    int starts[20],N=0;
    for(int i=0;i<k;i++){
        int id;cin>>id;starts[i]=N;
        if(longRow==6&&id==1)assert((B.at(id).C==vector<int>{0,1}));
        if(longRow==6&&id==33)assert((B.at(id).C==vector<int>{0,1,3,4}));
        N+=B.at(id).len;
    }
    g.init(N);
    for(int i=0;i<N-1;i++)if(!count(starts,starts+k,i+1))g.link(i,0,i+1);
    char c;cin>>c;
    int a,b;string line;getline(cin,line);
    istringstream L(line);
    while(L>>a>>c>>b)g.link(a,2,b);
    ++lines[m];
    vector<W>R;if(!g.relations(R)){++dis[m];continue;}
    if(!g.test(R,atoi(argv[1])))continue;
    ++surv[m];
    cout<<m<<" "<<v;
    for(auto&w:R){
       cout<<" ";for(int i:w)cout<<"tTxX"[i];
    }
    cout<<" |"<<line<<"\n";
 }
 for(int m=1;m<=10;m++)if(lines[m])cerr<<m<<" "<<lines[m]<<" "<<dis[m]<<" "<<surv[m]<<"\n";
}
#endif
