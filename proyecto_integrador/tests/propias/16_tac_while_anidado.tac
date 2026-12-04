i = 0
L1:
_t0 = i < 2
ifFalso _t0 goto L2
j = 0
L3:
_t1 = j < 2
ifFalso _t1 goto L4
_t2 = i * 10
_t3 = _t2 + j
print _t3
_t4 = j + 1
j = _t4
goto L3
L4:
_t5 = i + 1
i = _t5
goto L1
L2:
