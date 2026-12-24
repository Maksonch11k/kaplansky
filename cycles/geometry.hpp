    int family=0;
    uint64_t byGraph=0;
    static int tagId(const string& s){
        const char* ids[]={"","0102120313","010212030434","010213230434","010212031434","01021203143545","01021323041545"};
        for(int i=1;i<=6;++i)if(s==ids[i])return i;
        return 0;
    }
    bool triangle(int a)const{
        for(auto q=adj[a];q;q&=q-1)if(adj[__builtin_ctzll(q)]&adj[a])return true;
        return false;
    }
    bool prior(int i,int j,int second)const{
        if(family<2)return false;
        int other=second>=0?second/n:j;
        if(family==5){
            auto u=(adj[0]|adj[1]|adj[2])&~7ull;
            if(second>=0){
                if((i<3&&other<3)||(i<3&&(u>>other&1))||(other<3&&(u>>i&1)))return true;
            }else{
                if((u>>i&1)&&(u>>j&1))return true;
                if(i<3&&((u>>j&1)||(u&adj[j])))return true;
                if(j<3&&((u>>i&1)||(u&adj[i])))return true;
            }
        }
        if(second>=0)return family>=4&&__builtin_popcountll(adj[i]&adj[other])>=2;
        uint64_t common=adj[i]&adj[j];
        if(common){
            if(family==6||__builtin_popcountll(common)>=2)return true;
            int k=__builtin_ctzll(common);
            if(family>=3){if(triangle(i)||triangle(j)||triangle(k))return true;}
            else if((adj[i]&adj[k])||(adj[j]&adj[k]))return true;
        }
        if(family>=4){
            for(auto q=adj[i];q;q&=q-1)
                if(__builtin_popcountll(adj[__builtin_ctzll(q)]&adj[j])>=2)return true;
            for(auto q=adj[j];q;q&=q-1)
                if(__builtin_popcountll(adj[__builtin_ctzll(q)]&adj[i])>=2)return true;
        }
        return false;
    }
