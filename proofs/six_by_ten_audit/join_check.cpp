#define NO_CUT_MAIN
#include "cuts.cpp"
#include <sstream>
Matches readmatch(const string& s,int n){
    istringstream in(s);
    vector<bool> seen(6*n);
    Matches v;int a,b;
    while(in>>a>>b){
        if(a<0||b<0||a>=6*n||b>=6*n||a/6==b/6||a%6==b%6||seen[a]||seen[b])throw runtime_error("invalid input");
        seen[a]=seen[b]=true;
        v.push_back({a,b});
    }
    if(int(v.size())!=3*n-2)throw runtime_error("wrong matching size");
    return v;
}

// Prove a factorization (1+t)*delta on the left, or delta*(1+t)
// on the right, with a known column difference t in the latter case.
bool factor(const Pres& s,int n){
    for(int dir=0;dir<=1;dir++){
        auto quotient=[&](int i,int j){
            string a=dir?inverse(s.x[i]):s.x[j];
            attach(a,dir?s.x[j]:inverse(s.x[i]));return a;
        };
        array<int,6> p={0,1,2,3,4,5};
        do{
            if(p[0]!=0&&p[1]!=0)continue;
            string t=quotient(p[0],p[1]);
            if(quotient(p[2],p[3])!=t||quotient(p[4],p[5])!=t)continue;
            if(!dir)return true;
            for(int i=6;i<6+n;i++)for(int j=6;j<6+n;j++)if(i!=j){
                string w=s.x[i];attach(w,inverse(s.x[j]));
                if(w==t)return true;
            }
        }while(next_permutation(p.begin(),p.end()));
    }
    return false;
}
bool strong(const Matches& v,int n,int tries,int budget){
    for(int k=0;k<tries;k++){
        Pres t;t.start(k%6,(k/6+3*k)%n);int size=v.size();
        for(int i=0;i<size;i++){
            int h=(i+(k/2)*7)%size;
            if(t.add(v[k%2?size-1-h:h],n))return true;
        }
        if(t.over(n)||factor(t,n)||cosets.rule(t,n,budget))return true;
        auto r=t.rows();
        if(__builtin_popcount(r)==2){
            for(auto& u:t.laws)for(auto& w:t.laws)if(&u!=&w){
                for(auto y:{w,inverse(w)})for(size_t i=0;i<u.size();i++)for(size_t j=0;j<w.size();j++){
                    string a=u.substr(i)+u.substr(0,i);
                    attach(a,y.substr(j)+y.substr(0,j));a=rel(a);
                    if(!(mask(a)&~r)&&domain(a,__builtin_ctz(r),31-__builtin_clz(r),4))return true;
                }
            }
        }
    }
    return false;
}
vector<int> spare(const Matches& a,int lo){
    set<int> used;
    for(auto e:a){used.insert(e.x);used.insert(e.y);}
    vector<int> left;
    for(int x=lo;x<lo+30;x++)if(!used.count(x))left.push_back(x);
    if(left.size()!=4)throw runtime_error("free endpoints");
    return left;
}
int close_cuts(){
    vector<Matches> halves;
    int pairs=0,assignments=0,passed=0,links=0,plus=0,extra=0,unresolved=0;
    for(int n:{3,4,5}){
        ifstream file("residual"+to_string(n)+".txt");
        if(!file)throw runtime_error("missing residual list");
        string s;int count=0,left=0;
        while(getline(file,s)){
            auto v=readmatch(s,n);count++;
            if(strong(v,n,12,1024))continue;
            left++;
            if(n!=5){print(cerr,v);throw runtime_error("small cut");}
            halves.push_back(v);
        }
        cout<<"k="<<n<<" checked="<<count<<" remaining="<<left<<endl;
    }
    for(auto& a:halves){
        auto x=spare(a,0);
        for(int i:x)for(int j:x)if(i<j&&i/6!=j/6&&i%6!=j%6){
            Matches v=a;v.push_back({i,j});plus++;
            if(!strong(v,5,12,512)){extra++;print(cerr,v);}
        }
    }
    cout<<"14 edges extensions="<<plus<<" undecided="<<extra<<endl;
    for(size_t i=0;i<halves.size();i++)for(size_t j=0;j<=i;j++){
        pairs++;
        auto freeA=spare(halves[i],0);
        array<int,6> p={0,1,2,3,4,5};
        do{
            assignments++;
            auto lift=[&](int x){return 30+6*(x/6)+p[x%6];};
            Matches v=halves[i];
            for(auto e:halves[j])v.push_back({lift(e.x),lift(e.y)});
            Pres t;t.start();bool bad=false;
            for(auto e:v)if(t.add(e,10)){bad=true;break;}
            if(bad||cosets.rule(t,10,128))continue;
            passed++;
            auto freeB=spare(v,30);
            do{
                bool ok=true;
                for(int k=0;k<4;k++)if(freeA[k]%6==freeB[k]%6)ok=false;
                if(!ok)continue;
                links++;Matches y=v;
                for(int k=0;k<4;k++)y.push_back({freeA[k],freeB[k]});
                Pres tt=t;
                for(int h=26;h<30;h++)if(tt.add(y[h],10)){ok=false;break;}
                if(!ok||strong(y,10,12,512))continue;
                unresolved++;print(cerr,y);
            }while(next_permutation(freeB.begin(),freeB.end()));
        }while(next_permutation(p.begin(),p.end()));
    }
    cout<<"half_pairs="<<pairs<<" permutations="<<assignments<<" passed="<<passed<<" legal_joins="<<links<<" unresolved="<<unresolved<<endl;
    if(extra||unresolved)return 1;
    cout<<"DENSE CUTS OK"<<endl;
    return 0;
}

#ifndef FOR_TERMINALS
int main(){return close_cuts();}
#endif
