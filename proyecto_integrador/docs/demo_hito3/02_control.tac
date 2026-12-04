i = 0
suma = 0
L1:
_t0 = i < 4
ifFalso _t0 goto L2
_t1 = i == 2
ifFalso _t1 goto L3
print 100
goto L4
L3:
_t2 = suma + i
suma = _t2
L4:
_t3 = i + 1
i = _t3
goto L1
L2:
print suma
