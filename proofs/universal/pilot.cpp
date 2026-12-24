#define main notused
#include "gen.cpp"
#undef main
struct Shape{
 int n,m,k=0;int l[7],a[7],b[7];
 bool read(){
  if(!(cin>>n>>m))return false;
  for(int i=0;i<n;i++){cin>>l[i]>>a[i]>>b[i];k+=l[i];}
  return true;
 }
};
struct Check{
 Table z;
 int t,x;
 int B[12],Y[12],C[12],V[12],from[24],next[24],off,used;
 void edge(int &e,int i,int j){
   int g=z.l(i,j);if(e<0)e=g;else z.add(e,g);
 }
 void add(const Shape& s,int g){
   int n=s.n,m=s.m,j=off+2*n;
   for(int i=off;i<off+s.k+n;i++){from[i]=g;next[i]=-2;}
   for(int i=0;i<2*n;i++){
     next[off+i]=-1;
     if(i+1!=m&&i+1!=2*n){edge(x,off+i,off+i+1);next[off+i]=off+i+1;}
   }
   for(int i=0;i<n;i++){
     int p=off+s.a[i];
     for(int r=1;r<=s.l[i];r++){
        int q=r==s.l[i]?off+s.b[i]:j++;
        C[used++]=p;edge(t,p,q);p=q;
     }
   }
   V[4*g]=off;V[4*g+1]=off+m;
   V[4*g+2]=off+m-1;V[4*g+3]=off+2*n-1;
   off=j;
 }
 bool init(const Shape& a,const Shape& b,const Shape& c){
   int n=12+a.n+b.n+c.n;
   x=t=-1;off=used=0;
   z.init(n);add(a,0);add(b,1);add(c,2);assert(off==n);
   if(!z.solve())return false;
   x=z.root(x);t=z.root(t);
   if(x==t)return false;
   for(int i=0;i<n;i++)if(next[i]!=-2)for(int j=0;j<n;j++)
     if(next[j]!=-2&&z.root(z.l(i,j))==x&&j!=next[i])return false;
   return true;
 }
};

struct Solver:Check{
 Table depth[13];long levels[13]={},tests[13]={},last=0;
 int order[12]={};
 bool valid(Table& r,int a,int b){
  int T=r.root(t),X=r.root(x);
  if(T==X)return false;
  for(int j=r.root(X);j>=0;j=r.d[j].next){
    int u=j/r.n,v=j%r.n;
    if(next[u]!=-2&&next[v]!=-2&&next[u]!=v)return false;
  }
  return true;
 }
 void dfs(int n,int mask,int Z,int Y){
    ++levels[n];if(n==12){++last;return;}
    int u=C[order[n]],g=from[u];auto &r=depth[n+1];
    for(int m=mask&~(15<<(4*g));m;m&=m-1){
      int j=__builtin_ctz(m),v=V[j],a=Z,b=Y;
      ++tests[n];
      r.n=z.n;r.E=z.E;r.steps=0;
      memcpy(r.d,depth[n].d,2*z.E*sizeof(Table::Node));
      int &k=j&2?b:a;
      int e=r.l(u,v);
      if(k<0)k=e;
      else{
       r.add(e,k);if(!r.solve(from)||!valid(r,a,b))continue;
      }
      dfs(n+1,mask^(1<<j),a,b);
    }
 }
 void run(){
   iota(order,order+12,0);
   int freq[3]={};for(int c:C)freq[from[c]]++;
   stable_sort(order,order+12,[&](int a,int b){return freq[from[C[a]]]>freq[from[C[b]]];});
   depth[0]=z;
   dfs(0,4095,-1,-1);
 }
};
int main(int argc,char**argv){
 vector<Shape> f;while(1){Shape s;if(!s.read())break;f.push_back(s);}
 int c[10]={};Solver z;
 ifstream in(argv[1]);int n,i,j,l,k=0;long cnt=0;
 while(in>>n>>i>>j>>l){if(k%500==0)cerr<<"progress "<<k<<" "<<z.last<<endl;
   if(k++%atoi(argv[2]))continue;
   assert(z.init(f[i],f[j],f[l]));
   for(int q=0;q<z.z.E;q++){
     for(int d=z.z.d[q].next;d>=0;d=z.z.d[d].next){
       assert((z.from[q/z.z.n]==z.from[q%z.z.n])==(z.from[d/z.z.n]==z.from[d%z.z.n]));
     }
   }
   auto a=z.last;
   z.run();if(z.last>a){cnt++;cout<<i<<" "<<j<<" "<<l<<" "<<z.last-a<<"\n";}
 }
 for(int n=0;n<13;n++)cerr<<n<<" "<<z.levels[n]<<" "<<z.tests[n]<<endl;
 cerr<<"positive "<<cnt<<endl;
}
