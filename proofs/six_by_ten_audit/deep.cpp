// Independent core and tail search. The default root contains all Fast5 depth-29 branches.
#define AUDIT_CORE_BUDGET
#define NO_GRAPH_MAIN
#include "graph_check.cpp"
#define FOR_TERMINALS
#include "join_check.cpp"
struct Trie {
    map<pair<int,int>,Trie> child;
    bool complete=false;
} top;
uint64_t kept=0,all=0,tested=0,full=0,unknown=0;
void collect(const Mat& w){
    // Compare every permutation of the columns outside the fixed core.
    array<unsigned,5> best{};
    Perm p=id,bestp{};
    do{
        array<unsigned,5> key{};
        for(int i=N;i<10;i++){
            int t=0;
            for(int j=0;j<i;j++)t+=w[p[i]][p[j]];
            unsigned z=t;
            for(int j=0;j<i;j++)z=z*4+w[p[i]][p[j]];
            key[i-N]=z;
        }
        if(key>best){best=key;bestp=p;}
    }while(next_permutation(p.begin()+N,p.end()));
    auto cur=&top;
    for(int j=N;j<10;j++)for(int x=3;x>0;x--)for(int i=0;i<j;i++)
        if(w[bestp[i]][bestp[j]]==x)for(int r=0;r<x;r++)cur=&cur->child[{i,j}];
    if(!cur->complete)kept++;
    cur->complete=true;
    all++;
}
void name_tail(Trie& tr,Pres& s,Matches& path){
    if(tr.complete){
        need(path.size()==30,"tail size");
        full++;cout<<"MATCH ";print(cout,path);
        if(!strong(path,10,24,4096)){
            unknown++;
            print(cerr,path);
        }
        return;
    }
    for(auto& child:tr.child){
        auto [i,j]=child.first;
        int first=0;
        if(path.back().x/6==i&&path.back().y/6==j)first=1+path.back().y%6;
        for(int q=first;q<6;q++)if(!(used[j]>>q&1))
        for(int p=0;p<6;p++)if(p!=q&&!(used[i]>>p&1)){
            tested++;
            Match e{6*i+p,6*j+q};
            Pres t=s;
            if(t.add(e,10))continue;
            if(t.laws.size()>=2&&cosets.rule(t,10,100))continue;
            used[i]|=1<<p;used[j]|=1<<q;
            path.push_back(e);
            name_tail(child.second,t,path);
            path.pop_back();
            used[i]^=1<<p;used[j]^=1<<q;
        }
    }
}

void init_core(const string& start){
    N=start.size()==19?6:5;
    auto graph=parse(start,N);string pattern;
    int count=0;
    for(int i=1;i<N;i++){
        int deg=accumulate(graph[i].begin(),graph[i].begin()+i,0);
        if(i<5)count+=deg;
        pattern+=char('0'+deg);
        for(int j=0;j<i;j++)pattern+=char('0'+graph[i][j]);
    }
    need(N==5?(count>=10&&count<=12):(count==8||count==9),"tier");
    generated=probes=0;tails.clear();fill(used,used+10,0);
    setup(pattern);need(!m.empty(),"empty core");
}
void build_tails(const string& start){
    received=collect;
    W=parse(start,N);
    for(int m=0;m<(1<<N);m++){
        f[m]=0;
        for(int i=0;i<N;i++)if(m>>i&1)for(int j=0;j<i;j++)if(m>>j&1)f[m]+=W[i][j];
    }
    E=f[31];U[5]=E;D=U[4]=(N==5?9:f[63]-6);
    for(int i:{3,2})U[i]=min(3*i-3,((10-i)*U[i+1]-6*i)/(8-i));
    for(int i=6;i<=10;i++)U[i]=6*(i-5)+U[10-i];
    for(int i=0;i<N;i++)remain[i]=6-accumulate(W[i].begin(),W[i].end(),0);
    rank0=rank5(W,id);
    static const unordered_set<uint32_t> no_early_coverage;
    allowed=&no_early_coverage;
    all=kept=0;top.child.clear();top.complete=false;
    extend(N,10000);
    need(kept>0,"empty type");
}
int main(int argc,char** argv){
    for(int i=0;i<1024;i++)sz[i]=__builtin_popcount((unsigned)i);
    if(argc>=3&&(string(argv[1])=="--screen"||string(argv[1])=="--graphs")){
        bool screen=string(argv[1])=="--screen";
        if(screen){
            if(argc!=4)return 2;
            core_limit=stoull(argv[3]);need(core_limit>0,"limit");
        }
        ifstream file(argv[2]);string start;
        int closed=0,partial=0,passed=0,seen=0;
        while(file>>start){
            init_core(start);seen++;
            if(!screen){
                build_tails(start);
                cout<<"STRUCTURE "<<start<<" "<<all<<" "<<kept<<endl;
                continue;
            }
            Pres s;s.start();
            try{search(s,0,0);}
            catch(const NeedTail&){passed++;cout<<"SURVIVOR "<<start<<" "<<probes<<endl;continue;}
            catch(const ScreenLimit&){partial++;cout<<"LIMIT "<<start<<" "<<probes<<endl;continue;}
            if(tails.empty()){closed++;cout<<"CLOSED "<<start<<" "<<probes<<endl;}
            else {passed++;cout<<"SURVIVORS "<<start<<" "<<probes<<" "<<tails.size()<<endl;}
        }
        need(seen>0,"empty input");
        cout<<"checked="<<seen;
        if(screen)cout<<" closed="<<closed<<" limit="<<partial<<" needs_tail="<<passed;
        cout<<endl;
        return 0;
    }
    string start=argc>1?argv[1]:"3.30.030.0030";
    init_core(start);build_tails(start);
    Pres t;t.start();search(t,0,0);
    cout<<"root="<<start<<" ordered="<<all<<" unique_tails="<<kept
        <<" core_probes="<<probes<<" core_survivors="<<tails.size()<<endl;
    for(auto a:tails){
        fill(used,used+10,0);
        Pres s;s.start();
        for(auto e:a){
            need(!s.add(e,10),"inconsistent prefix");
            used[e.x/6]|=1<<e.x%6;used[e.y/6]|=1<<e.y%6;
        }
        name_tail(top,s,a);
        cout<<"tail_probes="<<tested<<" full_before_final="<<full<<" open="<<unknown<<endl;
    }
    if(unknown)return 1;
    cout<<"ROOT CLOSED"<<endl;
}
