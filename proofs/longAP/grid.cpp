#define WIDTH 6
#define EXTERNAL
#include "tchart.cpp"
int main(){
 int n,N,k,z=0;
 while(cin>>n>>N>>k){
    Chart g;g.init(N);g.base=n;
    for(int i=0;i<k;i++){int u,a,v;cin>>u>>a>>v;g.link(u,a,v);}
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
    if(Q.size()!=N)continue;
    z++;if(g.test(S,110)){
        cout<<n<<" |";
        for(auto&w:S){for(auto q:w)cout<<"tTxXrR"[q];cout<<" ";}cout<<"\n";
    }
 }
 cerr<<z<<" connected\n";
}
