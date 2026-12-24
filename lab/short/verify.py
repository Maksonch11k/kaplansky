"""Run from the root of Turbo with Python 3 and a C++17 compiler."""
from pathlib import Path
import tempfile,subprocess,sys,os
root=Path(__file__).resolve().parent
s=Path('native/kap_engine.hpp').read_text(encoding='utf-8')
header=s[s.index('struct Word {'):s.index('    static bool duplicates')].replace('class Engine {','struct Engine {')
methods=s[s.index('    static bool simple(Word w)'):s.index('public:\n    bool localSolvable()')]
ref=(root/'reference.hpp').read_text(encoding='utf-8')
with tempfile.TemporaryDirectory() as work:
    wd=Path(work)
    (wd/'comparison.hpp').write_text(header+methods+ref+'};\n',encoding='utf-8')
    exe=wd/('check.exe' if os.name=='nt' else 'check')
    flags=['-O2','-std=c++17','-I',work]
    if os.name=='nt':flags.append('-static')
    if '--asan' in sys.argv:flags.extend(['-fsanitize=address,undefined','-fno-sanitize-recover=all'])
    subprocess.run([os.environ.get('CXX','g++'),*flags,str(root/'check.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
