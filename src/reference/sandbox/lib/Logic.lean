-- Logic: basic facts about the connectives.
import Prelude
universe u

theorem id_imp (p : Prop) : p → p := fun h => h

theorem and_comm {p q : Prop} : p ∧ q ↔ q ∧ p :=
  ⟨fun h => ⟨h.right, h.left⟩, fun h => ⟨h.right, h.left⟩⟩

theorem or_comm {p q : Prop} : p ∨ q ↔ q ∨ p := by
  constructor
  · intro h
    cases h with
    | inl hp => exact Or.inr hp
    | inr hq => exact Or.inl hq
  · intro h
    cases h with
    | inl hq => exact Or.inr hq
    | inr hp => exact Or.inl hp

theorem not_not_intro {p : Prop} (h : p) : ¬¬p := fun hn => hn h

theorem mt {p q : Prop} (h : p → q) (hq : ¬q) : ¬p := fun hp => hq (h hp)

theorem Iff.trans {a b c : Prop} (h₁ : a ↔ b) (h₂ : b ↔ c) : a ↔ c :=
  ⟨fun ha => h₂.mp (h₁.mp ha), fun hc => h₁.mpr (h₂.mpr hc)⟩

theorem Exists.imp {α : Sort u} {p q : α → Prop} (h : ∀ a, p a → q a) : (∃ a, p a) → ∃ a, q a := by
  intro ⟨w, hw⟩
  exact ⟨w, h w hw⟩
