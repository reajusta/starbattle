# Starbattle 
## Starbattlev1
A fast solver that solves the puzzle [Starbattle]([url](https://krazydad.com/play/starbattle/)). 

Implements depth-first search in a Directed Acyclic Graph (DAG). 
There are certain optimisations: 
1. Reduces each `Cell` to 2 bytes (with 1 byte `int`) an `State` to 1 byte
2. Added `centre_of_mass distance to centre` as tiebreaker to ordering regions; regions further from centre first 
3. Calculates the size of regions at each step to priorise smaller regions
4. Keeps track of the number of stars in each row and column of the `Grid` to reduce numbers of unnecessary loops in blocking


Benchmark tests ran on M5 10 Cores 24GB with `starbattlev1`: 

```
[================================] 100.00% (100000/100000) 0.2s
Benchmarked 100 puzzles x 1000 runs (100000 solves) across 10 workers
Per-solve runtime across all puzzles:
  min:    0.002 ms
  avg:    0.014 ms
  median: 0.011 ms
  max:    3.039 ms
Total suite runtime: 0.21 s
```

## Further Optimisation 
`starbattlev1` has certain functions that reduces runtime. Notably: 
1. `neighbours` builds all the possible `Grids` before each `Grid` is checked; if one 'Grid' reaches a solution, the latter are unnecessary
2. 'starbattlev1' loops through 'CellPairs' and a 'deque', which increases memory allocation
3. Technically, 1 recursive function is sufficient

`Starbattlev2` tries to optimise these issues. 

Benchmark tests ran on M5 10 Cores 24GB with `starbattlev2`: 

```
[================================] 100.00% (100000/100000) 0.1s
Benchmarked 100 puzzles x 1000 runs (100000 solves) across 10 workers
Per-solve runtime across all puzzles:
  min:    0.001 ms
  avg:    0.004 ms
  median: 0.003 ms
  max:    2.505 ms
Total suite runtime: 0.10 s
```

## Installation
Install the corresponding executable for `v1` or `v2`

#### For Mac: 
Make sure a corresponding text file of puzzle string(s) is in the same directory

Within terminal in the directory of the executable, run, in the following format: 

`./<executable_name> <number_of_runs> <text_file_name>` 

For example: 

`./starbattlev1 1000 testpuzzles.txt` 

#### For Windows: 
Make sure a corresponding text file of puzzle string(s) is in the same directory

Within terminal in the directory of the executable, run, in the following format: 

`./<executable_name> <number_of_runs> <text_file_name>` 

For example: 

`./starbattlev1 1000 testpuzzles.txt` 

#### Universal (jart/cosmopolitan)
Utilises [Cosmo](https://github.com/jart/cosmopolitan)

```
ISC License

Copyright 2026 Justin Alexander Roberts Tunney

Permission to use, copy, modify, and/or distribute this software for
any purpose with or without fee is hereby granted, provided that the
above copyright notice and this permission notice appear in all copies.
```

Make sure a corresponding text file of puzzle string(s) is in the same directory

Within terminal in the directory of the executable, run, in the following format: 

`./<executable_name> <number_of_runs> <text_file_name>` 

For example: 

`./starbattlev1 1000 testpuzzles.txt` 

Note: For Windows, add `.exe` extension. 
