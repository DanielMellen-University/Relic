# std/math

Rounding, roots, angles and whole-number helpers. `use std/math`.

`pi` and `e` are float constants. Printing them shows 15 digits: `3.14159265358979` and `2.71828182845905`. [constants.relic](../../examples/ref/math/constants.relic) prints both, and `cos(pi)`, which is `-1.0`.

## std/math

### Size and comparison

`abs` is never negative. `min` and `max` use `<`, so they take anything that compares, including strings. `clamp(x, lo, hi)` is `min(max(x, lo), hi)`. `sign` is `-1`, `0` or `1`.

`abs(-3)` → `3`

`abs(2.5)` → `2.5`

`min(3, 1)` → `1`

`min("b", "a")` → `"a"`

`max(3, 1)` → `3`

`clamp(-5, 0, 10)` → `0`

`clamp(15, 0, 10)` → `10`

`sign(-4)` → `-1`

`sign(0)` → `0`

`sign(0.5)` → `1`

### Rounding

`floor` goes down, `ceil` goes up, `round` takes halves up (`round(-2.5)` is `-2`), and `trunc` drops the fraction toward 0. An int comes back as an int. nan, an infinity, or a float past the int range is an error.

`floor(2.9)` → `2`

`floor(-2.1)` → `-3`

`ceil(2.1)` → `3`

`ceil(-2.1)` → `-2`

`round(2.5)` → `3`

`round(-2.5)` → `-2`

`trunc(-2.7)` → `-2`

`trunc(2.7)` → `2`

`is_whole` is true for an int, or a float with nothing after the point.

`is_whole(2)` → `true`

`is_whole(2.0)` → `true`

`is_whole(2.5)` → `false`

### Roots, powers, angles

`sqrt`, `pow`, `sin`, `cos`, `exp` and `log` return floats. Outside the domain of `sqrt` and `log` the result is nan or an infinity, not an error. `sin` and `cos` take radians. `radians` and `degrees` convert.

`sqrt(4)` → `2.0`

`sqrt(0)` → `0.0`

`sqrt(2)` → `1.4142135623731`

`pow(2, 10)` → `1024.0`

`pow(2, -1)` → `0.5`

`pow(3, 2)` → `9.0`

`sin(0)` → `0.0`

`cos(0)` → `1.0`

`cos(math.pi)` → `-1.0`

`exp(0)` → `1.0`

`log(1)` → `0.0`

`radians(0)` → `0.0`

`radians(180)` → `3.14159265358979`

`degrees(0)` → `0.0`

`degrees(math.pi)` → `180.0`

### Numbers as text

`fixed(x, places)` writes `x` with exactly `places` digits after the point, from 0 to 15. Use it for money, sizes and frame times. An int is exact. A float rounds its exact value, with halves away from 0, so a float a little under the decimal it was written as rounds down. A result of 0 has no minus sign. [fixed.relic](../../examples/ref/math/fixed.relic) prints a few amounts.

`fixed(3.14159, 2)` → `"3.14"`

`fixed(2, 1)` → `"2.0"`

`fixed(0.125, 2)` → `"0.13"`

`fixed(2.675, 2)` → `"2.67"`

`fixed(-0.001, 2)` → `"0.00"`

`fixed(9.9999, 3)` → `"10.000"`

`hex(n)` writes an int in base 16, lower case, with no `0x`. Every int works, `-2^63` too. `num("0x" + hex(n))` gives `n` back for `n` from 0 up. [hex.relic](../../examples/ref/math/hex.relic) prints a colour as hex.

`hex(255)` → `"ff"`

`hex(-255)` → `"-ff"`

`hex(0)` → `"0"`

### Whole numbers and distance

`gcd` and `lcm` want ints and are never negative. `gcd(0, 0)` is 0. `lcm` is 0 when either argument is 0. `is_even` and `is_odd` want ints. `lerp(a, b, t)` is `a + (b - a) * t` and is not clamped. `hypot(x, y)` is the distance from the origin. `dist` is the distance between two points.

`gcd(12, 8)` → `4`

`gcd(-12, 8)` → `4`

`gcd(0, 0)` → `0`

`lcm(4, 6)` → `12`

`lcm(0, 5)` → `0`

`is_even(4)` → `true`

`is_even(-3)` → `false`

`is_odd(-3)` → `true`

`lerp(0, 10, 0)` → `0`

