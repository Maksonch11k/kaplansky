import json,sys
for f in sys.argv[1:]:
 t=json.load(open(f));a=t['begin']
 print(f)
 for e in t['events']:
  if e['kind']!='save':continue
  start=e['begin']
  print(round(start-a),round(e['end']-start),round(e['sql']), [(p['tid'],round(start-p['send']),round(start-p['end'])) for p in t['log'] if p['send']<start<p['recv']])
