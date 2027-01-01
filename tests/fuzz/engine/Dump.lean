/- The numbers as the original game has them (add and the others are opaque, with axioms), and `dump`: the goals as tokens in prefix form, for against_lean.py -/
import Lean
open Lean Meta Elab Tactic
inductive MyNat where | zero | succ (n : MyNat)
namespace MyNat
def ofNat : Nat → MyNat | .zero => .zero | .succ n => .succ (ofNat n)
instance (n : Nat) : OfNat MyNat n := ⟨ofNat n⟩
instance : Inhabited MyNat := ⟨zero⟩
opaque add : MyNat → MyNat → MyNat
opaque mul : MyNat → MyNat → MyNat
opaque pow : MyNat → MyNat → MyNat
opaque pred : MyNat → MyNat
opaque fact : MyNat → MyNat
opaque is_zero : MyNat → Prop
def le (a b : MyNat) : Prop := ∃ c, b = add a c
def lt (a b : MyNat) : Prop := le (succ a) b
def dvd (a b : MyNat) : Prop := ∃ c, b = mul a c
def prime (p : MyNat) : Prop := le 2 p ∧ ∀ d, dvd d p → d = 1 ∨ d = p
theorem ind {P : MyNat → Prop} (n : MyNat) (h0 : P 0) (h1 : ∀ d, P d → P (succ d)) : P n := by
  induction n with | zero => exact h0 | succ d hd => exact h1 d hd
theorem cas {P : MyNat → Prop} (n : MyNat) (h0 : P 0) (h1 : ∀ d, P (succ d)) : P n := by
  cases n with | zero => exact h0 | succ d => exact h1 d
end MyNat
partial def ser (e : Expr) (bs : List FVarId := []) : MetaM String := do
  let e := e.consumeMData
  match e with
  | .fvar f => match bs.findIdx? (· == f) with | some i => return s!"#{i}" | none => return s!"{(← f.getUserName).eraseMacroScopes}"
  | .mvar _ => return "?"
  | .forallE n t b _ =>
    if (← isProp t) && !b.hasLooseBVars then return s!"imp {← ser t bs} {← ser b bs}"
    else withLocalDeclD n t fun x => do return s!"all {← ser (b.instantiate1 x) (x.fvarId! :: bs)}"
  | _ =>
    let (f, a) := e.getAppFnArgs
    let sub (n : String) (l : List Expr) : MetaM String := do return " ".intercalate (n :: (← l.mapM (ser · bs)))
    match f, a.toList with
    | ``OfNat.ofNat, [_, .lit (.natVal n), _] => return s!"{n}"
    | ``MyNat.zero, _ => return "0"
    | ``MyNat.succ, l => sub "S" l | ``MyNat.add, l => sub "+" l | ``MyNat.mul, l => sub "*" l | ``MyNat.pow, l => sub "^" l
    | ``MyNat.pred, l => sub "pred" l | ``MyNat.fact, l => sub "fact" l | ``MyNat.is_zero, l => sub "iz" l
    | ``MyNat.le, l => sub "le" l | ``MyNat.lt, l => sub "lt" l | ``MyNat.dvd, l => sub "dvd" l | ``MyNat.prime, l => sub "prime" l
    | ``Eq, [_, x, y] => sub "eq" [x, y] | ``Ne, [_, x, y] => sub "ne" [x, y] | ``Not, [p] => return s!"imp {← ser p bs} False"
    | ``And, l => sub "and" l | ``Or, l => sub "or" l | ``False, _ => return "False" | ``True, _ => return "True"
    | ``Exists, [_, .lam n t b _] => withLocalDeclD n t fun x => do return s!"ex {← ser (b.instantiate1 x) (x.fvarId! :: bs)}"
    | _, _ => let e' := e.headBeta; if e' != e then ser e' bs else return s!"<{← ppExpr e}>"
elab "dump" : tactic => do
  let mut out := "D"
  for g in ← getUnsolvedGoals do
    out := out ++ (← g.withContext do
      let mut s := " | "
      for d in ← getLCtx do
        if d.isImplementationDetail then continue
        let t ← instantiateMVars d.type
        if t.isConstOf ``MyNat then s := s ++ s!"V {d.userName.eraseMacroScopes} ; " else s := s ++ s!"H {← ser t} ; "
      return s ++ "T " ++ (← ser (← instantiateMVars (← g.getType))))
  logInfo out
/-- as Mathlib's `apply ... at`: the first premise that fits -/
elab "apply " t:term:max " att " h:ident : tactic => withMainContext do
  let f ← elabTerm t none true
  let hv := .fvar (← getFVarId h); let ht ← inferType hv
  let mut e := f; let mut ms : Array Expr := #[]; let mut ok := false
  for _ in [0:12] do
    let ty ← whnfCore (← instantiateMVars (← inferType e))
    let .forallE n d _ bi := ty | break
    if (← isProp d) && (← isDefEq d ht) then e := mkApp e hv; ok := true; break
    let m ← mkFreshExprMVar d (if bi.isInstImplicit then .synthetic else .natural) n
    e := mkApp e m; ms := ms.push m
  unless ok do throwError "apply at: nothing fits"
  let g ← getMainGoal
  let g' := (← g.replace (← getFVarId h) (← instantiateMVars e)).mvarId
  let fms ← getMVarsNoDelayed f
  let rest ← (ms.map (·.mvarId!) ++ fms).filterM fun m => return !(← m.isAssigned)
  replaceMainGoal (g' :: rest.toList)
/-- an error is only a message here (Lean stops after a hundred) -/
elab "attempt " t:tacticSeq : tactic => do
  let s ← saveState
  try Term.withoutErrToSorry (Tactic.withoutRecover (evalTactic t))
  catch e => do let m ← e.toMessageData.toString; s.restore; logInfo s!"X {m}"; evalTactic (← `(tactic| all_goals sorry))