`lerp(0, 10, 1)` → `10`

`lerp(0, 10, 0.5)` → `5.0`

`hypot(3, 4)` → `5.0`

`dist(0, 0, 3, 4)` → `5.0`

`dist(1, 1, 1, 1)` → `0.0`

### div_floor

`div_floor(a, b)` is `a / b` rounded down, as an int, for every int. `/` gives a float, and past 2^53 that float is not exact.

`div_floor(7, 3)` → `2`

`div_floor(-7, 3)` → `-3`

`div_floor(7, -3)` → `-3`

`div_floor(-7, -3)` → `2`

### factorial

`factorial(n)` is `n!` for an int `n` from 0 to 20. `0!` is 1. `21!` does not fit in an int.

`factorial(0)` → `1`

`factorial(5)` → `120`

`factorial(20)` → `2432902008176640000`

### comb

`comb(n, k)` is the binomial coefficient `C(n, k)`. `n` is 0 or more and `k` is from 0 to `n`. A result that does not fit is an error.

`comb(10, 3)` → `120`

`comb(5, 0)` → `1`

`comb(66, 33)` → `7219428434016265740`

### is_prime

`is_prime(n)` is whether an int is prime. Negative numbers, 0 and 1 are not. The test is Miller-Rabin with a fixed set of bases that is enough for every int, so it does not search up to the square root.

`is_prime(2)` → `true`

`is_prime(97)` → `true`

`is_prime(9)` → `false`

`is_prime(1)` → `false`

### log10

`log10(x)` is the base-10 logarithm. Outside the domain it is `nan` or `-inf`, as `log` is, not an error.

`log10(1)` → `0.0`

### is_finite

`is_finite(x)` is true for an int, or a float that is not `nan` and not an infinity.

`is_finite(1)` → `true`

`is_finite(1.5)` → `true`

### is_nan

`is_nan(x)` is true only for `nan`. An infinity is not `nan`.

`is_nan(1)` → `false`

### is_inf

`is_inf(x)` is true for `+inf` and `-inf`. `nan` is not an infinity.

`is_inf(1)` → `false`

### approx

`approx(a, b, eps)` is whether `a` and `b` differ by at most `eps`. `eps` must be finite and 0 or more. `nan` is never close, and neither is an infinity.

`approx(1, 1, 0)` → `true`

`approx(1, 2, 0.5)` → `false`

### fract

`fract(x)` is the fractional part of `x` in the range from 0 up to but not including 1, `x - floor(x)`. An int is `0.0`. A float at 2^53 or past has no bits left for a fraction, so it is `0.0` too.

`fract(2.75)` → `0.75`

`fract(-1.25)` → `0.75`

`fract(4)` → `0.0`

### tan

`tan(x)` is the tangent of an angle in radians, `sin(x) / cos(x)`.

`tan(0)` → `0.0`

Program: [tan.relic](../../examples/ref/math/tan.relic).

### log2

`log2(x)` is the logarithm base 2. Outside the domain it is nan or -inf, as `log` is, not an error.

`log2(1)` → `0.0`

`log2(8)` → `3.0`

`log2(0.5)` → `-1.0`

Program: [log2.relic](../../examples/ref/math/log2.relic).

### cbrt

`cbrt(x)` is the real cube root. A negative number gives a negative result.

`cbrt(0)` → `0.0`

`cbrt(8)` is 2, and `cbrt(-8)` is -2, to within a tiny rounding error of `host_pow`.

Program: [cbrt.relic](../../examples/ref/math/cbrt.relic).

### clamp01

`clamp01(x)` is `x` limited to the range 0 to 1, as floats.

`clamp01(-2)` → `0.0`

`clamp01(0.3)` → `0.3`

`clamp01(2)` → `1.0`

Program: [clamp01.relic](../../examples/ref/math/clamp01.relic).

### invlerp

`invlerp(a, b, x)` is how far `x` is from `a` to `b`, as a fraction: 0 when `x` is `a`, and 1 when `x` is `b`. `a` and `b` must not be equal.

`invlerp(0, 10, 5)` → `0.5`

`invlerp(0, 10, 0)` → `0.0`

Program: [invlerp.relic](../../examples/ref/math/invlerp.relic).

### remap

`remap(x, a, b, c, d)` maps `x` from the range `a` to `b` into the range `c` to `d`. `a` and `b` must not be equal. Values outside `a` to `b` go past `c` to `d`, as `lerp` does.

