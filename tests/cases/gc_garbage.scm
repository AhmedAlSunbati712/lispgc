; makes far more garbage than the default heap holds, so the gc has to reclaim it
; while the list l and the closure add stay alive across every collection
(define l '(1 2 3 4 5))
(define (make-adder n) (lambda (x) (+ x n)))
(define add (make-adder 100))
(define (range a b) (if (< a b) (cons a (range (+ a 1) b)) '()))
(define (sum l) (if (null? l) 0 (+ (car l) (sum (cdr l)))))
(define (churn n) (if (= n 0) 'done (if (sum (range 0 30)) (churn (- n 1)) 'never)))
(churn 60)
(churn 60)
(churn 60)
(churn 60)
(churn 60)
l
(add 1)
(sum l)
