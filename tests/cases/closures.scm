; lambdas capture the env they were made in
((lambda (a b) b) 1 2)
(define (make-adder n) (lambda (x) (+ x n)))
(define add5 (make-adder 5))
(add5 10)
((make-adder 1) 2)
(define (twice f x) (f (f x)))
(twice add5 0)
; a parameter hides the global with the same name without changing it
(define a 100)
(define (shadow a) a)
(shadow 3)
a
