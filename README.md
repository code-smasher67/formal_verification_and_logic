# Propositional Logic Parse Tree Engine & Lean 4 Proofs

A C++17 propositional logic parser, binary parse-tree library, and SAT-benchmark harness (**Part A**), paired with machine-checked natural deduction proofs in Lean 4 (**Part B**).

Built as a group project for **CS F214 (Logic in Computer Science)** at BITS Pilani, Hyderabad Campus. I wrote the C++ parse-tree implementation (Tasks 1–6) and worked with my teammates on the Lean 4 proofs.

## Repository Layout

```text
.
├── Makefile                    # Top-level wrapper forwarding targets to PartA/
├── PartA/
│   ├── Makefile                # C++17 build, test, benchmark, and Doxygen targets
│   ├── Doxyfile                # Doxygen configuration
│   ├── src/                    # C++17 source and headers
│   ├── data/                   # DIMACS .cnf benchmarks (tiny up to 20k vars / 85k clauses)
│   └── docs/                   # HTML report (index.html, analysis.html, results.html)
└── PartB/
    └── Assignment1_PartB.lean  # Lean 4 natural deduction proofs (Examples 1.13–1.18)
```

## Part A: Propositional Logic Parse Tree Library (C++17)

### Problem Scope & Connectives

Part A parses well-formed, fully parenthesized propositional logic formulas in infix notation using four connectives:

| Symbol | Meaning |
| :---: | :--- |
| `~` | Negation (NOT) |
| `*` | Conjunction (AND) |
| `+` | Disjunction (OR) |
| `>` | Implication (IMPLIES) |

### What's Implemented (Tasks 1–6)

1. **Infix to Prefix (`src/logic_expression.cpp`)** — Lexical tokenizer (`tokenize`) with variable interning via `SymbolTable`, followed by reversed Shunting-Yard (`infixToPrefix`).
2. **Prefix to Binary Parse Tree (`src/logic_expression.cpp`, `src/parse_tree.cpp`)** — Builds a rooted binary `ParseTree` backed by a `std::deque<Node>` pool. Using a `deque` keeps node pointers stable without per-node heap allocations and avoids stack overflow on destruction for deep chains (200,000+ nodes).
3. **Tree Traversals (`src/parse_tree.cpp`)** — Recursive and iterative implementations of in-order (reconstructing the parenthesized infix formula), pre-order, and post-order traversals.
4. **Tree Height (`src/parse_tree.cpp`)** — Recursive height, iterative BFS height, and iterative DFS height.
5. **Bottom-Up Evaluation & Truth Tables (`src/truth_table_evaluator.cpp`)** — Recursive and iterative post-order evaluators plus streamed truth-table generation (`O(2^k * n)` time, `O(n)` memory without materializing the full table), detecting tautologies and contradictions.
6. **DIMACS CNF Benchmarks, Testing & Docs (`src/dimacs.cpp`, `src/bench.cpp`, `src/selftest.cpp`, `src/draw.cpp`)** — Reads SAT-competition / SATLIB `.cnf` files into either left-nested `chain` or `balanced` formulas, measures runtime and memory across all operations, renders small trees as ASCII or SVG, verifies against an independent recursive-descent evaluator over 1,000+ randomized formulas, and outputs HTML/Doxygen documentation.

### Prerequisites

- A C++17 compiler (`g++` or `clang++`) and `make` (on Windows, MSYS2/MinGW works cleanly)
- Optional: `doxygen` if you want to regenerate API docs

### Terminal Commands (Build, Run, Test & Benchmark)

From the repository root:

```bash
# 1. Compile PartA/logic_tool
make all

# 2. Run the default demo (a sample formula + data/tiny.cnf)
make run

# 3. Run the built-in self-test suite (hand-written cases + 1,000+ random formulas)
make test

# 4. Run benchmarks across all .cnf files in PartA/data/ and update docs/assets/results_data.js
make bench

# 5. (Optional) Generate Doxygen HTML documentation
make docs

# 6. Clean build artifacts
make clean
```

### Running `logic_tool` Directly

You can also invoke the compiled binary directly (use `PartA\logic_tool.exe` on Windows PowerShell/CMD, or `./PartA/logic_tool` on Linux/macOS):

```bash
# Evaluate a single infix formula (Tasks 1–5)
./PartA/logic_tool -f "(~(p * q) > (r + ~p))"

# Export its parse tree as an SVG and save the full truth table to a file
./PartA/logic_tool -f "(~(p * q) > (r + ~p))" --svg tree.svg --tt-file table.txt

# Load a DIMACS .cnf file with chain or balanced bracketing
./PartA/logic_tool -c PartA/data/tiny.cnf --shape chain
./PartA/logic_tool -c PartA/data/php_4_3.cnf --shape balanced

# Benchmark specific CNF files with custom limits
./PartA/logic_tool --bench PartA/data/quinn.cnf PartA/data/uf20-91.cnf --max-atoms 20 --samples 200

# Show all CLI options
./PartA/logic_tool --help
```

To inspect the HTML analysis and benchmark charts, open `PartA/docs/index.html`, `PartA/docs/analysis.html`, and `PartA/docs/results.html` in a browser.

## Part B: Natural Deduction Proofs in Lean 4

`PartB/Assignment1_PartB.lean` contains machine-checked Lean 4 proofs of **Examples 1.13–1.18** from Huth & Ryan (*Logic in Computer Science*, 2nd ed.). Each proof is written step-by-step using explicit natural deduction rules (`intro`, `And.intro`, `.left`/`.right`, `Or.inl`/`Or.inr`, `cases`) rather than automation tactics:

- `ex_1_13`: `p ∧ q → r ⊢ p → (q → r)`
- `ex_1_14`: `p → (q → r) ⊢ p ∧ q → r`
- `ex_1_15`: `p → q ⊢ p ∧ r → q ∧ r`
- `ex_1_16`: `q → r ⊢ p ∨ q → p ∨ r`
- `ex_1_17`: `(p ∨ q) ∨ r ⊢ p ∨ (q ∨ r)`
- `ex_1_18`: `p ∧ (q ∨ r) ⊢ (p ∧ q) ∨ (p ∧ r)`

### Checking the Lean 4 Proofs

- **In VS Code:** Install the **Lean 4** extension (`leanprover.lean4`), open `PartB/Assignment1_PartB.lean`, and inspect each proof step in the Lean Infoview (`Ctrl+Shift+Enter`).
- **From the terminal** (requires Lean 4 / `elan` installed):

```bash
lean PartB/Assignment1_PartB.lean
```

If Lean exits with no output and status code `0`, all six theorems type-check cleanly.
