/-
  CS F214 - Logic in Computer Science
  BITS Pilani, Hyderabad Campus
  Assignment 1, Part B - Task 1
  Natural deduction proofs of Examples 1.13 to 1.18 (Huth & Ryan, 2nd ed.) in Lean 4.

  Group Members:
  - Tushar Bhide (2024B3A70601H)
  - Varun Mudgal (2024B5A70888H)
  - Apoorva Yogen Kaskhedikar (2024B3A70555H)
  - Farhan Javed Khan (2025A7PS0051H)
  - Saksham Kumar (2025A7PS0059H)
-/

-- Example 1.13: p ∧ q → r ⊢ p → (q → r)
theorem ex_1_13 (p q r : Prop) (h1 : p ∧ q → r) : p → (q → r) := by
  intro h2                            -- 2: p              (assumption)
  intro h3                            -- 3: q              (assumption)
  have h4 : p ∧ q := And.intro h2 h3  -- 4: p ∧ q          (∧i 2, 3)
  have h5 : r := h1 h4                -- 5: r              (→e 1, 4)
  exact h5                            -- 6: q → r          (→i 3-5)
                                      -- 7: p → (q → r)    (→i 2-6)

-- Example 1.14: p → (q → r) ⊢ p ∧ q → r
theorem ex_1_14 (p q r : Prop) (h1 : p → (q → r)) : p ∧ q → r := by
  intro h2                            -- 2: p ∧ q          (assumption)
  have h3 : p := h2.left              -- 3: p              (∧e1 2)
  have h4 : q := h2.right             -- 4: q              (∧e2 2)
  have h5 : q → r := h1 h3            -- 5: q → r          (→e 1, 3)
  have h6 : r := h5 h4                -- 6: r              (→e 5, 4)
  exact h6                            -- 7: p ∧ q → r      (→i 2-6)

-- Example 1.15: p → q ⊢ p ∧ r → q ∧ r
theorem ex_1_15 (p q r : Prop) (h1 : p → q) : p ∧ r → q ∧ r := by
  intro h2                            -- 2: p ∧ r          (assumption)
  have h3 : p := h2.left              -- 3: p              (∧e1 2)
  have h4 : r := h2.right             -- 4: r              (∧e2 2)
  have h5 : q := h1 h3                -- 5: q              (→e 1, 3)
  have h6 : q ∧ r := And.intro h5 h4  -- 6: q ∧ r          (∧i 5, 4)
  exact h6                            -- 7: p ∧ r → q ∧ r  (→i 2-6)

-- Example 1.16: q → r ⊢ p ∨ q → p ∨ r
theorem ex_1_16 (p q r : Prop) (h1 : q → r) : p ∨ q → p ∨ r := by
  intro h2                            -- 2: p ∨ q          (assumption)
  cases h2 with                       -- 8: p ∨ r          (∨e 2, 3-4, 5-7)
  | inl h3 =>                         -- 3: p              (assumption, left branch)
    have h4 : p ∨ r := Or.inl h3      -- 4: p ∨ r          (∨i1 3)
    exact h4
  | inr h5 =>                         -- 5: q              (assumption, right branch)
    have h6 : r := h1 h5              -- 6: r              (→e 1, 5)
    have h7 : p ∨ r := Or.inr h6      -- 7: p ∨ r          (∨i2 6)
    exact h7                          -- 9: p ∨ q → p ∨ r  (→i 2-8)

-- Example 1.17: (p ∨ q) ∨ r ⊢ p ∨ (q ∨ r)
theorem ex_1_17 (p q r : Prop) (h1 : (p ∨ q) ∨ r) : p ∨ (q ∨ r) := by
  cases h1 with                       -- 12: p ∨ (q ∨ r)   (∨e 1, 2-8, 9-11)
  | inl h2 =>                         -- 2: p ∨ q          (assumption)
    cases h2 with                     -- 8: p ∨ (q ∨ r)    (∨e 2, 3-4, 5-7)
    | inl h3 =>                       -- 3: p              (assumption)
      have h4 : p ∨ (q ∨ r) := Or.inl h3          -- 4: ∨i1 3
      exact h4
    | inr h5 =>                       -- 5: q              (assumption)
      have h6 : q ∨ r := Or.inl h5                -- 6: q ∨ r (∨i1 5)
      have h7 : p ∨ (q ∨ r) := Or.inr h6          -- 7: ∨i2 6
      exact h7
  | inr h9 =>                         -- 9: r              (assumption)
    have h10 : q ∨ r := Or.inr h9                 -- 10: q ∨ r (∨i2 9)
    have h11 : p ∨ (q ∨ r) := Or.inr h10          -- 11: ∨i2 10
    exact h11

-- Example 1.18: p ∧ (q ∨ r) ⊢ (p ∧ q) ∨ (p ∧ r)
theorem ex_1_18 (p q r : Prop) (h1 : p ∧ (q ∨ r)) : (p ∧ q) ∨ (p ∧ r) := by
  have h2 : p := h1.left              -- 2: p              (∧e1 1)
  have h3 : q ∨ r := h1.right         -- 3: q ∨ r          (∧e2 1)
  cases h3 with                       -- 10: (p ∧ q) ∨ (p ∧ r) (∨e 3, 4-6, 7-9)
  | inl h4 =>                         -- 4: q              (assumption)
    have h5 : p ∧ q := And.intro h2 h4            -- 5: p ∧ q (∧i 2, 4)
    have h6 : (p ∧ q) ∨ (p ∧ r) := Or.inl h5      -- 6: ∨i1 5
    exact h6
  | inr h7 =>                         -- 7: r              (assumption)
    have h8 : p ∧ r := And.intro h2 h7            -- 8: p ∧ r (∧i 2, 7)
    have h9 : (p ∧ q) ∨ (p ∧ r) := Or.inr h8      -- 9: ∨i2 8
    exact h9
