-- numbers

theorem add_zero
  (a : ℕ) :
  a + 0 = a := rfl

theorem add_succ
  (a b : ℕ) :
  a + S b = S (a+b)
  := rfl

theorem zero_add
  (n : ℕ) :
  0 + n = n := by
  induction n with
  | zero => rfl
  | succ d hd =>
   rw [add_succ, hd]

theorem succ_add
  (a b : ℕ) :
  S a + b = S (a+b)
  := by
  induction b with
  | zero => rfl
  | succ d hd =>
   rw [add_succ, hd]
   rfl

theorem add_comm
  (a b : ℕ) :
  a + b = b + a
  := by
  induction b with
  | zero =>
   rw [zero_add]
   rfl
  | succ d hd =>
   rw [succ_add]
   rw [add_succ, hd]

theorem add_assoc
  (a b c : ℕ) :
  a + b + c =
  a + (b + c) := by
  induction c with
  | zero => rfl
  | succ d hd =>
   rw [add_succ, hd]
   rfl

theorem mul_zero
  (a : ℕ) :
  a * 0 = 0 := rfl

theorem mul_succ
  (a b : ℕ) :
  a * S b = a*b + a
  := rfl

theorem zero_mul
  (n : ℕ) :
  0 * n = 0 := by
  induction n with
  | zero => rfl
  | succ d hd =>
   rw [mul_succ, hd]

theorem two_add_two
  : 2 + 2 = 4 := rfl

theorem one_add_one
  : 1 + 1 = 2 := rfl

theorem zero_le'
  (n : ℕ) :
  0 ≤ n :=
  Nat.zero_le n
