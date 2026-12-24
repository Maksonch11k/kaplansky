#include <numeric>
// Compare every viable structural continuation with the code actually used by Fast5.
// The independent checker enumerates rows in ascending order and checks subsets as each
// coordinate is filled. A missing child is a failure iff there exists a complete extension.
#define main independent_graph_main
#include "graph_check.cpp"
#undef main
#include "graph.hpp"
#include "fixed6.hpp"
using Row=array<int,10>;
int coreN;
uint64_t leaves=0,expanded=0,dead=0;
array<uint64_t,13> totals{};
bool bigger(int i,int j,int k){
    int d=0;
    for(int h=0;h<k;h++)d+=W[i][h]-W[j][h];
    if(d)return d>0;
    return lexicographical_compare(W[j].begin(),W[j].begin()+k,W[i].begin(),W[i].begin()+k);
}
template<class G> void compare_tree(G& g,int n,bool present){
    if(n==10){
        if(!present||f[1023]!=30)throw runtime_error("missing extension: "+encode(W,10));
        leaves++;return;
    }
    typename G::Node actual;
    if(present){expanded++;g.build(actual);}
    vector<bool> seen(actual.next.size());
    f[1<<n]=0;
    int target=0;
    for(int i=0;i<n;i++)target+=remain[i];
    auto visit=[&](auto& self,int i,int sum)->void{
        if(i==n){
            if(sum*(10-n)<target||6-sum>U[2]*(9-n))return;
            for(int j=coreN;j<n;j++)if(bigger(n,j,j))return;
            if(coreN==5){
                for(int m=1<<n;m<(2<<n);m++)if(sz[m]==5&&f[m]==E&&superior(m))return;
            }
            remain[n]=6-sum;
            int idx=-1;
            for(int a=0;a<int(actual.next.size());a++){
                if(equal(W[n].begin(),W[n].begin()+n,actual.next[a].d.begin())){
                    if(idx!=-1)throw runtime_error("duplicate vector");
                    idx=a;seen[a]=true;
                }
            }
            uint64_t before=leaves;
            if(idx!=-1)g.enter(actual.next[idx].d);
            compare_tree(g,n+1,idx!=-1);
            if(idx!=-1)g.pop();
            if(idx!=-1&&leaves==before)throw runtime_error("dead vector inside Fast5 graph tree");
            if(idx==-1)dead++;
            return;
        }
        for(int v=max(0,remain[i]-(9-n)*U[2]);v<=min({U[2],remain[i],6-sum});v++){
            bool ok=true;
            for(int m=0;m<(1<<i);m++){
                int a=m+(1<<n),b=m+(1<<i),c=b+(1<<n);
                f[c]=f[a]+f[b]-f[m]+v;
                if(f[c]>U[sz[c]]){ok=false;break;}
            }
            if(!ok)continue;
            remain[i]-=v;W[i][n]=W[n][i]=v;
            self(self,i+1,sum+v);
            remain[i]+=v;
        }
    };
    visit(visit,0,0);
    if(find(seen.begin(),seen.end(),false)!=seen.end())throw runtime_error("unexpected Fast5 vector");
}
void find_special(dense::Six& g,set<string>& got){
    if(g.n==10){
        Mat w{};
        for(int i=0;i<10;i++)w[i]=g.w[i];
        got.insert(encode(w,10));return;
    }
    dense::Six::Node node;g.build(node);
    for(auto& child:node.next){
        g.enter(child.d);find_special(g,got);g.pop();
    }
}
int main(int argc,char** argv){
    try{
        need(argc>=2,"roots.txt [E]");
        ifstream file(argv[1]);string s;int cnt=0;
        for(int i=0;i<1024;i++)sz[i]=__builtin_popcount((unsigned)i);
        templates();
        while(file>>s){
            coreN=s.size()==19?6:5;
            W=parse(s,coreN);
            for(int m=1;m<(1<<coreN);m++){
                f[m]=0;
                for(int i=1;i<coreN;i++)if(m>>i&1)for(int j=0;j<i;j++)if(m>>j&1)f[m]+=W[i][j];
            }
            E=f[31];if(argc>2&&stoi(argv[2])!=E)continue;
            U[5]=E;U[4]=coreN==6?f[63]-6:min(9,(6*E-24)/4);
            for(int i:{3,2})U[i]=min(3*i-3,((10-i)*U[i+1]-6*i)/(8-i));
            for(int i=6;i<=10;i++)U[i]=6*(i-5)+U[10-i];
            for(int i=0;i<coreN;i++)remain[i]=6-accumulate(W[i].begin(),W[i].end(),0);
            rank0=rank5(W,id);
            uint64_t before=leaves;
            if(coreN==5){dense::Graph g;g.init(s);compare_tree(g,5,true);}
            else{
                dense::Six g;g.init(s);
                if(U[4]==5){
                    set<string> got,expected;
                    find_special(g,got);
                    for(auto& a:special)expected.insert(encode(a,10));
                    need(expected==got,"D=5 templates");
                    leaves+=got.size();
                }else compare_tree(g,6,true);
            }
            need(before!=leaves,"empty root "+s);
            totals[E]+=leaves-before;
            if(++cnt%50==0)cout<<"roots="<<cnt<<" graphs="<<leaves<<endl;
        }
        need(cnt>0,"empty input");
        for(int i=8;i<=12;i++)if(totals[i])cout<<"E="<<i<<" leaves="<<totals[i]<<endl;
        cout<<"roots="<<cnt<<" expanded="<<expanded<<" leaves="<<leaves<<" dead="<<dead<<endl;
        cout<<"ALL GRAPH EXTENSIONS OK"<<endl;
    } catch(exception& e){cerr<<e.what()<<endl;return 1;}
}
