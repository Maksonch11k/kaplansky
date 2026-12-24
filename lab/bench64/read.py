import json,sys
keys='which size w min pass occupied threadCPU nativePct setup restore waiting boundary saveWait reduceWait mainSQL lag startPending endPending queuePeak batchPeak saturated checks'.split()
print(*keys)
for name in sys.argv[1:]:
 for line in open(name):
  a=json.loads(line)
  assert abs(a['pool']-a['workers']-a['boundary']-a['waiting'])<.1
  assert abs(a['waiting']-a['incoming']-a['dispatch']-a['transit'])<.1
  assert a['saveWait']+a['reduceWait']<=a['waiting']+.1
  print(*(a[k] for k in keys))
