-- Arith: a small "mathlib" for the natural numbers, checked offline and stored in ROM.
-- Commutative semiring laws, order, divisibility, division with remainder, sums and binomials.
import Nat

namespace Nat

theorem succ_eq_add_one (n : Nat) : succ n = n + 1 := rfl
theorem one_add (n : Nat) : 1 + n = succ n := by
  rw [add_comm]
  rfl

theorem add_left_comm (a b c : Nat) : a + (b + c) = b + (a + c) := by
  rw [← add_assoc, add_comm a b, add_assoc]

theorem add_right_comm (a b c : Nat) : a + b + c = a + c + b := by
  rw [add_assoc, add_comm b c, ← add_assoc]

theorem zero_mul (n : Nat) : 0 * n = 0 := by
  induction n with
  | zero => rfl
  | succ k ih => rw [mul_succ, ih]; rfl

theorem succ_mul (a b : Nat) : succ a * b = a * b + b := by
  induction b with
  | zero => rfl
  | succ k ih => rw [mul_succ, ih, mul_succ, add_succ, add_succ, add_right_comm]

theorem mul_one (n : Nat) : n * 1 = n := by
  show n * 0 + n = n
  rw [mul_zero, zero_add]

theorem one_mul (n : Nat) : 1 * n = n := by
  induction n with
  | zero => rfl
  | succ k ih => rw [mul_succ, ih]; rfl

theorem mul_comm (a b : Nat) : a * b = b * a := by
  induction b with
  | zero => rw [zero_mul]; rfl
  | succ k ih => rw [mul_succ, ih, succ_mul]

theorem mul_add (a b c : Nat) : a * (b + c) = a * b + a * c := by
  induction c with
  | zero => rfl
  | succ k ih => rw [add_succ, mul_succ, ih, mul_succ, add_assoc]

theorem add_mul (a b c : Nat) : (a + b) * c = a * c + b * c := by
  rw [mul_comm, mul_add, mul_comm c a, mul_comm c b]

theorem mul_assoc (a b c : Nat) : a * b * c = a * (b * c) := by
  induction c with
  | zero => rfl
  | succ k ih => rw [mul_succ, ih, mul_succ, mul_add]

theorem mul_left_comm (a b c : Nat) : a * (b * c) = b * (a * c) := by
  rw [← mul_assoc, mul_comm a b, mul_assoc]

theorem pow_zero (a : Nat) : a ^ 0 = 1 := rfl
theorem pow_succ (a n : Nat) : a ^ succ n = a ^ n * a := rfl

-- cancellation
theorem add_right_cancel {a b n : Nat} (h : a + n = b + n) : a = b := by
  induction n with
  | zero => exact h
  | succ k ih => exact ih (succ_inj h)

theorem add_left_cancel {a b n : Nat} (h : n + a = n + b) : a = b := by
  rw [add_comm n a, add_comm n b] at h
  exact add_right_cancel h

theorem add_right_eq_self {a b : Nat} (h : a + b = a) : b = 0 := by
  apply @add_left_cancel b 0 a
  exact h

theorem add_eq_zero_right {a b : Nat} (h : a + b = 0) : b = 0 := by
  cases b with
  | zero => rfl
  | succ k => exact False.elim (succ_ne_zero (a + k) h)

theorem add_eq_zero_left {a b : Nat} (h : a + b = 0) : a = 0 := by
  rw [add_comm] at h
  exact add_eq_zero_right h

-- order
theorem le_add (a c : Nat) : a ≤ a + c := by
  induction c with
  | zero => exact Nat.le.refl
  | succ k ih => exact Nat.le.step ih

theorem exists_of_le {a b : Nat} (h : a ≤ b) : ∃ c, b = a + c := by
  induction h with
  | refl => exact ⟨0, rfl⟩
  | step h' ih =>
    cases ih with
    | intro c hc =>
      exists succ c
      rw [hc]
      rfl

theorem le_of_eq_add {a b c : Nat} (h : b = a + c) : a ≤ b := by
  rw [h]
  exact le_add a c

theorem zero_le (n : Nat) : 0 ≤ n := by
  apply le_of_eq_add
  exact (zero_add n).symm

theorem le_trans {a b c : Nat} (h1 : a ≤ b) (h2 : b ≤ c) : a ≤ c := by
  cases exists_of_le h1 with
  | intro x hx =>
    cases exists_of_le h2 with
    | intro y hy =>
      apply @le_of_eq_add a c (x + y)
      rw [hy, hx, add_assoc]

theorem succ_le_succ {a b : Nat} (h : a ≤ b) : succ a ≤ succ b := by
  cases exists_of_le h with
  | intro c hc =>
    apply @le_of_eq_add (succ a) (succ b) c
    rw [hc, succ_add]

