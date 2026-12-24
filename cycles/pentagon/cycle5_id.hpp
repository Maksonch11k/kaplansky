#pragma once

// The return value names a proved word, never an ordinal in a search.
inline int forbiddenCycle5(int n, int m, int girth, int d, const int *raw) {
    if(n!=3 || d!=5 || girth!=5 || m<=0 || m>40)return 0;
    constexpr char labels[][11]={"0101010220","0101201021","0101210120"};
    constexpr int names[]={1,12,16};
    constexpr int bounds[]={40,36,40};
    for(int i=0;i<5;++i){
        if(raw[4*i]!=(i==4?0:i) || raw[4*i+1]!=(i==4?4:i+1))return 0;
    }
    for(int k=0;k<3;++k)if(m<=bounds[k]){
        int j=0;
        while(j<10 && raw[4*(j/2)+2+(j%2)]==labels[k][j]-'0')++j;
        if(j==10)return names[k];
    }
    return 0;
}
