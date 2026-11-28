

Machine-checked Lean 4 proofs of Examples 1.13–1.18 from Huth & Ryan (*Logic in Computer Science*, 2nd ed.), written as part of CS F214 (Logic in Computer Science) at BITS Pilani Hyderabad.

Every proof is written step-by-step using explicit introduction and elimination rules (`intro`, `And.intro`, `.left`/`.right`, `Or.inl`/`Or.inr`, `cases`) rather than automation tactics, so each line corresponds directly to a standard natural deduction rule.

## Theorems (`Assignment1_PartB.lean`)

- `ex_1_13`: `p ∧ q → r ⊢ p → (q → r)`
- `ex_1_14`: `p → (q → r) ⊢ p ∧ q → r`
- `ex_1_15`: `p → q ⊢ p ∧ r → q ∧ r`
- `ex_1_16`: `q → r ⊢ p ∨ q → p ∨ r`
- `ex_1_17`: `(p ∨ q) ∨ r ⊢ p ∨ (q ∨ r)`
- `ex_1_18`: `p ∧ (q ∨ r) ⊢ (p ∧ q) ∨ (p ∧ r)`

## Checking the proofs

Open `Assignment1_PartB.lean` in VS Code with the Lean 4 extension, or run:

```bash
lean Assignment1_PartB.lean