theorem le_of_succ_le_succ {a b : Nat} (h : succ a ≤ succ b) : a ≤ b := by
  cases exists_of_le h with
  | intro c hc =>
    apply @le_of_eq_add a b c
    rw [succ_add] at hc
    exact succ_inj hc

theorem le_total (a b : Nat) : a ≤ b ∨ b ≤ a := by
  revert a
  induction b with
  | zero => intro a; exact Or.inr (zero_le a)
  | succ k ih =>
    intro a
    cases a with
    | zero => exact Or.inl (zero_le (succ k))
    | succ j =>
      cases ih j with
      | inl h => exact Or.inl (succ_le_succ h)
      | inr h => exact Or.inr (succ_le_succ h)

theorem le_zero {a : Nat} (h : a ≤ 0) : a = 0 := by
  cases exists_of_le h with
  | intro c hc => exact add_eq_zero_left hc.symm

theorem not_succ_le_self (n : Nat) : ¬ (succ n ≤ n) := by
  induction n with
  | zero => intro h; exact succ_ne_zero 0 (le_zero h)
  | succ k ih => intro h; exact ih (le_of_succ_le_succ h)

theorem lt_irrefl (n : Nat) : ¬ (n < n) := not_succ_le_self n

theorem le_antisymm {a b : Nat} (h1 : a ≤ b) (h2 : b ≤ a) : a = b := by
  cases exists_of_le h1 with
  | intro x hx =>
    cases exists_of_le h2 with
    | intro y hy =>
      rw [hx, add_assoc] at hy
      have h3 := add_eq_zero_left (add_right_eq_self hy.symm)
      rw [hx, h3]
      rfl

theorem lt_trans {a b c : Nat} (h1 : a < b) (h2 : b < c) : a < c :=
  le_trans h1 (le_trans (le_add b 1) h2)

theorem le_of_lt {a b : Nat} (h : a < b) : a ≤ b := le_trans (le_add a 1) h

-- a ≤ b is either a = b or a < b
theorem eq_or_lt_of_le {a b : Nat} (h : a ≤ b) : a = b ∨ a < b := by
  cases h with
  | refl => exact Or.inl rfl
  | step h' => exact Or.inr (succ_le_succ h')

-- divisibility
def dvd (a b : Nat) : Prop := ∃ c, b = a * c

theorem dvd_refl (a : Nat) : dvd a a := ⟨1, (mul_one a).symm⟩
theorem dvd_zero (a : Nat) : dvd a 0 := ⟨0, rfl⟩
theorem dvd_mul_right (a b : Nat) : dvd a (a * b) := ⟨b, rfl⟩
theorem dvd_mul_left (a b : Nat) : dvd a (b * a) := ⟨b, mul_comm b a⟩

theorem dvd_trans {a b c : Nat} (h1 : dvd a b) (h2 : dvd b c) : dvd a c := by
  cases h1 with
  | intro d hd =>
    cases h2 with
    | intro e he =>
      exists d * e
      show c = a * (d * e)
      rw [he, hd, mul_assoc]

theorem dvd_add {a b c : Nat} (h1 : dvd a b) (h2 : dvd a c) : dvd a (b + c) := by
  cases h1 with
  | intro d hd =>
    cases h2 with
    | intro e he =>
      exists d + e
      show b + c = a * (d + e)
      rw [hd, he, mul_add]

theorem dvd_mul_of_dvd {a b : Nat} (c : Nat) (h : dvd a b) : dvd a (c * b) :=
  dvd_trans h (dvd_mul_left b c)

-- if a ∣ b + c and a ∣ b then a ∣ c
theorem dvd_sub_aux1 {a c d e : Nat} (he : a * d + c = a * e) (h : d ≤ e) : dvd a c := by
  cases exists_of_le h with
  | intro k hk =>
    rw [hk, mul_add] at he
    exact ⟨k, add_left_cancel he⟩

theorem dvd_sub_aux2 {a c d e : Nat} (he : a * d + c = a * e) (h : e ≤ d) : dvd a c := by
  cases exists_of_le h with
  | intro k hk =>
    rw [hk, mul_add, add_assoc] at he
    exact ⟨0, add_eq_zero_right (add_right_eq_self he)⟩

theorem dvd_add_right {a b c : Nat} (h1 : dvd a b) (h2 : dvd a (b + c)) : dvd a c := by
  cases h1 with
  | intro d hd =>
    cases h2 with
    | intro e he =>
      rw [hd] at he
      cases le_total d e with
      | inl h => exact dvd_sub_aux1 he h
      | inr h => exact dvd_sub_aux2 he h

