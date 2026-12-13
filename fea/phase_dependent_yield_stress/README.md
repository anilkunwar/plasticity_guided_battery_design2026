# Phase-Dependent $J_2$ Plasticity Model for Hybrid Battery Systems

This repository contains a MOOSE-based phase-field finite element input file (`hybrid_electrolyte.i`) simulating the chemo-mechanical behavior of a solid-state battery system featuring a Lithium electrode and an LLZO (Lithium Lanthanum Zirconium Oxide) solid electrolyte. 

---

## 🎯 Key Feature: Phase-Dependent Yield Stress

In solid-state batteries, the Lithium electrode is ductile and prone to plastic deformation, while the LLZO electrolyte is a brittle ceramic that should remain strictly elastic (or be governed by a separate phase-field fracture model). 

Historically, assigning a global constant `yield_stress` in MOOSE causes **both** phases to yield plastically once the von Mises stress threshold is reached. To resolve this, this input file implements a **phase-dependent yield stress** using MOOSE's `ParsedMaterial` and phase-field switching functions.

### How it Works:
1. **Switching Functions**: 
   - `h(eta)`: Evaluates to ~1 in the Lithium electrode (`eta` ≈ 1) and ~0 elsewhere.
   - `h_phi(phi)`: Evaluates to ~1 in the LLZO electrolyte (`phi` ≈ 1) and ~0 elsewhere.
2. **Yield Stress Formulation**:
   ```moose
   [./yield_stress_prop]
     type = ParsedMaterial
     property_name = yield_stress_prop
     expression = '0.36 * h(eta) + 1e6 * h_phi(phi)'
     material_property_names = 'h(eta) h_phi(phi)'
     outputs = exodus
   [../]
