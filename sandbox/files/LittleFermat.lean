-- Fermat's little theorem: a ^ p ≡ a (mod p) for every prime p.
-- Algebra, divisibility, Euclid's lemma and the binomial theorem come from the
-- Arith library in ROM; this file proves the number theory on top of them.
import Arith
open Nat

-- x ≡ y (mod p), without subtraction
def ModEq (p x y : Nat) : Prop := ∃ m n, x + p * m = y + p * n

-- p divides C(p, k) for 0 < k < p, because k * C(p, k) = p * C(p - 1, k - 1)
theorem dvd_choose (p k : Nat) (hp : Prime p) (h1 : 0 < k) (h2 : k < p) : dvd p (choose p k) := by
  cases k with
  | zero => exact False.elim (not_lt_zero h1)
  | succ j =>
    cases p with
    | zero => exact False.elim (not_lt_zero h2)
    | succ n => exact euclid_aux (succ n) (choose (succ n) (succ j)) hp (succ j) (succ j) (succ_le_refl j) h1 h2 (dvd_succ_mul_choose n j)

-- the middle of the binomial sum is divisible by p:
-- C(p,0) + C(p,1) a + ... + C(p,m) a^m = 1 + p * x  for m < p
theorem bsum_mid (p a m : Nat) (hp : Prime p) : m < p → ∃ x, bsum p a (succ m) = 1 + p * x := by
  induction m with
  | zero => intro h; exact ⟨0, bsum_one_eq p a⟩
  | succ m ih =>
    intro h
    cases ih (lt_of_succ_lt h) with
    | intro x hx =>
      cases dvd_choose p (succ m) hp (zero_lt_succ m) h with
      | intro y hy => exact ⟨x + y * a ^ succ m, bsum_mid_step p a m x y hx hy⟩

-- Fermat's little theorem, by induction on a, using (a + 1)^p ≡ a^p + 1 (mod p)
theorem fermat (p a : Nat) (hp : Prime p) : ModEq p (a ^ p) a := by
  cases p with
  | zero => exact False.elim (not_two_le_zero hp.left)
  | succ n =>
    induction a with
    | zero => exact ⟨0, 0, zero_pow_modeq n⟩
    | succ a ih =>
      cases ih with
      | intro m hm =>
        cases hm with
        | intro k hk =>
          cases bsum_mid (succ n) a n hp (lt_succ_self n) with
          | intro x hx => exact ⟨m, x + k, fermat_step (succ n) a m k x (freshman_eq n a x hx) hk⟩
