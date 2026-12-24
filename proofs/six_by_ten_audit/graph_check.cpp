// Independent certificate checker. C++17. No Fast5 code or precomputed graph catalogue.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>
using namespace std;
using Mat = array<array<int,10>,10>;
using Perm = array<int,10>;
const Perm id={0,1,2,3,4,5,6,7,8,9};
Mat W;
void (*received)(const Mat&) = nullptr;
int E,D,U[11],sz[1024],remain[10],f[1024];
set<string> roots;
map<pair<int,int>,unordered_set<uint32_t>> by_level;
const unordered_set<uint32_t>* allowed;
vector<Mat> special;
uint64_t nodes[11],finished,hit[11],frames;
set<string> five;
void need(bool x,string why){ if(!x)throw runtime_error(why); }
string encode(const Mat& w,int k,const Perm& a=id){
    string s;
    for(int i=1;i<k;i++){
        if(i>1)s+='.';
        for(int j=0;j<i;j++)s+=char('0'+w[a[i]][a[j]]);
    }
    return s;
}
Mat parse(string s,int k){
    Mat w{}; int t=0;
    for(int i=1;i<k;i++){
        if(i>1)need(s.at(t++)=='.',"separator");
        for(int j=0;j<i;j++){
            int v=s.at(t++)-'0';need(v>=0&&v<=3,"weight");w[i][j]=w[j][i]=v;
        }
    }
    need(t==(int)s.size(),"length");return w;
}
uint32_t pack6(const Mat& w,const Perm& p){
    uint32_t z=0;
    for(int i=1;i<6;i++)for(int j=0;j<i;j++)z=(z<<2)|w[p[i]][p[j]];
    return z;
}
uint64_t rank5(const Mat& w,const Perm& p){
    uint64_t z=0;
    for(int i=1;i<5;i++){
        int r=0;
        for(int j=0;j<i;j++)r+=w[p[i]][p[j]];
        z=z*16+r;
        for(int j=0;j<i;j++)z=4*z+w[p[i]][p[j]];
    }
    return z;
}
uint64_t rank0;
Perm extract_indices(int m){
    Perm p{};int i=0;
    for(;m;m&=m-1)p[i++]=__builtin_ctz((unsigned)m);
    return p;
}
bool superior(int m){
    Perm p=extract_indices(m);
    do{if(rank5(W,p)>rank0)return true;}while(next_permutation(p.begin(),p.begin()+5));
    return false;
}
bool fits(const Mat& a,const Mat& b,Perm& p,int n){
    if(n==10)return true;
    for(int j=n;j<10;j++){
        bool ok=true;
        for(int i=0;i<n;i++)if(a[p[i]][p[j]]!=b[i][n]){ok=false;break;}
        if(!ok)continue;
        swap(p[n],p[j]); bool good=fits(a,b,p,n+1); swap(p[n],p[j]);
        if(good)return true;
    }
    return false;
}
bool maps(const Mat& a,Perm p,int n){
    for(auto& b:special)if(fits(a,b,p,n))return true;
    return false;
}
void templates(){
    for(int i:{-1,0,1,4,6,7}){
        string tail="00110100";
        if(i==-1)tail="00110111";else tail[i]='1';
        Mat a=parse("1.11.110.1011.11001.011101."+string(i<0?"0011110":"0011111")+"."+tail,9);
        int sum=0;
        for(int j=0;j<9;j++){
            int d=6;for(int l=0;l<9;l++)d-=a[j][l];
            need(d>=0&&d<=3,"template degree");a[j][9]=a[9][j]=d;sum+=d;
        }
        need(sum==6,"invalid last row");special.push_back(a);
    }
    for(auto& a:special){
        auto p=id;
        do{
            if(is_sorted(p.begin()+6,p.begin()+8)&&pack6(a,p)==pack6(a,id)){
                need(maps(a,p,6),"frame without extension");frames++;
            }
        }while(next_permutation(p.begin(),p.begin()+8));
    }
}
void d5(){
    need(maps(W,id,0),"missing D=5 template "+encode(W,10));
    for(int i=0;i<10;i++)for(int j=0;j<i;j++)if(W[i][j])
    for(int k=0;k<i;k++)for(int l=0;l<k;l++)if(W[k][l]&&k!=j&&l!=j){
        bool exists=false;
        for(int m=0;m<1024&&!exists;m++){
            if(f[m]!=U[sz[m]])continue;
            if(((m>>i)^(m>>j))&((m>>k)^(m>>l))&1)exists=true;
        }
        need(exists,"coincidence D5");
    }
}
bool covered(int n){
    int bit=1<<(n-1);
    for(int m=bit;m<2*bit;m++)
        if(sz[m]==6 && f[m]==D+6 && allowed->count(pack6(W,extract_indices(m))))return true;
    return false;
}
void extend(int n,int order);
// Generate by a nonincreasing projection on vertices 0..4, including all ties.
// As each coordinate is fixed check every subset whose highest old vertex is that coordinate.
void fillrow(int n,int i,int sum,int ord,int lower,int upper){
    if(i==n){
        nodes[n+1]++;
        if(sum+(9-n)*U[2]<6)return;
        if(E>=10){
            for(int m=1<<n;m<(2<<n);m++)if(sz[m]==5&&f[m]==E&&superior(m))return;
        }else if(D!=5&&covered(n+1)){hit[n+1]++;return;}
        remain[n]=6-sum;
        extend(n+1,ord); return;
    }
    int lo=max(0,remain[i]-(9-n)*U[2]);
    int hi=min({remain[i],6-sum,U[2]});
    for(int v=lo;v<=hi;v++){
        int r=ord;
        if(i<5)r+=v*(1024+(1<<(8-2*i)));
        if(i==4&&(sum+v<lower||r>upper))continue;
        int off=(1<<n)+(1<<i);
        bool valid=true;
        for(int m=0;m<(1<<i);m++){
            int score=f[m+(1<<n)]+f[m+(1<<i)]-f[m]+v;
            if(score>U[1+sz[m+(1<<i)]]){valid=false;break;}
            f[off+m]=score;
        }
        if(!valid)continue;
        W[n][i]=W[i][n]=v;
        remain[i]-=v;
        fillrow(n,i+1,sum+v,r,lower,upper);
        remain[i]+=v;
    }
}
void extend(int n,int order){
    if(n==10){
        need(f[1023]==30,"degree sum");finished++;
        if(received)received(W);
        else if(D==5)d5();
        else throw runtime_error("uncovered graph "+encode(W,10));
        return;
    }
    int cross=0;
    for(int i=0;i<5;i++)cross+=remain[i];
    int minimum=(cross+9-n)/(10-n);
    if(E<10&&n==5)minimum=D+6-E;
    f[1<<n]=0;
    fillrow(n,0,0,0,minimum,order);
}
void stage(int e,int d){
    E=e;D=d;allowed=&by_level[{e,d}];
    U[5]=E;U[4]=D;
    for(int i:{3,2})U[i]=min(3*i-3,((10-i)*U[i+1]-6*i)/(8-i));
    for(int i=6;i<=10;i++)U[i]=6*(i-5)+U[10-i];
    fill(nodes,nodes+11,0);fill(hit,hit+11,0);finished=0;
    int legal=0,omitted=0;
    for(auto& s:five){
        W=parse(s,5);
        for(int i=0;i<5;i++)remain[i]=6;
        for(int m=1;m<32;m++){
            f[m]=0;
            for(int i=1;i<5;i++)if(m>>i&1)for(int j=0;j<i;j++)if(m>>j&1)f[m]+=W[i][j];
        }
        if(f[31]!=E)continue;
        bool ok=true;
        for(int m=1;m<32;m++)if(f[m]>U[sz[m]])ok=false;
        for(int i=0;i<5;i++){
            for(int j=0;j<5;j++)remain[i]-=W[i][j];
            if(remain[i]<0)ok=false;
        }
        if(!ok)continue;
        legal++;
        if(E>=10&&roots.count(s))continue;
        omitted++;
        rank0=rank5(W,id);
        extend(5,10000);
    }
    cout<<"E="<<E<<" U4="<<D<<" legal5="<<legal<<" checked5="<<omitted<<" graph_leaves="<<finished<<" hits6..10=";
    for(int i=6;i<=10;i++)cout<<hit[i]<<",";
    cout<<" candidates6..10=";
    for(int i=6;i<=10;i++)cout<<nodes[i]<<",";
    cout<<endl;
}
void generate5(){
    for(int z=0;z<(1<<20);z++){
        int t=z,s=0;
        for(int i=1;i<5;i++)for(int j=0;j<i;j++){s+=t%4;W[i][j]=W[j][i]=t%4;t/=4;}
        if(s<8||s>12)continue;
        auto p=id;uint64_t r=rank5(W,id);bool best=true;
        while(next_permutation(p.begin(),p.begin()+5))if(rank5(W,p)>r){best=false;break;}
        if(best)five.insert(encode(W,5));
    }
}
#ifndef NO_GRAPH_MAIN
int main(int argc,char** argv){
    try{
        need(argc>=2,"usage: graph_check roots.txt [E]");
        ifstream in(argv[1]);string s;
        while(in>>s){
            need(roots.insert(s).second,"duplicate root");
            if(s.size()==19){
                auto a=parse(s,6);Perm p=id;
                int e=0,d=-6;for(int i=1;i<6;i++)for(int j=0;j<i;j++){if(i<5)e+=a[i][j];d+=a[i][j];}
                auto& table=by_level[{e,d}];
                do{table.insert(pack6(a,p));}while(next_permutation(p.begin(),p.begin()+6));
            }else parse(s,5);
        }
        need(roots.count("1.11.110.1011.11001"),"missing D=5 root");
        for(int i=0;i<1024;i++)sz[i]=__builtin_popcount((unsigned)i);
        templates();generate5();
        cout<<"5-core representatives (before caps)="<<five.size()<<" D5 frame checks="<<frames<<endl;
        for(int e:{8,10,11,12,9})if(argc==2||stoi(argv[2])==e){
            for(int d=(e<10?(3*e+4)/5:min(9,(6*e-24)/4));d<=min(9,(6*e-24)/4);d++)stage(e,d);
        }
        cout<<"GRAPH COVER OK"<<endl;return 0;
    } catch(exception& e){cerr<<e.what()<<endl;return 1;}
}

#endif
