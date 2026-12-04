x = 5
_t0 = x < 3
ifFalso _t0 goto L1
goto L2
L1:
print 0
L2:
_t1 = x > 3
ifFalso _t1 goto L3
_t2 = x == 5
ifFalso _t2 goto L4
print 1
goto L5
L4:
print 2
L5:
L3:
