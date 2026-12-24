from pathlib import Path
forms={
1196:['s','S','','St','t','tS'],
706:['t','ss','s','','St','T']
}
def word(a,i):
 labels=dict(s=1,S=-1,t=2,T=-2) if i==1196 else dict(t=1,T=-1,s=2,S=-2)
 return [len(a)]+[labels[x]for x in a]
def encode(i,A):
 return ' '.join(map(str,[i,2,1,0,0]+sum((word(x,i)for x in A+['']),[])))
assert [encode(i,A)for i,A in forms.items()]==Path('unrestricted.txt').read_text().splitlines()
a=[l.split()for l in Path('unrestricted.log').read_text().splitlines()]
assert len(a)==2 and all(v[0]==str(i) and v[1:3]==['2','1']and len(v)==9 and v[6:8]==['0','0'] for i,v in zip(forms,a))
print('verified 2 unrestricted inputs')