`remap(5, 0, 10, 0, 100)` → `50.0`

Program: [remap.relic](../../examples/ref/math/remap.relic).

### smoothstep

`smoothstep(edge0, edge1, x)` is 0 when `x` is at or below `edge0`, 1 when `x` is at or past `edge1`, and a smooth cubic in between. The two edges must not be equal.

`smoothstep(0, 1, 0)` → `0.0`

`smoothstep(0, 1, 1)` → `1.0`

`smoothstep(0, 1, 0.5)` → `0.5`

Program: [smoothstep.relic](../../examples/ref/math/smoothstep.relic).

### is_power_of_two

`is_power_of_two(n)` is true for a positive int that is a power of two: 1, 2, 4, 8, and so on. 0 and negatives are false.

`is_power_of_two(8)` → `true`

`is_power_of_two(3)` → `false`

`is_power_of_two(0)` → `false`

Program: [is_power_of_two.relic](../../examples/ref/math/is_power_of_two.relic).

### next_pow2

`next_pow2(n)` is the smallest power of two that is `n` or more. `n` must be an int, 1 or more.

`next_pow2(3)` → `4`

`next_pow2(8)` → `8`

Program: [next_pow2.relic](../../examples/ref/math/next_pow2.relic).

### fib

`fib(n)` is the nth Fibonacci number: `fib(0)` is 0, `fib(1)` is 1, and each after that is the sum of the two before it. `n` must be an int, 0 or more, and small enough that the result fits in an int.

`fib(0)` → `0`

`fib(10)` → `55`

Program: [fib.relic](../../examples/ref/math/fib.relic).

### triangular

`triangular(n)` is the nth triangular number, `n * (n + 1) / 2`. `n` must be an int, 0 or more.

`triangular(0)` → `0`

`triangular(7)` → `28`

Program: [triangular.relic](../../examples/ref/math/triangular.relic).

### is_square

`is_square(n)` is true when `n` is an int 0 or more that is the square of an int. A negative int is false.

`is_square(9)` → `true`

`is_square(8)` → `false`

`is_square(0)` → `true`

Program: [is_square.relic](../../examples/ref/math/is_square.relic).

### is_positive

`is_positive(x)` is true when `x` is greater than 0. `nan` is false, and so is 0.

`is_positive(1)` → `true`

`is_positive(0)` → `false`

`is_positive(-1)` → `false`

Program: [is_positive.relic](../../examples/ref/math/is_positive.relic).

### is_negative

`is_negative(x)` is true when `x` is less than 0. `nan` is false, and so is 0.

`is_negative(-1)` → `true`

`is_negative(0)` → `false`

`is_negative(1)` → `false`

Program: [is_negative.relic](../../examples/ref/math/is_negative.relic).

### is_zero

`is_zero(x)` is true when `x` is 0 or 0.0. `nan` is false.

`is_zero(0)` → `true`

`is_zero(1)` → `false`

Program: [is_zero.relic](../../examples/ref/math/is_zero.relic).

### positive_mod

`positive_mod(a, b)` is the remainder of `a` divided by `b`, in the range from 0 up to but not including `b`. `b` must be greater than 0. A negative `a` still gives a non-negative result, unlike the built-in `%`.

`positive_mod(7, 3)` → `1`

`positive_mod(-7, 3)` → `2`

`positive_mod(3, 3)` → `0`

Program: [positive_mod.relic](../../examples/ref/math/positive_mod.relic).

### copysign

`copysign(x, y)` is the magnitude of `x` with the sign of `y`. A `y` of 0 gives a non-negative result.

`copysign(3, -1)` → `-3`

`copysign(-3, 1)` → `3`

`copysign(3, 0)` → `3`

Program: [copysign.relic](../../examples/ref/math/copysign.relic).

### in_range

`in_range(x, lo, hi)` is true when `x` is at least `lo` and at most `hi`, inclusive.

`in_range(5, 1, 10)` → `true`

`in_range(0, 1, 10)` → `false`

`in_range(1, 1, 10)` → `true`

Program: [in_range.relic](../../examples/ref/math/in_range.relic).

### manhattan

`manhattan(x1, y1, x2, y2)` is `|x2 - x1| + |y2 - y1|`.

`manhattan(0, 0, 3, 4)` → `7`

Program: [manhattan.relic](../../examples/ref/math/manhattan.relic).

