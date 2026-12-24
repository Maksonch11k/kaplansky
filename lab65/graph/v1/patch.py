p='native/walk.hpp'
s=open('../../dense_6x10/general_turbo64_lab/'+p).read().replace('class Walk {','#include "induce.hpp"\nclass Walk {')
s=s.replace('else if(!coverage.reject(b,n,m,active,depth,first,state))return false;', '''else if(!coverage.reject(b,n,m,active,depth,first,state)){
            if(n<6||n>7||b.r!=2||active!=m||b.words.size()!=size_t(n+m))return false;
            GraphInduce g;
            bool r=g.reject(b,n,m,ctx.charts,ctx.equations,[&](kap::Word u,kap::Word v,kap::EquationCache::Key key){
                kap::Engine::Basis mini; mini.r=2;mini.words.push_back(u);
                return probe(mini,v,&key);
            });
            std::fprintf(stderr,"I %d %d %d %d %d %d\\n",n,depth,r,g.steps,g.tests,g.reason);
            if(!r)return false;
        }''')
open(p,'w').write(s)
