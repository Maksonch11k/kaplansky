from pathlib import Path
import concurrent.futures,sys,subprocess,os,time
worker,inp,log,n,sec=sys.argv[1:]
def run(row):
   i=row.split()[0];start=time.monotonic()
   try:
    p=subprocess.run([worker],text=True,input=row+'\n',capture_output=True,env={**os.environ,'SEC':sec},timeout=4*int(sec)+10)
    if p.returncode==0 or p.returncode==2:
       return p.stdout.strip()
    return i+' error '+repr(p.stderr[-200:])
   except subprocess.TimeoutExpired:return i+' timed'
with concurrent.futures.ThreadPoolExecutor(int(n)) as ex,open(log,'w')as f:
 futures=[ex.submit(run,row)for row in Path(inp).read_text().splitlines()]
 for task in concurrent.futures.as_completed(futures):
    print(task.result(),file=f,flush=True)