### chebyshev

`chebyshev(x1, y1, x2, y2)` is the larger of `|x2 - x1|` and `|y2 - y1|`.

`chebyshev(0, 0, 3, 4)` → `4`

Program: [chebyshev.relic](../../examples/ref/math/chebyshev.relic).

### midpoint

`midpoint(a, b)` is `a` plus half the difference from `a` to `b`, as a float.

`midpoint(0, 10)` → `5.0`

`midpoint(2, 3)` → `2.5`

Program: [midpoint.relic](../../examples/ref/math/midpoint.relic).

### divisors

`divisors(n)` is the positive divisors of `n`, in rising order, including 1 and `n`. `n` must be an int, 1 or more.

`divisors(6)` → `[1, 2, 3, 6]`

`divisors(1)` → `[1]`

`divisors(9)` → `[1, 3, 9]`

Program: [divisors.relic](../../examples/ref/math/divisors.relic).

### prime_factors

`prime_factors(n)` is the prime factors of `n`, in rising order, each as many times as it divides `n`. `n` must be an int, 1 or more. 1 gives `[]`.

`prime_factors(12)` → `[2, 2, 3]`

`prime_factors(13)` → `[13]`

`prime_factors(1)` → `[]`

Program: [prime_factors.relic](../../examples/ref/math/prime_factors.relic).

### next_prime

`next_prime(n)` is the least prime strictly greater than `n`. `n` must be an int.

`next_prime(8)` → `11`

`next_prime(2)` → `3`

`next_prime(1)` → `2`

Program: [next_prime.relic](../../examples/ref/math/next_prime.relic).

### is_coprime

`is_coprime(a, b)` is true when `gcd(a, b)` is 1. `a` and `b` must be ints.

`is_coprime(4, 9)` → `true`

`is_coprime(6, 9)` → `false`

`is_coprime(1, 8)` → `true`

Program: [is_coprime.relic](../../examples/ref/math/is_coprime.relic).

### digits

`digits(n)` is the decimal digits of `n`, from the left. `n` must be an int, 0 or more. `0` is `[0]`.

`digits(0)` → `[0]`

`digits(2048)` → `[2, 0, 4, 8]`

Program: [digits.relic](../../examples/ref/math/digits.relic).

### digit_sum

`digit_sum(n)` is the sum of the decimal digits of `n`. `n` must be an int, 0 or more.

`digit_sum(0)` → `0`

`digit_sum(2048)` → `14`

Program: [digit_sum.relic](../../examples/ref/math/digit_sum.relic).

### mod_pow

`mod_pow(base, exp, mod)` is `base` to the power `exp`, reduced modulo `mod`. All three must be ints. `exp` must be 0 or more, and `mod` must be 1 or more. The result is in `0` to `mod - 1`.

`mod_pow(2, 10, 1000)` → `24`

`mod_pow(2, 0, 5)` → `1`

Program: [mod_pow.relic](../../examples/ref/math/mod_pow.relic).

### divisor_sum

`divisor_sum(n)` is the sum of every positive divisor of `n`, including `n` itself. `n` must be an int, 1 or more.

`divisor_sum(1)` → `1`

`divisor_sum(6)` → `12`

`divisor_sum(28)` → `56`

Program: [divisor_sum.relic](../../examples/ref/math/divisor_sum.relic).

### is_perfect

`is_perfect(n)` is true when `n` equals the sum of its proper divisors (every divisor but `n` itself). `n` must be an int, 1 or more. `1` is not perfect.

`is_perfect(6)` → `true`

`is_perfect(28)` → `true`

`is_perfect(12)` → `false`

Program: [is_perfect.relic](../../examples/ref/math/is_perfect.relic).

### is_abundant

`is_abundant(n)` is true when the sum of the positive divisors of `n`, including `n`, is greater than `2n`. `n` must be an int, 1 or more.

`is_abundant(12)` → `true`

`is_abundant(6)` → `false`

Program: [is_abundant.relic](../../examples/ref/math/is_abundant.relic).

### is_deficient

`is_deficient(n)` is true when the sum of the positive divisors of `n`, including `n`, is less than `2n`. `n` must be an int, 1 or more. `1` is deficient.

`is_deficient(8)` → `true`

`is_deficient(6)` → `false`

Program: [is_deficient.relic](../../examples/ref/math/is_deficient.relic).

### perm

