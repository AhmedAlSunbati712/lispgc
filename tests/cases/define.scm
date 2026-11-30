; define binds names in the global env, redefining overwrites
(define x 5)
x
(define x 6)
x
(define y (if x 'yes 'no))
y
(define (id a) a)
(id 'hello)
