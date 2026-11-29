# Learn by running

Small programs you can read from top to bottom. From the repo root, after a host build:

```
build/relic examples/learn/fizzbuzz.relic
```

A build without the host can compile the same programs. Each one is also `tests/cgen/learn_<name>.relic`, which `use`s the program, and ctest runs it as `cgen_only_learn_<name>`.

Every program has a sibling `.out` file. `stdlib_examples` runs the program and requires that exact stdout. The compiled test requires the same bytes.

`examples/word_count.relic` is the same kind of program, one directory up. It counts the words in a file, or in a short text of its own when you pass no file.

| Program | Shows |
|---|---|
| `fizzbuzz.relic` | `if` / `else if` and a range |
| `json_pretty.relic` | `std/json` encode, pretty and a round trip |
| `todo.relic` | a list of tasks and a tiny command script |
| `matrix.relic` | multiply, transpose, determinant |
| `adventure.relic` | rooms, a bag, and a fixed command script |
| `primes.relic` | the sieve of Eratosthenes |
| `search.relic` | binary search |
| `hanoi.relic` | towers of Hanoi |
| `collatz.relic` | the 3n+1 sequence |
| `roman.relic` | Roman numerals, both ways |
| `caesar.relic` | a letter shift |
| `rpn.relic` | reverse Polish notation |
| `calc.relic` | infix `+ - * /` and parentheses |
| `stats.relic` | sum, mean, median, min, max |
| `distance.relic` | Levenshtein edit distance |
| `maze.relic` | breadth-first search |
| `luhn.relic` | the Luhn checksum |
| `morse.relic` | Morse code |
| `grades.relic` | scores and letter grades |
| `units.relic` | a few unit conversions |
| `hangman.relic` | a scripted game of hangman |
| `calendar.relic` | one month, Sunday first |
| `budget.relic` | a ledger kept in cents |
| `histogram.relic` | a bar chart of word counts |
| `wrap.relic` | wrapping text on word boundaries |
| `anagrams.relic` | grouping anagrams |
| `piglatin.relic` | Pig Latin |
| `brackets.relic` | balanced brackets |
| `rationals.relic` | fractions reduced with `math.gcd` |
| `fib.relic` | the first Fibonacci numbers |
| `pascal.relic` | rows of Pascal's triangle |
| `insertion_sort.relic` | insertion sort |
| `merge_sort.relic` | merge sort |
| `queens.relic` | how many ways N queens fit on a board |
| `coins.relic` | US coins for an amount in cents |
| `rle.relic` | run-length encoding |
| `palindrome.relic` | palindromes, ignoring case and punctuation |
| `isbn.relic` | an ISBN-10 check digit |
| `ipv4.relic` | four numbers of an IPv4 address |
| `heap.relic` | a binary min-heap |
| `perms.relic` | every order of a list |
| `lcs.relic` | longest common subsequence |
| `raindrops.relic` | Pling, Plang and Plong |
| `acronym.relic` | initials of a phrase |
| `soundex.relic` | American Soundex codes |
| `armstrong.relic` | numbers equal to the sum of the cubes of their digits |
| `happy.relic` | happy numbers |
| `life.relic` | one generation of Life |
| `say.relic` | numbers from 0 to 99 in words |
| `hms.relic` | seconds as hours, minutes and seconds |
| `bfs.relic` | distances on a small graph |
| `vigenere.relic` | a Vigenère cipher |
| `kadane.relic` | largest sum of a contiguous run |
| `powerset.relic` | every subset of a list |
| `weekday.relic` | the weekday of a Gregorian date |
| `base_convert.relic` | an integer in another base |
| `josephus.relic` | the last seat left in a counting-out |
| `hamming.relic` | how many characters differ |
| `factorial.relic` | factorials, and the overflow past 20 |
| `euclid.relic` | greatest common divisor and least common multiple |
| `bubble_sort.relic` | bubble sort, stopping after a pass with no swaps |
| `quicksort.relic` | quicksort with the Lomuto partition |
| `selection_sort.relic` | selection sort, one step at a time |
| `dijkstra.relic` | shortest paths on a weighted graph |
| `topo_sort.relic` | an order for tasks with prerequisites |
| `union_find.relic` | groups of friends with union-find |
| `bst.relic` | a binary search tree made of maps |
| `trie.relic` | words by prefix in a trie |
| `intervals.relic` | merging overlapping intervals |
| `knapsack.relic` | the 0/1 knapsack |
| `lis.relic` | longest increasing subsequence |
| `factors.relic` | prime factors by trial division |
| `pangram.relic` | pangrams and the letters they miss |
| `isogram.relic` | words with no repeated letter |
| `scrabble.relic` | Scrabble word scores |
| `atbash.relic` | the Atbash cipher |
| `gray.relic` | Gray codes |
| `bowling.relic` | ten-pin bowling scores |
| `triangle.relic` | naming a triangle from its sides |
| `perfect.relic` | perfect, abundant and deficient numbers |
| `tictactoe.relic` | a scripted game of tic-tac-toe |
| `sudoku.relic` | checking a filled sudoku grid |
| `flood_fill.relic` | the paint bucket on a grid |
| `spiral.relic` | reading a grid in a spiral |
| `rail_fence.relic` | the rail fence cipher |
| `counting_sort.relic` | sorting small whole numbers by counting them |
| `shell_sort.relic` | insertion sort over shrinking gaps |
| `digital_root.relic` | adding digits until one is left |
| `leap_year.relic` | Gregorian leap years and days in February |
| `two_sum.relic` | two items that add up to a target, in one pass |
| `kaprekar.relic` | Kaprekar's routine down to 6174 |
| `look_and_say.relic` | the look-and-say sequence |
| `floyd_cycle.relic` | the tortoise and the hare on a looping walk |
| `bezout.relic` | the extended Euclidean algorithm and modular inverses |
| `modpow.relic` | modular powers by repeated squaring |
| `popcount.relic` | counting 1 bits, plain and with Kernighan's trick |
| `affine.relic` | the affine cipher and its inverse key |
| `rotate.relic` | a quarter turn of a grid |
| `pythagorean.relic` | Pythagorean triples and Euclid's formula |
| `amicable.relic` | amicable pairs below 10,000 |
| `minesweeper.relic` | the numbers on a minesweeper board |
| `word_search.relic` | words in a letter grid, in eight directions |
| `prefix_sums.relic` | range sums from a running total |
| `majority.relic` | the Boyer-Moore majority vote |
| `dutch_flag.relic` | a three-way partition in one pass |
| `stock.relic` | the best single buy and sell |
| `paren_gen.relic` | every balanced bracket string, by backtracking |
| `islands.relic` | counting islands on a map with a stack |
| `staircase.relic` | ways to climb stairs, filled in from the bottom |
| `catalan.relic` | Catalan numbers two ways |
| `lru.relic` | a least recently used cache |
| `newton.relic` | square roots by Newton's method, and an int square root |
| `rule30.relic` | rules 30 and 90, one-dimensional automata |
| `excel_columns.relic` | spreadsheet column names and back |
| `goldbach.relic` | Goldbach pairs up to 100 |
| `cocktail_sort.relic` | cocktail shaker sort, bubbling both ways |

