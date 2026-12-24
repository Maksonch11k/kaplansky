#define WIDTH 6
#define EXTERNAL
#include "tchart.cpp"

using M=uint64_t;
int n,links=0,z=0;
Chart base;
int target;
int coord[64],id[64],p[4096],wt[4096],st[4096],hh;
M src[4096],dst[4096];int N=64;
int get(int i){while(i!=p[i])i=p[i];return i;}
bool join(int a,int b,int c,int d){
    int u=get(N*a+b),w=get(N*c+d);
    if(u==w)return true;
    if((src[u]&src[w])||(dst[u]&dst[w]))return false;
    if(wt[u]<wt[w])swap(u,w);
    st[hh++]=w;p[w]=u;wt[u]+=wt[w];src[u]|=src[w];dst[u]|=dst[w];
    return true;
}
void undo(int h){
    while(hh>h){
        int w=st[--hh],u=p[w];p[w]=w;wt[u]-=wt[w];src[u]^=src[w];dst[u]^=dst[w];
    }
}
int F[32],T[32],dshort;
long long visits,accept,disto,attempts;
bool torsion(int len){
    for(int u=0;u<len;u++)for(int w=0;w<len;w++)if(u!=w){
        int r=get(u*N+w);
        if(get(w*N+u)==r)return true;
        if(wt[r]>=3&&wt[r]==__builtin_popcountll(src[r]&dst[r]))return true;
    }
    return false;
}

void final(int e){
    ++links;
    if(torsion(n))return;
    Chart g=base;
    for(int i=0;i<e;i++)g.link(F[i],2,T[i]);
    assert(!g.bad);
    vector<W> S={{0,4,1,5}};
    W words[220];vector<int>Q={0};bool seen[220]={true};
    for(int j=0;j<Q.size();j++)for(int a=0;a<6;a++){
        int u=Q[j],v=g.tab[u][a];
        if(v<0)continue;
        W w=words[u];w.push_back(a);
        if(!seen[v]){seen[v]=true;Q.push_back(v);words[v]=w;}
        else if(!(a&1)){
            for(int q:reverseW(words[v]))w.push_back(q);
            w=reduced(w);if(!w.empty())S.push_back(w);
        }
    }
    if(Q.size()!=n)return;
    z++;if(g.test(S,90)){
        cout<<n<<" |";
        for(auto&w:S){for(auto q:w)cout<<"tTxXrR"[q];cout<<" ";}cout<<"\n";
    }
 }

void run(int e,M U,M V){
    if(e==target){final(e);return;}
    if(__builtin_popcountll(U)+e<target)return;
    int a=__builtin_ctzll(U);
    for(M S=V;S;S&=S-1){
        int b=__builtin_ctzll(S);
        if(id[a]==id[b])continue;
        int h=hh;bool pass=true;
        for(int j=0;pass&&j<e;j++){
           pass=join(a,F[j],b,T[j])&&join(F[j],a,T[j],b);
        }
        if(pass){
            F[e]=a;T[e]=b;
            run(e+1,U^(1ull<<a),V^(1ull<<b));
        }
        undo(h);
    }
    run(e,U^(1ull<<a),V);
}
int main(){
    while(cin>>n){
        M U=0,V=0;assert(n<64);base.init(n);hh=0;
        for(int i=0;i<n;i++){
            int u,v;cin>>id[i]>>coord[i]>>u>>v;
            if(u)U|=1ull<<i;
            if(v)V|=1ull<<i;
        }
        for(int i=0;i<n;i++)for(int j=0;j<n;j++){
            int r=N*i+j;p[r]=r;wt[r]=1;src[r]=1ull<<i;dst[r]=1ull<<j;
            if(id[i]==id[j]){
                int d=coord[j]-coord[i];
                if(d==1||d==32)base.link(i,d==1?0:4,j);
            }
        }
        for(int i=0;i<n;i++)for(int j=0;j<n;j++)
          for(int k=0;k<j;k++)if(id[k]==id[j]){
            for(int l=0;l<n;l++)if(id[l]==id[i]&&coord[l]-coord[i]==coord[k]-coord[j])assert(join(i,j,l,k));
          }
        target=(__builtin_popcountll(U)+__builtin_popcountll(V)-2)/2;
        run(0,U,V);
    }
    cerr<<links<<" "<<z<<endl;
}
