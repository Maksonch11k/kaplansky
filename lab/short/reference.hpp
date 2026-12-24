    bool reference(Word w) {
        for(int depth=0;depth<=8;depth++){
            if(simple(w))return true;
            int counts[2]={},pairs[2]={};
            int prev=w[w.n-1];
            for(int x:w){
                ++counts[std::abs(x)-1];
                if(std::abs(prev)!=std::abs(x)){
                    // a,-b and b,-a have the same sign product.
                    ++pairs[(prev<0)==(x<0)];
                }
                prev=x;
            }
            if(counts[0]<=1||counts[1]<=1)return true;
            if(depth==8)return false;
            // Each crossing contributes to one move per direction only
            // if the positive a is on the correct side. Count explicitly.
            int win=0,a=0,b=0;
            for(int u:{1,2})for(int sign:{1,-1}){
                if(pairs[sign<0]*2<=counts[u-1])continue;
                int v=sign*(3-u),cross=0,prior=w[w.n-1];
                for(int x:w){cross+=(prior==u&&x==-v)||(prior==v&&x==-u);prior=x;}
                int gain=2*cross-counts[u-1];
                if(gain>win){win=gain;a=u;b=v;}
            }
            if(!win)return false;
            begin();
            for(int x:w){
                if(x==-a)push(-b);
                push(x);
                if(x==a)push(b);
            }
            w=primitive(end());
            if(!w.n)return false;
        }
        return false;
    }
