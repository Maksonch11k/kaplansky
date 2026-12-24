import sys
cases = {
    # Two progressions with a common endpoint. Both steps start there
    # or the first ends there and the second starts there.
    1: ([(),(1,),(1,1),(2,),(2,2)], [(),(1,),(2,)]),
    2: ([(),(1,),(1,1),(2,),(2,2)], [(),(-1,),(2,)]),
    # Center of the first and beginning of the second.
    11: ([(),(1,),(-1,),(2,),(2,2)], [(),(1,),(2,)]),
    4: ([(),(1,),(1,1),(2,),(2,2)], [(),(-1,),(-2,)]),
    13: ([(),(1,),(-1,),(2,),(2,2)], [(),(1,),(-2,)]),
}
for i,(A,B) in cases.items():
    print(i,2,len(B),0,0,*[a for w in A+B for a in (len(w),*w)])
