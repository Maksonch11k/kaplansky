// Independent examination of cuts of size < 6. No includes from Fast5.
// A word uses letters 1..14, with 16 added for the inverse.
#include <array>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <numeric>
#include <set>
#include <map>
using namespace std;
using u64=uint64_t;
struct Match { int x,y; }; // cells numbered column * 6 + row
using Matches=vector<Match>;
int var(int c){return c&15;}
int signof(int c){return c&16?-1:1;}
string inverse(const string& a){
    string b(a.rbegin(),a.rend());
    for(char& c:b)c^=16;
    return b;
}
void put(string& a,char x){
    if(!a.empty() && (x^a.back())==16)a.pop_back();else a+=x;
}
void attach(string& a,const string& b){
    for(char x:b)put(a,x);
}
string rel(string a){
    int n=int(a.size()),i=0;
    while(2*i+1<n&&(a[i]^a[n-i-1])==16)i++;
    if(i)a=a.substr(i,n-2*i);
    n=int(a.size());
    for(int k=1;2*k<=n;k++)if(n%k==0 && a.compare(0,n-k,a,k,n-k)==0){a.resize(k);break;}
    return a;
}
unsigned mask(const string& w){
    unsigned z=0;for(auto c:w)z|=1u<<var(c);return z;
}
string changed(const string& w,int x,const string& t,const string& ti){
    string a;
    for(char c:w){
        if(c==x)attach(a,t);
        else if(c==(x^16))attach(a,ti);
        else put(a,c);
    }
    return a;
}
bool domain(const string& law,int a,int b,int budget){
    if(law.empty())return false;
    for(int g:{a,b}){
        int total=0,p=0,q=0,s=0;
        for(int x:law){
            if(var(x)==g){total++;s+=signof(x);}
            else if(total==1)p+=signof(x);
            else q+=signof(x);
        }
        if(total<2)return true;
        if(total==2){
            if(!s&&(abs(p)!=abs(q)||abs(p)==1))return true;
            if(s&&abs(p-q)<=2)return true;
        }
    }
    if(!budget)return false;
    for(int g:{a,b})for(int j:{0,16}){
        string t(1,char(g));t+=char((a+b-g)^j);
        string y=rel(changed(law,g,t,inverse(t)));
        if(y.size()<law.size()&&domain(y,a,b,budget-1))return true;
    }
    return false;
}
// Use a strict majority of a relator, always matching whole letters.
bool shorten(const string& u,string& v,bool cyclic){
    if(u.empty()||2*v.size()<=u.size()||(cyclic&&v.size()<u.size()))return false;
    int k=int(u.size()/2)+1;
    string s=cyclic?v+v:v;
    for(int dir=0;dir<=1;dir++){
        auto t=dir?inverse(u):u;t+=t;
        for(size_t h=0;h<u.size();h++){
            size_t j=s.find(t.data()+h,0,k);
            if(j==string::npos||j>=v.size())continue;
            string out=cyclic?"":s.substr(0,j);
            attach(out,inverse(t.substr(h+k,u.size()-k)));
            attach(out,s.substr(j+k,cyclic?v.size()-k:string::npos));
            if(out.size()>=v.size())throw runtime_error("invalid shortening");
            v=cyclic?rel(out):out;return true;
        }
    }
    return false;
}
struct Pres {
    array<string,16> x;
    vector<string> laws;
    int norm=0;
    void start(int a=0,int b=0){
        norm=b;laws.clear();
        for(int i=0;i<6;i++)x[i]=i==a?"":string(1,char((i+6-a)%6));
        for(int i=0;i<10;i++)x[6+i]=i==b?"":string(1,char(5+(i+10-b)%10));
    }
    unsigned rows()const{
        unsigned r=0;for(int i=0;i<6;i++)r|=mask(x[i]);return r;
    }
    string cell(int n)const{
        string t=x[n%6];attach(t,x[6+n/6]);return t;
    }
    bool impossible(int n)const{
        for(int i=0;i<6+n;i++)for(int j=(i<6?0:6);j<i;j++)if(x[i]==x[j])return true;
        unsigned r=rows();
        if(__builtin_popcount(r)<=1)return true;
        if(__builtin_popcount(r)==2){
            int a=__builtin_ctz(r),b=31-__builtin_clz(r);
            for(auto& u:laws)if(!(mask(u)&~r)&&domain(u,a,b,4))return true;
        }
        return false;
    }
    bool simplify(int n){
        for(;;){
            laws.erase(remove(laws.begin(),laws.end(),string()),laws.end());
            if(impossible(n))return true;
            int id=-1,pos=-1,best=100000;
            for(int j=0;j<int(laws.size());j++){
                string& u=laws[j];unsigned once=0,more=0;
                for(auto c:u){unsigned bit=1u<<var(c);more|=bit&once;once|=bit;}
                unsigned one=once&~more;
                if(!one)continue;
                int g=31-__builtin_clz(one);
                if(int(u.size())*32-g>=best)continue;
                best=int(u.size())*32-g;id=j;
                for(int h=0;h<int(u.size());h++)if(var(u[h])==g)pos=h;
            }
            if(id>=0){
                string w=laws[id];int c=w[pos];
                string right=w.substr(pos+1)+w.substr(0,pos);
                string t=inverse(right);
                laws.erase(laws.begin()+id);
                for(auto& s:x)if(mask(s)&(1u<<var(c)))s=changed(s,c,t,right);
                for(auto& s:laws)if(mask(s)&(1u<<var(c)))s=rel(changed(s,c,t,right));
                continue;
            }
            bool again=false;
            for(auto& u:laws){
                for(auto& v:laws)if(&u!=&v&&shorten(u,v,true)){again=true;break;}
                if(again)break;
            }
            if(again)continue;
            for(auto& u:laws)for(int j=0;j<6+n;j++)while(shorten(u,x[j],false))again=true;
            return again&&impossible(n);
        }
    }
    bool add(Match e,int n){
        string w=cell(e.x);attach(w,inverse(cell(e.y)));w=rel(w);
        if(w.empty())return false;
        laws.push_back(w);return simplify(n);
    }
    bool over(int n)const{
        for(int i=0;i<n;i++)for(int j=0;j<i;j++){
            int z=0;
            for(int p=0;p<6;p++)for(int q=0;q<6;q++)
                if(cell(6*i+p)==cell(6*j+q)){if(++z>3)return true;break;}
        }
        return false;
    }
};
// A deliberately unweighted right coset table for <base>. Merge by equality only.
struct Cosets {
    struct Row {int to[32]{};int up;};
    vector<Row> t;
    vector<pair<int,int>> eqs;
    int make(){int n=t.size();t.emplace_back();t.back().up=n;return n;}
    int root(int i){while(i!=t[i].up){t[i].up=t[t[i].up].up;i=t[i].up;}return i;}
    int step(int i,int g){return root(t[root(i)].to[g]);}
    void edge(int i,int g,int j){
        int old=step(i,g);
        if(old&&old!=root(j))eqs.emplace_back(old,root(j));else t[root(i)].to[g]=root(j);
    }
    void link(int i,int g,int j){
        edge(i,g,j);edge(j,g^16,i);
        while(!eqs.empty()){
            auto [a,b]=eqs.back();eqs.pop_back();a=root(a);b=root(b);
            if(a==b)continue;
            if(a>b)swap(a,b);
            t[b].up=a;
            for(int x=0;x<32;x++)if(t[b].to[x])edge(a,x,t[b].to[x]);
        }
    }
    bool check(const Pres& s,int n,int base,int maxsize){
        unsigned letters=0;
        for(auto& u:s.laws)letters|=mask(u);
        unsigned free=s.rows()&~letters;
        if(__builtin_popcount(free)>(base==0)||!letters)return false;
        if(base&&!(letters>>base&1))return false;
        t.clear();eqs.clear();make();make();
        if(base)link(1,base,1);
        vector<int> gens;
        for(int g=1;g<=14;g++)if(letters>>g&1){gens.push_back(g);gens.push_back(g^16);}
        for(int i=1;i<int(t.size());i++)if(root(i)==i){
            for(auto& w:s.laws){
                int a=i,b=i,l=0,r=int(w.size());
                while(l<r&&step(a,w[l]))a=step(a,w[l++]);
                if(l==r){
                    if(root(a)!=root(i)){
                        int u=i;
                        for(int j=0;j<r-1;j++)u=step(u,w[j]);
                        link(u,w.back(),i);
                    }
                    continue;
                }
                while(r>l+1&&step(b,w[r-1]^16))b=step(b,w[--r]^16);
                while(l+1<r){
                    if(int(t.size())>=maxsize)return false;
                    int u=make();link(a,w[l++],u);a=u;
                }
                link(a,w[l],b);
            }
            for(int g:gens)if(!step(i,g)){
                if(int(t.size())>=maxsize)return false;
                int a=make();link(i,g,a);
            }
        }
        for(int i=1;i<int(t.size());i++)if(root(i)==i)for(int g:gens)if(!step(i,g))return false;
        return true;
    }
    bool rule(const Pres& s,int n,int cap){
        if(s.laws.empty())return false;
        if(check(s,n,0,cap))return true;
        for(int i=1;i<=14;i++)if((s.rows()>>i&1)&&check(s,n,i,cap))return true;
        return false;
    }
} cosets;
int N,edges[10][10],used[10];
Matches m;
vector<Matches> tails;
u64 generated,probes;
string code(const vector<int>& p){
    string word;
    for(int i=1;i<N;i++){
        int deg=0;
        for(int j=0;j<i;j++)deg+=edges[p[i]][p[j]];
        word+=char('0'+deg);
        for(int j=0;j<i;j++)word+=char('0'+edges[p[i]][p[j]]);
    }
    return word;
}
set<string> patterns(){
    int M=N*(N-1)/2;
    set<string> keys;
    int count=0;
    for(int z=0;z<(1<<(2*M));z++){
        int sum=0,left=z;
        for(int i=1;i<N;i++)for(int j=0;j<i;j++){
            sum+=left%4;edges[i][j]=edges[j][i]=left%4;left/=4;
        }
        if(sum!=3*N-2)continue;
        bool ok=true;
        for(int i=0;i<N;i++)if(accumulate(edges[i],edges[i]+N,0)>6)ok=false;
        for(int bits=1;bits<(1<<N)-1;bits++){
            int t=0;
            for(int i=0;i<N;i++)if(bits>>i&1)for(int j=0;j<i;j++)if(bits>>j&1)t+=edges[i][j];
            if(t>3*__builtin_popcount((unsigned)bits)-3)ok=false;
        }
        if(!ok)continue;
        count++;vector<int> p(N);iota(p.begin(),p.end(),0);
        string best;
        do{best=max(best,code(p));}while(next_permutation(p.begin(),p.end()));
        keys.insert(best);
    }
    cout<<"k="<<N<<" labeled="<<count<<" canonical="<<keys.size()<<endl;
    return keys;
}
void setup(string s){
    int i=0;m.clear();
    for(int j=1;j<N;j++){
        i++;
        for(int a=0;a<j;a++)edges[j][a]=edges[a][j]=s.at(i++)-'0';
        for(int r=3;r>=1;r--)for(int a=0;a<j;a++)if(edges[j][a]==r)
            for(int x=0;x<r;x++)m.push_back({6*a,6*j});
    }
}
bool retry(const Matches& pairs,int n,int trials,int cap){
    for(int step=0;step<trials;step++){
        Pres t;t.start((step+1)%6,(step/6+1+step)%n);
        for(int j=0;j<int(pairs.size());j++){
            int h=(step%2?int(pairs.size())-1-j:j);
            if(t.add(pairs[(h+step/2)%pairs.size()],n))return true;
        }
        if(t.over(n)||cosets.rule(t,n,cap))return true;
    }
    return false;
}
#ifdef AUDIT_CORE_BUDGET
struct ScreenLimit {};
struct NeedTail {};
uint64_t core_limit=0;
#endif
void search(const Pres& s,int h,int names){
    if(h==int(m.size())){
        generated++;
        if(!retry(m,N,8,256)){
#ifdef AUDIT_CORE_BUDGET
            if(core_limit)throw NeedTail{};
#endif
            tails.push_back(m);
        }
        return;
    }
    int a=m[h].x/6,b=m[h].y/6;
    bool same=h&&m[h-1].x/6==a&&m[h-1].y/6==b;
    bool last=h+1==int(m.size())||m[h+1].y/6!=b;
    // Newer column first, usually different from the original run.
    for(int q=same?m[h-1].y%6+1:0;q<6&&q<=names;q++)if(!(used[b]>>q&1))
    for(int p=0;p<6&&p<=max(names,q+1);p++)if(q!=p&&!(used[a]>>p&1)){
#ifdef AUDIT_CORE_BUDGET
        if(core_limit&&probes>=core_limit)throw ScreenLimit{};
#endif
        probes++;
        m[h]={6*a+p,6*b+q};
        if(h>=2&&same&&m[h-2].x/6==a&&m[h-2].y/6==b){
            int mask=0;
            for(int j=h-2;j<=h;j++)mask|=(1<<(m[j].x%6))|(1<<(m[j].y%6));
            if(mask==63)continue;
        }
        Pres t=s;
        if(t.add(m[h],b+1))continue;
        if(last&&t.over(b+1))continue;
        if(t.laws.size()>=2&&cosets.rule(t,b+1,60))continue;
        used[a]|=1<<p;used[b]|=1<<q;
        search(t,h+1,max({names,p+1,q+1}));
        used[a]^=1<<p;used[b]^=1<<q;
    }
}
void print(ostream& o,const Matches& v){
    for(auto e:v)o<<e.x<<' '<<e.y<<' ';
    o<<'\n';
}
#ifndef NO_CUT_MAIN
int main(int argc,char** argv){
    if(argc<2)throw runtime_error("cuts k");
    N=stoi(argv[1]);
    if(N<3||N>5)throw runtime_error("k");
    auto keys=patterns();
    int idx=0;
    ofstream log("residual"+to_string(N)+".txt");
    if(!log)throw runtime_error("cannot save residuals");
    for(auto it=keys.rbegin();it!=keys.rend();it++){
        setup(*it);Pres s;s.start();int before=tails.size();search(s,0,0);
        for(int j=before;j<int(tails.size());j++)print(log,tails[j]);
        log.flush();idx++;
        if(idx%5==0||idx==int(keys.size()))cout<<"k="<<N<<" graph="<<idx<<" probes="<<probes<<" leaves="<<generated<<" residual="<<tails.size()<<endl;
    }
    return 0;
}
#endif
