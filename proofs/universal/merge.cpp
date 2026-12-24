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
int main(){
 vector<Shape> f;while(1){Shape s;if(!s.read())break;f.push_back(s);}
 int c[10]={};Check z;
 int k[10]={};
 for(int i=0;i<f.size();i++)for(int j=i;j<f.size();j++)if(f[i].k+f[j].k<12)for(int l=j;l<f.size();l++){
   auto&a=f[i];auto&b=f[j];auto&d=f[l];
   if(a.k+b.k+d.k!=12)continue;
   int n=a.n+b.n+d.n;
   if(n<6||n>8)continue;
   ++k[n];
   if(!z.init(a,b,d))continue;
   ++c[n];cout<<n<<" "<<i<<" "<<j<<" "<<l<<"\n";
 }
 for(int n=6;n<=8;n++)cerr<<n<<" "<<k[n]<<" "<<c[n]<<endl;
}
