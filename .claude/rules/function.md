---
paths:
  - "{src,include/liberty}/function.*"
  - "tests/unit/*{function,sequential}*"
---

# Functions and sequentials

Functions and sequentials: `liberty::Function`
(`include/liberty/function.hpp`) parses Liberty Boolean expressions into a DAG
(`unateness`, `unateness(name, when)`, three-valued `evaluate` for case
analysis, `rename`, canonical `to_string`) and `TruthTable::of` enumerates up to
20 variables (compiled pins keep tables up to 16). The builder checks every
expression's names once the cell is complete, expands banks to one
`LibertySequential` per bit (renaming bus, bundle and bank names to the bit),
derives pin roles and `register_class`, and infers a missing combinational
`timing_sense` with `liberty::arc_timing_sense`. The Nangate45 bench
(`LibertySequential.BenchNangate45Unateness`) checks inference against every
declared sense; run it after changing either.
