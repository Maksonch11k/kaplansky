#define main saved_main
#include "cycles.cpp"
#undef main
int main(){
    auto s=make_unique<Solver>();s->n=4;
    int m,family,count=0,probes=0;
    while(cin>>family>>m){
        ++count;s->m=m;s->family=family;
        vector<pair<int,int>> graph;
        for(int i=0;i<2*m;++i){int u,v;cin>>u>>v;graph.push_back({u,v});}
        auto load=[&](int omit,int fresh){
            fill_n(s->adj,15,uint64_t(0));
            for(int j=0;j<2*m;j++){
                auto [a,b]=graph[j];
                if(j!=omit&&a!=fresh&&b!=fresh){s->adj[a]|=1ull<<b;s->adj[b]|=1ull<<a;}
            }
        };
        for(int i=7;i<int(graph.size());++i){
            auto [u,v]=graph[i];load(i,-1);
            if(s->prior(u,v,-1)||s->prior(v,u,-1))return 1;
            probes+=2;
        }
        for(int j=6;j<m;j++){
            load(-1,j);
            vector<int> nb;
            for(auto [u,v]:graph)if(u==j||v==j)nb.push_back(u+v-j);
            if(nb.size()!=4)return 2;
            for(auto a:nb)for(auto b:nb)if(a!=b){
                if(s->prior(a,j,4*b))return 3;
                ++probes;
            }
        }
    }
    cout<<"graphs "<<count<<" probes "<<probes<<"\n";
    return count!=106;
}
