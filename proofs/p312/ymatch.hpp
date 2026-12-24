int Y[3][12],tag[3][12],starts[3];
long long finals=0,passed=0;
void matching(int t,int m){
    if(t==12){
        ++finals;
        Chart g;g.init(12);
        vector<W>S=R;
        for(auto&w:S)reverse(w.begin(),w.end());
        for(int i=0;i<3;i++)for(int j=0;j<len[i]+vl[i];j++){
            int b=starts[i],u=tag[i][j];W w=C[i][j];
            if(j>=len[i])w.insert(w.begin(),5);
            for(int l=w.size();l>0;l--){
               int a=w[l-1];
               if(l==1){g.link(b,a,u);break;}
               if(g.tab[b][a]<0){assert(g.n<210);int d=g.n++;g.link(b,a,d);}
               b=g.get(g.tab[b][a]);
            }
            if(!w.size())g.merge(b,u);
            if(g.bad)return;
        }
        W words[220];vector<int>Q={0};bool seen[220]={true};
        for(int j=0;j<Q.size();j++)for(int a=0;a<6;a++){
           int u=Q[j],v=g.tab[u][a];
           if(v<0)continue;
           v=g.get(v);W w=words[u];w.push_back(a);
           if(!seen[v]){seen[v]=true;Q.push_back(v);words[v]=w;}
           else if(!(a&1)){
               for(int z:reverseW(words[v]))w.push_back(z);
               w=reduced(w);if(!w.empty())S.push_back(w);
           }
        }
        for(int u=0;u<12;u++)assert(seen[u]);
        if(g.test(S,214)){
            passed++;
            set<string> rel;bool odd=false;
            for(auto w:S){
                string r;
                for(int a:w)r+="tTxXyY"[a];
                rel.insert(r);
                if((count(r.begin(),r.end(),'y')+count(r.begin(),r.end(),'Y'))%2)odd=true;
            }
            assert(odd);
            if(rel.count("xtxTTT")||rel.count("XtttXT")){
                assert(rel.count("tttYttyX")||rel.count("ttytxY"));
                central++;
            }else{
                assert(rel.count("XtxTTT")||rel.count("xtttXT")||rel.count("txtttX")||rel.count("XTxTTT"));
                assert(rel.count("ttytttY")||rel.count("ytttYTT")||rel.count("yXTxYTT"));
            }
        }
        return;
    }
    int i=0;while(i<2&&t>=starts[i+1])i++;
    int k=Y[i][t-starts[i]];
    for(int j=0;j<vl[k];j++)if(!(m>>(6*k+j)&1)&&Y[k][len[k]+j]==i){
       tag[k][len[k]+j]=t;
       matching(t+1,m|(1<<(6*k+j)));
    }
}
void finish(int m){
    int u=0;
    for(int i=0;i<3;i++){
       starts[i]=u;
       for(int j=0;j<len[i]+vl[i];j++){
            Y[i][j]=(i+1+(ex[i][j]^(m>>i&1)))%3;
            if(j<len[i])tag[i][j]=u++;
       }
    }
    for(int i=0;i<3;i++)for(int j=0;j<len[i];j++)for(int k=0;k<len[Y[i][j]];k++)
      if(Y[Y[i][j]][k]==i){matching(0,0);return;}
}
