for i,extra in [(0,(1,1)),(10,(-1,))]:
 A=[(),(1,),extra,(2,),(2,2)]
 print(i,2,1,0,0,*[a for w in A+[()] for a in (len(w),*w)])
