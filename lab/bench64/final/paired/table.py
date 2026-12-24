import json,sys,statistics
rows=[json.loads(l)for g in sys.argv[1:]for l in open(g)]
for k in sorted(set((x['size'],x['pass'],x['which'])for x in rows)):
 a=[x for x in rows if (x['size'],x['pass'],x['which'])==k]
 print(k,len(a),' '.join(f"{n}={statistics.mean(x[n] for x in a):.2f}" for n in ('occupied','saveWait','reduceWait','waiting','lag','savePeak','threadCPU','checks','endPending','tail')))