| `gnome_sort.relic` | gnome sort, walking back after a swap |

| `pancake_sort.relic` | pancake sort, flipping prefixes of a stack |

| `radix_sort.relic` | LSD radix sort for non-negative integers, in base 10 |

| `comb_sort.relic` | comb sort, shrinking the gap until the list is ordered |

| `kmp.relic` | Knuth-Morris-Pratt string search and its prefix table |

| `damerau.relic` | Damerau-Levenshtein distance, with adjacent transpositions |

| `floyd_warshall.relic` | Floyd-Warshall shortest paths between every pair of vertices |

| `bellman_ford.relic` | Bellman-Ford distances, including one negative edge |

| `kruskal.relic` | Kruskal's minimum spanning tree, with union-find |

| `prim.relic` | Prim's minimum spanning tree, grown from vertex 0 |

| `kosaraju.relic` | Kosaraju's strongly connected components of a directed graph |

| `bipartite.relic` | 2-coloring a graph, and the odd cycle that makes it fail |

| `combinations.relic` | every k-element subset of a list, in lexicographic order |

| `binomial.relic` | binomial coefficients from Pascal's triangle |

| `bell_numbers.relic` | Bell numbers from the Bell triangle, up to 15 items |

| `derangements.relic` | subfactorials, from the usual two-term recurrence |

| `totient.relic` | Euler's totient for 1 through 30, from a linear sieve |

| `mobius.relic` | the Möbius function for 1 through 30 |

| `subset_sum.relic` | subset sum, with one subset that hits the target |

| `rod_cutting.relic` | rod cutting, with the best price and one list of cuts |

| `unique_paths.relic` | paths across a grid, stepping only right or down |

| `house_robber.relic` | the house-robber recurrence, skipping adjacent houses |

| `isbn13.relic` | ISBN-13 check digits, with alternating weights 1 and 3 |

| `easter.relic` | the Anonymous Gregorian computus for Easter Sunday |

| `magic_square.relic` | odd-order magic squares, built with the Siamese method |

| `nim.relic` | subtraction Nim, and the mex of three independent heaps |

| `lychrel.relic` | reverse-and-add until a palindrome, or until the step cap |

| `circular_primes.relic` | circular primes below 200, by rotating each prime's digits |

| `miller_rabin.relic` | a deterministic Miller-Rabin test with witnesses 2, 3 and 5 |

| `taxicab.relic` | taxicab numbers, sums of two positive cubes in two ways |

| `fenwick.relic` | a Fenwick tree for point updates and prefix sums |

| `word_ladder.relic` | a word ladder, by breadth-first search through four-letter words |

| `common_prefix.relic` | the longest common prefix of a list of strings |

| `jaccard.relic` | the Jaccard index of two lists, as a reduced fraction |

| `base64.relic` | Base64 encoding and decoding for ASCII text, including padding |


One call at a time, with the same kind of expected output, is under `examples/ref/`. The pages in [docs/stdlib](../../docs/stdlib/README.md) point at those files.
