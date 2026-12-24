// Check arbitrary completion of every 26-edge prefix, independent of graph choices in Fast5.
#define FOR_TERMINALS
#include "join_check.cpp"

#include <functional>
using Tally=array<uint64_t,8>;
Tally cnt{};
int prefix_count=0, prefix_closed=0;
// A word in labels (p,q) acts by b -> a_q^{-1} a_p b. A nontrivial cycle
// for this action would give torsion. Compose all partial maps in parallel.
bool periodic(const Matches& v){
    int step[36][10];
    for(auto& row:step)fill(row,row+10,-1);
    for(auto e:v){
        for(int pass=0;pass<2;pass++){
            int p=e.x%6,q=e.y%6,i=e.x/6,j=e.y/6;
            if(step[6*p+q][i]>=0)throw runtime_error("repeated cell");
            step[6*p+q][i]=j;swap(e.x,e.y);
        }
    }
    for(int s=0;s<10;s++)for(int t=s+1;t<10;t++){
        bool marked[10][10]{};
        vector<pair<int,int>> q={{s,t}};marked[s][t]=true;
        for(size_t h=0;h<q.size();h++){
            auto [i,j]=q[h];
            for(auto& row:step)if(row[i]>=0&&row[j]>=0){
                int a=row[i],b=row[j];
                if(a==t&&b==s)return true;
                if(!marked[a][b]){marked[a][b]=true;q.emplace_back(a,b);}
            }
        }
    }
    // More generally, find labels repeated 2..10 times on a simple cycle.
    for(int s=0;s<10;s++){
        array<int,10> path{};
        function<bool(int,int,int)> go=[&](int i,int mask,int h){
            for(int z=0;z<36;z++){
                int j=step[z][i];if(j<0||j<s)continue;
                path[h]=z;
                if(j==s){
                    for(int d=1;d*2<=h+1;d++)if((h+1)%d==0&&equal(path.begin()+d,path.begin()+h+1,path.begin()))return true;
                }else if(!(mask>>j&1)&&go(j,mask|(1<<j),h+1))return true;
            }
            return false;
        };
        if(go(s,1<<s,0))return true;
    }
    return false;
}
int classify(const Matches& v){
    Pres t;t.start();
    for(auto e:v)if(t.add(e,10))return 2;
    if(t.over(10))return 3;
    if(factor(t,10))return 4;
    if(cosets.rule(t,10,1024))return 5;
    if(strong(v,10,24,2048))return 6;
    if(periodic(v))return 1;
    return 7;
}
void complete(Matches& v,uint64_t unused,bool illegal){
    if(!unused){
        if(illegal){cnt[0]++;return;}
        int code=classify(v);cnt[code]++;
        if(code==7)print(cerr,v);
        return;
    }
    int a=__builtin_ctzll(unused);unused&=unused-1;
    for(uint64_t u=unused;u;u&=u-1){
        int b=__builtin_ctzll(u);
        v.push_back({a,b});complete(v,unused^(1ULL<<b),illegal||a/6==b/6||a%6==b%6);
        v.pop_back();
    }
}
int main(int argc,char** argv){
    ifstream in(argc>1?argv[1]:"cases26.txt");
    string s;
    while(getline(in,s)){
        istringstream row(s);Matches m;
        uint64_t free=(1ULL<<60)-1;
        for(int h=0;h<26;h++){
            int a,b;
            if(!(row>>a>>b)||a<0||b<0||a>=60||b>=60||a/6==b/6||a%6==b%6||!(free>>a&1)||!(free>>b&1))
                throw runtime_error("invalid prefix");
            free^=(1ULL<<a)|(1ULL<<b);m.push_back({a,b});
        }
        string junk;if(row>>junk)throw runtime_error("extra data");
        prefix_count++;
        if(classify(m)!=7)prefix_closed++;
        complete(m,free,false);
    }
    uint64_t total=accumulate(cnt.begin(),cnt.end(),uint64_t(0));
    cout<<"prefixes="<<prefix_count<<" refuted_before_completion="<<prefix_closed<<" total="<<total<<" illegal="<<cnt[0]
        <<" periodic="<<cnt[1]<<" equations="<<cnt[2]<<" overlap="<<cnt[3]<<" factor="<<cnt[4]
        <<" cosets="<<cnt[5]<<" alternative_presentations="<<cnt[6]<<" unresolved="<<cnt[7]<<endl;
    if(prefix_count!=80||total!=8400||cnt[7])return 1;
    cout<<"TERMINALS OK"<<endl;
    return 0;
}
