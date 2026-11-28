# Server Farm Workload Allocation as a CSP (CS 456, Assignment #4, Option B)

## Problem
Deploy 4 virtual machines (VM1..VM4) on 3 server racks (Rack A, Rack B, Rack C) so that all constraints hold:
- **Anti-Affinity (binary):** VM1 and VM2 cannot be on the same rack.
- **Capacity Control (binary):** VM3 and VM4 cannot both be on Rack C.
- **Network Isolation (unary):** VM4 can only be on Rack A or Rack B.

The problem is modelled as a CSP (X, D, C) and solved **without any CSP library**, in C++, with:
1. **Naive backtracking** (baseline): fixed variable order, constraints checked after every assignment, no pruning.
2. **Backtracking + MRV + Forward Checking**: MRV picks the unassigned variable with the fewest remaining values;
   forward checking removes, from the domains of the unassigned neighbours, every value that breaks a constraint,
   and the search backtracks as soon as a domain becomes empty. Unary constraints are applied to the domains before the search starts.

## Files
| File | Purpose |
|---|---|
| `csp_server_farm.cpp` | the whole program (12 classes + `main`), every line is explained with an Arabic comment |
| `sample_output.txt` | the output of one run (trace of the original problem + comparison of the 6 scenarios) |
| `README.md` | this file |

## Design: one class for every component (12 classes)
| Class | Role |
|---|---|
| `Variable` | a variable (its name), e.g. `VM1` |
| `Domain` | the racks still allowed for one variable (`has`, `remove`, `size`) |
| `Assignment` | the current assignment: the rack of every VM, `-1` = not assigned yet (`set`, `unset`, `get`, `isAssigned`, `isComplete`) |
| `Constraint` | **abstract parent** of all constraints. `isSatisfied` does not judge a constraint before all its VMs are assigned, then calls the virtual function `holds` of the child class |
| `NotEqualConstraint` | child: Anti-Affinity (two VMs on different racks) |
| `NotBothOnConstraint` | child: Capacity Control (two VMs not both on a given rack) |
| `NotOnConstraint` | child: Network Isolation (a VM not on a given rack) |
| `OnlyOnConstraint` | child: a VM only on a given rack (used in scenarios 5 and 6) |
| `CSP` | the problem: variables, racks, constraints (`addConstraint`, `removeConstraint`, `isConsistent`) |
| `Solver` | `solveNaive(findAll)` and `solveWithHeuristics(findAll)`, the counters, and an optional trace (`setTrace`) |
| `ScenarioBuilder` | builds the 6 versions of the problem (`build(s)`) |
| `Experiment` | prints the trace, runs the comparison of the 6 scenarios and measures the time |

OOP rules used in the code:
- **Encapsulation:** all data members are `private`; values are given through constructors and read through `const` getters.
- **No global constants and no global functions.** The number of VMs and racks and their names are given to the `CSP` object when it is created,
  and the number of timing runs is given to the `Experiment` object. `main` only creates an `Experiment` and calls `run()`.
- **Inheritance and polymorphism:** the four constraint classes inherit from `Constraint` and each one defines its own rule in `holds`.
- **No `new`/`delete`:** constraints are kept in `shared_ptr` (created with `make_shared`) and lists are `std::vector`.

## Build
```
g++ -std=c++11 -O2 -o csp_server_farm csp_server_farm.cpp
```

## Run
```
./csp_server_farm            # Linux / macOS / Git Bash
.\csp_server_farm.exe        # Windows PowerShell
```
The program prints (1) the problem (X, D, C), (2) a step-by-step trace of both algorithms on the original problem,
(3) a comparison table for 6 versions of the problem (each row: nodes explored, backtracks, solutions, average time in microseconds)
and (4) a cross-check that both algorithms find the same number of solutions.

## Add, remove or modify a constraint
Constraints are created in `ScenarioBuilder::build(...)`:
```cpp
p.addConstraint(make_shared<NotEqualConstraint>(antiAffinity, 0, 1));          // VM1 != VM2
p.removeConstraint(capacityControl);                                           // delete a constraint by its name
p.addConstraint(make_shared<OnlyOnConstraint>("VM4 only on Rack C", 3, 2));    // add / change a constraint
```
The arguments are the constraint name, the VM number(s) (0..3) and, if needed, the rack number (0 = A, 1 = B, 2 = C).
To add a **new kind** of constraint, write a new child class of `Constraint` that defines `holds`; nothing else has to change.
To change the data (more VMs or racks) change the names given to the `CSP` object in `ScenarioBuilder::build`.

## Metrics
- **Nodes explored:** number of times a value is assigned to a variable (every attempt is a node of the search tree).
- **Backtracks:** number of attempts that were undone because they did not lead to a solution.
- **Mode `First`:** the search stops at the first solution. **Mode `All`:** the search explores the whole tree and counts all solutions.
- **Time:** average of 20000 runs, in microseconds (it depends on the machine; nodes, backtracks and solutions do not).

## The 6 versions of the problem
| # | Change | Solutions |
|---|---|---|
| 1 | original problem | 36 |
| 2 | remove Capacity Control (it is redundant: Network Isolation already keeps VM4 off Rack C) | 36 |
| 3 | remove Network Isolation | 48 |
| 4 | remove Anti-Affinity | 54 |
| 5 | Network Isolation changed: VM4 only on Rack C | 12 |
| 6 | VM3 and VM4 both only on Rack C | 0 (unsolvable) |

## Verification
- A separate brute-force check of all 3^4 = 81 assignments gives the same solution counts (36, 36, 48, 54, 12, 0).
- The program prints `Cross-check` after every scenario: the two algorithms must find the same number of solutions.
- The program was also run with `-fsanitize=address,undefined` without any warning.