-- division with remainder
theorem div_mod (n d : Nat) (hd : 0 < d) : ∃ q r, n = d * q + r ∧ r < d := by
  induction n with
  | zero => exact ⟨0, 0, rfl, hd⟩
  | succ m ih =>
    cases ih with
    | intro q hq =>
      cases hq with
      | intro r hr =>
        cases hr with
        | intro h1 h2 =>
          cases eq_or_lt_of_le h2 with
          | inl h =>
            exists succ q
            exists 0
            constructor
            · rw [h1, ← h]
              rfl
            · exact hd
          | inr h =>
            exists q
            exists succ r
            constructor
            · rw [h1]
              rfl
            · exact h

-- binomial coefficients
def choose : Nat → Nat → Nat
  | _, zero => 1
  | zero, succ _ => 0
  | succ n, succ k => choose n k + choose n (succ k)

theorem choose_zero_right (n : Nat) : choose n 0 = 1 := by
  cases n with
  | zero => rfl
  | succ m => rfl

theorem choose_succ_succ (n k : Nat) : choose (succ n) (succ k) = choose n k + choose n (succ k) := rfl

theorem choose_one (n : Nat) : choose n 1 = n := by
  induction n with
  | zero => rfl
  | succ m ih =>
    show choose m 0 + choose m 1 = succ m
    rw [ih, choose_zero_right, one_add]

theorem choose_lt (n k : Nat) : choose n (succ (n + k)) = 0 := by
  revert k
  induction n with
  | zero => intro k; rfl
  | succ m ih =>
    intro k
    rw [choose_succ_succ, succ_add, ih k, ← add_succ, ih (succ k)]
    rfl

theorem choose_succ_self (n : Nat) : choose n (succ n) = 0 := choose_lt n 0

theorem choose_self (n : Nat) : choose n n = 1 := by
  induction n with
  | zero => rfl
  | succ m ih =>
    show choose m m + choose m (succ m) = 1
    rw [ih, choose_succ_self]
    rfl

-- (k + 1) * C(n + 1, k + 1) = (n + 1) * C(n, k)
theorem succ_mul_choose_zero (k : Nat) : succ k * choose 1 (succ k) = 1 * choose 0 k := by
  cases k with
  | zero => rfl
  | succ j => rfl

theorem succ_mul_choose (n k : Nat) : succ k * choose (succ n) (succ k) = succ n * choose n k := by
  revert k
  induction n with
  | zero => exact succ_mul_choose_zero
  | succ m ih =>
    intro k
    cases k with
    | zero =>
      rw [one_mul, choose_one, choose_zero_right, mul_one]
    | succ j =>
      rw [choose_succ_succ (succ m) (succ j), mul_add, ih (succ j), succ_mul (succ j), ih j,
        choose_succ_succ m j, succ_mul (succ m), mul_add, add_right_comm]

-- partial binomial sums: bsum n a m = C(n,0) a^0 + ... + C(n,m-1) a^(m-1)
def bsum (n a : Nat) : Nat → Nat
  | zero => 0
  | succ m => bsum n a m + choose n m * a ^ m

theorem bsum_succ (n a m : Nat) : bsum n a (succ m) = bsum n a m + choose n m * a ^ m := rfl

-- Pascal's rule, summed
theorem bsum_pascal (n a m : Nat) : bsum (succ n) a (succ m) = bsum n a m * a + bsum n a (succ m) := by
  induction m with
  | zero =>
    show 0 + choose (succ n) 0 * a ^ 0 = 0 * a + (0 + choose n 0 * a ^ 0)
    rw [zero_mul, choose_zero_right, choose_zero_right, zero_add, zero_add]
  | succ k ih =>
    rw [bsum_succ (succ n) a (succ k), ih, choose_succ_succ, add_mul, bsum_succ n a (succ k), bsum_succ n a k,
      add_mul (bsum n a k), pow_succ, mul_assoc (choose n k), add_assoc, add_assoc, add_assoc, add_assoc]
    rw [add_left_comm (choose n k * a ^ k), add_left_comm (bsum n a k)]

-- the binomial theorem for (a + 1)^n
theorem add_one_pow (a n : Nat) : (a + 1) ^ n = bsum n a (succ n) := by
  induction n with
  | zero => rfl
  | succ k ih =>
    rw [pow_succ, ih, bsum_pascal, bsum_succ k a (succ k), choose_succ_self, zero_mul, add_zero, mul_add, mul_one]

