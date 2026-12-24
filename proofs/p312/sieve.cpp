#define EXTERNAL
#define WIDTH 6
#include "tchart.cpp"
W C[3][12];int len[3],vl[3],ID[3][12];
vector<W> R;
bool words(vector<W>&v){
 int m;if(!(cin>>m))return false;
 v.resize(m);
 for(auto&w:v){
    int d;cin>>d;w.resize(d);
    for(auto&a:w){int q;cin>>q;a=(abs(q)-1)*2+(q<0);}
 }
 return true;
}
bool read(Chart&g){
 g.init(2);g.base=0;
 for(int i=0;i<3;i++){
    vector<W>A,B;
    if(!words(A)){assert(i==0);return false;}assert(words(B));
    len[i]=A.size();vl[i]=B.size();assert(len[i]+vl[i]<12);
    A.insert(A.end(),B.begin(),B.end());
    for(int j=0;j<A.size();j++){
        C[i][j]=A[j];int u=j<len[i];
        for(int a:A[j]){
            if(g.tab[u][a]<0){assert(g.n<200);int n=g.n++;g.link(u,a,n);}
            u=g.tab[u][a];
        }
        ID[i][j]=u;
    }
 }
 assert(words(R));
 return true;
}
bool saturate(Chart&g){
    bool progress=true;
    while(progress){
        progress=false;
        for(int i=0;i<g.n;i++)if(g.get(i)==i){
            for(auto&w:R){
                int j=g.get(i),k=j,l=0,r=w.size();
                while(l<r&&g.tab[j][w[l]]>=0)j=g.get(g.tab[j][w[l++]]);
                while(l<r&&g.tab[k][inv(w[r-1])]>=0)k=g.get(g.tab[k][inv(w[--r])]);
                if(l==r&&j!=k){g.merge(j,k);progress=true;}
                if(l+1==r){g.link(j,w[l],k);progress=true;}
            }
        }
    }
    int z=0;bool full=true;
    for(int i=0;i<g.n;i++)if(g.get(i)==i){
       z++;for(int a=0;a<4;a++)if(g.tab[i][a]<0)full=false;
    }
    return !(full&&z<=2);
}
long long visits=0,assigns=0,accept=0;
int ex[3][12];
int central=0;
#include "ymatch.hpp"
void run(Chart g){
    ++visits;
    if(!saturate(g))return;
    int a=-1,b=-1,c=-1;
    for(int i=0;i<3;i++){
        int u=g.get(ID[i][0]),v=-1;
        for(int j=0;j<len[i]+vl[i];j++){
            int t=g.get(ID[i][j]);
            if(t!=u){
                if(v<0)v=t;
                if(v!=t){a=u;b=v;c=t;break;}
            }
            ex[i][j]=u!=t;
        }
        if(v<0)return;
    }
    if(a>=0){
        Chart h=g;h.merge(a,b);run(h);
        h=g;h.merge(a,c);run(h);
        g.merge(b,c);run(g);return;
    }
    ++assigns;
    for(int m=0;m<8;m++){
        int diff[3][3]{};
        for(int i=0;i<3;i++)for(int j=0;j<len[i]+vl[i];j++){
            int k=(i+1+(ex[i][j]^(m>>i&1)))%3;
            if(j<len[i])diff[i][k]++;else diff[k][i]--;
        }
        bool ok=true;
        for(auto& row:diff)for(int t:row)if(t)ok=false;
        if(!ok)continue;
        ++accept;
        finish(m);
        for(int i=0;i<3;i++){
            for(int j=0;j<len[i]+vl[i];j++)
               cout<<(i+1+(ex[i][j]^(m>>i&1)))%3;
            cout<<" ";
        }
        cout<<"\n";
    }
}
int main(){
    Chart g;int x=0,y=0;
    while(read(g)){
        auto n=accept;run(g);x++;
        if(len[0]==4&&len[1]==4&&len[2]==4){
            for(int i=0;i<3;i++){
               starts[i]=4*i;
               for(int j=0;j<4;j++)tag[i][j]=4*i+j;
            }
            for(int dir:{1,2}){
               for(int i=0;i<3;i++)for(int j=0;j<4;j++){
                  Y[i][j]=(i+dir)%3;
                  Y[i][4+j]=(i+3-dir)%3;
               }
               matching(0,0);
            }
        }
        if(n!=accept)y++;
    }
    cerr<<x<<" "<<y<<" "<<visits<<" "<<assigns<<" "<<accept<<" "<<finals<<" "<<passed<<" "<<central<<endl;
}
