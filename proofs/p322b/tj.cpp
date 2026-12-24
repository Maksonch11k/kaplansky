#define EXTERNAL
#include "tchart.cpp"
W inverseSlotWord(W a){reverse(a.begin(),a.end());return a;}
struct Model {
    vector<W> C,V,R,U;
    bool pair=false;
    Chart init;
    bool read(){
        int m,v,k;cin>>m>>v>>k;if(!cin)return false;
        int n=0;
        set<int> T,S;
        int start[20];
        for(int i=0;i<k;i++){
            int id;cin>>id;start[i]=n;
            int d=31-__builtin_clz(id+1),mask=id+1-(1<<d);
            for(int j=0;j<=d;j++){
                S.insert(n);
                for(int l=0;l<=2;l++)if(!T.erase(n+l))T.insert(n+l);
                if(j<d){
                    int g=1+(mask>>j&1);n+=g;pair|=g==1;
                }
            }
            n+=3;
        }
        init.init(n);
        for(int i=0;i<n-1;i++)if(!count(start,start+k,i+1))init.link(i,0,i+1);
        set<int> X;
        for(int h:S)for(int z:{h,h+1})if(!X.erase(z))X.insert(z);
        auto Z=X;
        char c;cin>>c;
        int a,b;string line;getline(cin,line);
        istringstream L(line);
        while(L>>a>>c>>b){init.link(a,2,b);assert(X.erase(a)&&T.erase(b));}
        assert(!init.bad);
        if(!init.relations(R))return true;
        W A[60];vector<int>Q={0};
        bool have[60]={true};
        for(int i=0;i<Q.size();i++)for(int l=0;l<4;l++){
            int u=Q[i],v=init.tab[u][l];
            if(v<0||have[v])continue;
            have[v]=true;Q.push_back(v);
            A[v]=A[u];A[v].insert(A[v].begin(),l);
        }
        for(int i:S)C.push_back(A[i]);
        for(int i:Z)U.push_back(A[i]);
        for(int i:T)V.push_back(A[i]);
        for(int i:X){auto t=A[i];t.insert(t.begin(),2);V.push_back(t);}
        assert(C.size()==m&&V.size()==v);
        return true;
    }
    bool check(vector<W>&r,int max){
        Chart g=init;return g.test(r,max);
    }
};
void print(vector<W> &a){
   cout<<a.size()<<" ";
   for(auto w:a){
      cout<<w.size()<<" ";
      for(int l:w)cout<<((l&1)?-1:1)*(1+l/2)<<" ";
   }
}
int main(int argc,char**argv){
 int total=atoi(argv[1]);
 vector<Model>A;
 for(;;){
    Model m;if(!m.read())break;
    if(m.C.empty()||!m.check(m.R,150))continue;
    if(m.V.size()==3)assert(m.U.size()==4&&m.C.size()==5);
    if(m.V.size()<=4)assert(m.pair);
    if(m.V.size()+m.U.size()>=total)continue;
    A.push_back(m);
 }
 cerr<<"got "<<A.size()<<endl;
 int count=0,z=0;
 map<tuple<int,int,int>,vector<int>> groups;
 for(int i=0;i<A.size();i++)groups[{A[i].C.size(),A[i].U.size(),A[i].V.size()}].push_back(i);
 for(int k=0;k<A.size();k++)for(int j=0;j<=k;j++)for(int i:groups[{10-int(A[k].C.size()+A[j].C.size()),total-int(A[k].U.size()+A[j].U.size()),total-int(A[k].V.size()+A[j].V.size())}]){
    if(i>j)break;
    auto &a=A[i],&b=A[j],&c=A[k];
    if(a.C.size()+b.C.size()+c.C.size()!=10)continue;
    if(a.U.size()+b.U.size()+c.U.size()!=total)continue;
    if(a.V.size()+b.V.size()+c.V.size()!=total)continue;
    count++;vector<W> R;
    for(int u:{k,j,i})for(auto w:A[u].R)R.push_back(w);
    if(!c.check(R,170)||!b.check(R,170)||!a.check(R,170))continue;
    assert(a.U.size()!=b.V.size()||b.U.size()!=c.V.size()||c.U.size()!=a.V.size());
    assert(a.U.size()!=c.V.size()||b.U.size()!=a.V.size()||c.U.size()!=b.V.size());
    z++;for(int u:{k,j,i})print(A[u].U),print(A[u].V);
    for(auto&w:R)reverse(w.begin(),w.end());
    print(R);cout<<"\n";
 }
 cerr<<count<<" triples, "<<z<<" passed"<<endl;
}