`perm(n, k)` is the number of permutations of `k` items taken from `n`: `n (n - 1) ... (n - k + 1)`. `n` and `k` must be ints, `n` 0 or more, and `k` from 0 to `n`. `perm(n, 0)` is 1.

`perm(5, 2)` → `20`

`perm(5, 0)` → `1`

Program: [perm.relic](../../examples/ref/math/perm.relic).

### gcd_all

`gcd_all(ns)` is the greatest common divisor of every int in `ns`, never negative. `ns` must be a non-empty list of ints.

`gcd_all([12, 18, 30])` → `6`

`gcd_all([7])` → `7`

Program: [gcd_all.relic](../../examples/ref/math/gcd_all.relic).

### lcm_all

`lcm_all(ns)` is the least common multiple of every int in `ns`, never negative, or 0 if any item is 0. `ns` must be a non-empty list of ints.

`lcm_all([4, 6, 8])` → `24`

`lcm_all([3, 0])` → `0`

Program: [lcm_all.relic](../../examples/ref/math/lcm_all.relic).

### totient

`totient(n)` is how many ints from 1 to `n` are coprime to `n` (Euler's totient). `n` must be an int, 1 or more. `totient(1)` is 1.

`totient(1)` → `1`

`totient(9)` → `6`

`totient(10)` → `4`

Program: [totient.relic](../../examples/ref/math/totient.relic).

### prev_prime

`prev_prime(n)` is the largest prime strictly less than `n`. `n` must be an int. There is no prime less than 2, so `n` of 2 or less is an error.

`prev_prime(10)` → `7`

`prev_prime(3)` → `2`

Program: [prev_prime.relic](../../examples/ref/math/prev_prime.relic).

### is_cube

`is_cube(n)` is true when `n` is the cube of an int, including 0 and negative cubes. `n` must be an int.

`is_cube(8)` → `true`

`is_cube(9)` → `false`

`is_cube(-8)` → `true`

Program: [is_cube.relic](../../examples/ref/math/is_cube.relic).

### integer_sqrt

`integer_sqrt(n)` is the greatest int whose square is at most `n`. `n` must be an int, 0 or more.

`integer_sqrt(10)` → `3`

`integer_sqrt(9)` → `3`

Program: [integer_sqrt.relic](../../examples/ref/math/integer_sqrt.relic).

### reverse_digits

`reverse_digits(n)` is the integer formed by reversing the decimal digits of `n`. `n` must be an int, 0 or more. Leading zeros after the reverse are dropped, so 120 is 21, and 0 is 0.

`reverse_digits(1234)` → `4321`

`reverse_digits(120)` → `21`

Program: [reverse_digits.relic](../../examples/ref/math/reverse_digits.relic).

### digit_count

`digit_count(n)` is the number of decimal digits of `n`. `n` must be an int, 0 or more. 0 is 1.

`digit_count(1234)` → `4`

`digit_count(0)` → `1`

Program: [digit_count.relic](../../examples/ref/math/digit_count.relic).

### is_harshad

`is_harshad(n)` is true when `n` is divisible by the sum of its decimal digits. `n` must be an int, 1 or more.

`is_harshad(18)` → `true`

`is_harshad(19)` → `false`

Program: [is_harshad.relic](../../examples/ref/math/is_harshad.relic).

### ceil_div

`ceil_div(a, b)` is integer division of `a` by `b`, rounded toward positive infinity. `a` and `b` must be ints, and `b` must not be 0.

`ceil_div(5, 2)` → `3`

`ceil_div(-5, 2)` → `-2`

`ceil_div(4, 2)` → `2`

Program: [ceil_div.relic](../../examples/ref/math/ceil_div.relic).

### is_divisible

`is_divisible(n, d)` is true when `n` is a multiple of `d`. `n` and `d` must be ints, and `d` must not be 0.

`is_divisible(10, 5)` → `true`

`is_divisible(10, 3)` → `false`

Program: [is_divisible.relic](../../examples/ref/math/is_divisible.relic).

### proper_divisor_sum

`proper_divisor_sum(n)` is the sum of every positive divisor of `n` except `n` itself. `n` must be an int, 1 or more. 1 is 0.

`proper_divisor_sum(6)` → `6`

`proper_divisor_sum(12)` → `16`

`proper_divisor_sum(1)` → `0`

Program: [proper_divisor_sum.relic](../../examples/ref/math/proper_divisor_sum.relic).
