; self evaluating values, quote and if
42
-7
()
t
'foo
'(a b c)
'(a (b . c) d)
(quote (1 2))
(if t 1 2)
(if '() 1 2)
(if '() 1)
(if 0 'yes 'no)
