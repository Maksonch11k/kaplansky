A=["","B","BBB","bba","a","ab","aBB"]
B=["","b","bb","BBB","Abbab"]
R=["BAbbabABBa"]
for k in [5]:
 print(k,2,k,0,0,*[a for w in A+B[:k]+R for a in (len(w),*[1 if c=="a"else -2 if c=="b"else -1 if c=="A"else 2 for c in w])])
