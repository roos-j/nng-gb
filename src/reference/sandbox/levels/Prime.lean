import Divisibility
namespace MyNat
theorem not_prime_one : ¬ prime 1 := by
  intro h
  cases h with h1 h2
  apply le_one at h1
  tauto
theorem prime_2 : ¬ prime 57 := by
  intro h
  cases h with h1 h2
  have h3 : (3 : MyNat) ∣ 57 := by
    use 9 + 9 + 1
    decide
  specialize h2 3 h3
  tauto
theorem eq_of_prime_dvd (p q : MyNat) (hp : prime p) (hq : prime q) (h : p ∣ q) : p = q := by
  cases hq with h1 h2
  apply h2 at h
  cases h with h h
  · rw [h] at hp
    apply not_prime_one at hp
    tauto
  exact h
theorem prime_two : prime 2 := by
  constructor
  · exact le_refl 2
  intro a
  intro ha
  have h2 : (2 : MyNat) ≠ 0 := by
    tauto
  have k := dvd_bounds a 2 ha h2
  cases k with k1 k2
  apply le_two at k2
  cases k2 with k2 k2
  · rw [k2] at ha
    apply eq_zero_of_zero_dvd at ha
    tauto
  exact k2
theorem not_prime_mul (a b : MyNat) (ha : a ≠ 1) (hb : b ≠ 1) : ¬ prime (a * b) := by
  intro h
  cases h with h1 h2
  have h3 := h2 a (dvd_mul_right a b)
  cases h3 with h3 h3
  · tauto
  symm at h3
  apply mul_right_eq_self at h3
  · tauto
  intro h4
  rw [h4, zero_mul] at h1
  apply le_zero at h1
  tauto
theorem prime_or_dvd (n : MyNat) (h1 : 2 ≤ n) : prime n ∨ ∃ a, a ∣ n ∧ 1 < a ∧ a < n := by
  by_cases h : ∃ a, a ∣ n ∧ 1 < a ∧ a < n
  · right
    exact h
  left
  constructor
  · exact h1
  intro a
  intro ha
  have hh : (1 : MyNat) ≤ a ∧ a ≤ n := by
    apply dvd_bounds a n ha
    intro h0
    rw [h0] at h1
    apply le_zero at h1
    tauto
  cases hh with h4 h3
  apply lt_or_eq_of_le at h3
  apply lt_or_eq_of_le at h4
  cases h3 with h3 h3
  · have h5 : ¬ 1 < a := by
      intro h6
      apply h
      use a
      tauto
    cases h4 with h4 h4
    · tauto
    tauto
  tauto
theorem exists_prime_factor (n : MyNat) (h : 2 ≤ n) : ∃ p, prime p ∧ p ∣ n := by
  strong_induction n with n ih
  have k := prime_or_dvd n h
  cases k with k k
  · use n
    constructor
    · exact k
    exact dvd_refl n
  cases k with a k
  cases k with k1 k2
  cases k2 with k2 k3
  apply ih a k3 at k2
  cases k2 with p k2
  cases k2 with k4 k5
  use p
  constructor
  · exact k4
  exact dvd_trans p a n k5 k1
theorem two_le_fact_add_one (n : MyNat) : 2 ≤ fact n + 1 := by
  have h1 := fact_ne_zero n
  apply one_le_of_ne_zero at h1
  cases h1 with c hc
  use c
  rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]
  rfl
theorem infinite_primes (n : MyNat) : ∃ p, n ≤ p ∧ prime p := by
  have h := exists_prime_factor (fact n + 1) (two_le_fact_add_one n)
  cases h with p hp
  cases hp with hp h3
  use p
  by_cases h4 : n ≤ p
  · tauto
  have h5 := le_total n p
  cases h5 with h5 h5
  · tauto
  cases hp with h6 h7
  have h8 := le_trans 1 2 p (le_succ_self 1) h6
  apply dvd_fact p n h8 at h5
  apply dvd_add_right p (fact n) 1 h5 at h3
  apply dvd_one at h3
  rw [h3] at h6
  apply le_one at h6
  tauto
end MyNat
