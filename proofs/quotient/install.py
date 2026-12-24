"""Build only in the isolated native copy under this directory."""
from pathlib import Path
from shutil import copytree,copy2
p=Path(__file__).resolve().parent
src=p.parents[1]/'native'
dst=p/'native'
copytree(src,dst,dirs_exist_ok=True,ignore=lambda root,files:{x for x in files if x.endswith('.node')})
copy2(p/'quotient64.hpp',dst)
f=dst/'addon.cpp'
s=f.read_text()
assert '#include "polynomial.hpp"' in s
f.write_text(s.replace('#include "polynomial.hpp"','#include "polynomial.hpp"\n#include "quotient64.hpp"'))
f=dst/'walk.hpp'
s=f.read_text()
a='        if(kap::ShiftTest::reject(n,m,k,test))'
assert s.count(a)==1
f.write_text(s.replace(a,'''#ifdef KAP_DERIVED_BOUNDS64
        if((n==6&&m==12)||(n==7&&m==10)){
#ifdef KAP_VERIFIED_FIVE12
            constexpr bool five=true;
#else
            constexpr bool five=false;
#endif
            if(kap::Quotient64::hit(test.rows(),n,test.columns(),k,m,false,five)||
               kap::Quotient64::hit(test.rows(),n,test.columns(),k,m,true,five)){
                fullWidth=m;wide=0;return true;
            }
        }
#endif
'''+a))
