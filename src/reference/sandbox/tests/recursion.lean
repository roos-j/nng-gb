import Prelude
def f : Nat → Nat → Nat
  | Nat.zero, _ => Nat.zero
  | Nat.succ k, y => match y with
    | Nat.zero => k
    | Nat.succ _ => f k y
#reduce f 3 2