-- small facts stated exactly as the Fermat file needs them (so the Game Boy does no unfolding)
theorem lt_succ_self (n : Nat) : n < succ n := Nat.le.refl
theorem lt_of_succ_lt {m p : Nat} (h : succ m < p) : m < p := lt_trans (lt_succ_self m) h
theorem zero_lt_succ (n : Nat) : 0 < succ n := succ_le_succ (zero_le n)
theorem not_two_le_zero (h : 2 ≤ 0) : False := succ_ne_zero 1 (le_zero h)
theorem not_lt_zero {n : Nat} (h : n < zero) : False := succ_ne_zero n (le_zero h)
theorem dvd_succ_mul_choose (n j : Nat) : dvd (succ n) (succ j * choose (succ n) (succ j)) := ⟨choose n j, succ_mul_choose n j⟩
theorem succ_le_refl (j : Nat) : succ j ≤ succ j := Nat.le.refl

-- ring bookkeeping for the Fermat file
theorem bsum_one_eq (p a : Nat) : bsum p a (succ 0) = 1 + p * 0 := by
  rw [bsum_succ, choose_zero_right]
  rfl

theorem bsum_mid_step (p a m x y : Nat) (hx : bsum p a (succ m) = 1 + p * x) (hy : choose p (succ m) = p * y) :
    bsum p a (succ (succ m)) = 1 + p * (x + y * a ^ succ m) := by
  rw [bsum_succ p a (succ m), hx, hy, mul_assoc p y (a ^ succ m), add_assoc 1 (p * x) (p * (y * a ^ succ m)),
    ← mul_add p x (y * a ^ succ m)]

theorem freshman_eq (n a x : Nat) (hx : bsum (succ n) a (succ n) = 1 + succ n * x) :
    (a + 1) ^ succ n = 1 + succ n * x + a ^ succ n := by
  rw [add_one_pow a (succ n), bsum_succ (succ n) a (succ n), hx, choose_self (succ n), one_mul (a ^ succ n)]

theorem fermat_step (s a m k x : Nat) (hx : (a + 1) ^ s = 1 + s * x + a ^ s) (hk : a ^ s + s * m = a + s * k) :
    succ a ^ s + s * m = succ a + s * (x + k) := by
  rw [succ_eq_add_one a, hx, add_assoc (1 + s * x) (a ^ s) (s * m), hk, mul_add s x k, add_comm a 1,
    add_assoc 1 (s * x) (a + s * k), add_assoc 1 a (s * x + s * k), add_left_comm (s * x) a (s * k)]

theorem zero_pow_modeq (n : Nat) : 0 ^ succ n + succ n * 0 = 0 + succ n * 0 := rfl

-- primes and Euclid's lemma
def Prime (p : Nat) : Prop := 2 ≤ p ∧ ∀ m, dvd m p → m = 1 ∨ m = p

-- the two cases of Euclid's step, after dividing p by a: p = a * q + r
theorem euclid_rzero (p b a q : Nat) (hp : Prime p) (h3 : a < p) (h4 : dvd p (a * b)) (h5 : p = a * q + 0) : dvd p b := by
  cases hp.right a ⟨q, h5⟩ with
  | inl h =>
    rw [h, one_mul] at h4
    exact h4
  | inr h =>
    rw [h] at h3
    exact False.elim (lt_irrefl p h3)

theorem euclid_step (p a b q r : Nat) (h4 : dvd p (a * b)) (h5 : p = a * q + r) : dvd p (r * b) := by
  have h6 : p * b = a * b * q + r * b := by
    rw [mul_assoc, mul_comm b q, ← mul_assoc, ← add_mul, ← h5]
  have h7 : dvd p (a * b * q + r * b) := by
    rw [← h6]
    exact dvd_mul_right p b
  exact dvd_add_right (dvd_trans h4 (dvd_mul_right (a * b) q)) h7

-- Euclid: if 0 < a < p and p ∣ a * b then p ∣ b. Strong induction on a, through a bound N.
theorem euclid_aux (p b : Nat) (hp : Prime p) (N : Nat) : ∀ a, a ≤ N → 0 < a → a < p → dvd p (a * b) → dvd p b := by
  induction N with
  | zero =>
    intro a h1 h2
    rw [le_zero h1] at h2
    exact False.elim (lt_irrefl 0 h2)
  | succ N ih =>
    intro a h1 h2 h3 h4
    cases div_mod p a h2 with
    | intro q hq =>
      cases hq with
      | intro r hr =>
        cases hr with
        | intro h5 h6 =>
          cases r with
          | zero => exact euclid_rzero p b a q hp h3 h4 h5
          | succ r =>
            have h7 := le_of_succ_le_succ (le_trans h6 h1)
            exact ih (succ r) h7 (succ_le_succ (zero_le r)) (lt_trans h6 h3) (euclid_step p a b q (succ r) h4 h5)

end Nat
