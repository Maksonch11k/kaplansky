    bool linear(int m)const{
        if(rows<3||m<3||m>24||rows>16||cols<m||used<rows+2)return false;
        // Every normalized member contributes a singleton for each
        // difference that has no other representation. Two singleton
        // classes already preclude selecting this member.
        auto freeSide=[&](int side,int count){
            for(int i=0;i<count;++i){
                int unique=0;
                for(int j=0;j<count;++j)if(i!=j){
                    int a=symbol(side,side?j:i),b=symbol(side,side?i:j);
                    if(items[items[index(a,b)].parent].size==1&&++unique>=2)break;
                }
                if(unique<2)return true;
            }
            return false;
        };
        if(!freeSide(1,m)||!freeSide(0,rows))return false;
        // At these dimensions, the normalized index uses at most
        // 2*(16+24)-3 coordinates. Never combine unrelated elements.
        struct Bin{int idx; uint64_t row;};
        Bin seen[16*15+24*23]; int k=0;
        for(int side=0;side<2;++side){
            int count=side?m:rows;
            for(int i=0;i<count;++i)for(int j=0;j<count;++j)if(i!=j){
                int a=symbol(side,side?j:i),b=symbol(side,side?i:j);
                int tag=items[index(a,b)].parent;
                if(tag==items[0].parent)return true;
                seen[k++]={tag,1ull<<((side?rows:0)+i)};
            }
        }
        std::sort(seen,seen+k,[](auto x,auto y){return x.idx<y.idx;});
        Linear64 z;z.start(rows,m);
        for(int i=0;i<k;){
            auto r=seen[i++];
            while(i<k&&seen[i].idx==r.idx)r.row^=seen[i++].row;
            z.add(r.row);
        }
        bool cut=z.rejects();
        return cut;
    }
