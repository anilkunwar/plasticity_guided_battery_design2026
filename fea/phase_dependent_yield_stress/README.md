# Phase-Dependent $J_2$ Plasticity Model for Hybrid Battery Systems

This repository contains a MOOSE-based phase-field finite element input file (`hybrid_electrolyte.i`) simulating the chemo-mechanical behavior of a solid-state battery system featuring a Lithium electrode and an LLZO (Lithium Lanthanum Zirconium Oxide) solid electrolyte.

---

## 🎯 Key Feature: Phase-Dependent Yield Stress

In solid-state batteries, the Lithium electrode is ductile and prone to plastic deformation, while the LLZO electrolyte is a brittle ceramic that should remain strictly elastic (or be governed by a separate phase-field fracture model).

Assigning a global constant `yield_stress` in MOOSE causes **both** phases to yield plastically once the von Mises stress threshold is reached. To resolve this, this input file implements a **phase-dependent yield stress** using MOOSE's `ParsedMaterial` and phase-field switching functions.

### How it Works:
1. **Switching Functions**:
   - $h(\eta)$: Evaluates to $\approx 1$ in the Lithium electrode ($\eta \approx 1$) and $\approx 0$ elsewhere.
   - $h_\phi(\phi)$: Evaluates to $\approx 1$ in the LLZO electrolyte ($\phi \approx 1$) and $\approx 0$ elsewhere.

2. **Yield Stress Formulation**:
   ```moose
   [./yield_stress_prop]
     type = ParsedMaterial
     property_name = yield_stress_prop
     expression = '0.36 * h(eta) + 1e6 * h_phi(phi)'
     material_property_names = 'h(eta) h_phi(phi)'
     outputs = exodus
   [../]
   ```

   Mathematically, the spatially varying yield stress $\sigma_y(\mathbf{x})$ is defined as:

   ```math
   \sigma_y(\eta, \phi) = \sigma_{y,\text{elec}} \cdot h(\eta) + \sigma_{y,\text{LLZO}} \cdot h_\phi(\phi)
   ```

   - **In the Electrode**: $\sigma_y = 0.36 \cdot 1 + 10^6 \cdot 0 = \mathbf{0.36}$ (Allows $J_2$ plasticity).
   - **In the LLZO**: $\sigma_y = 0.36 \cdot 0 + 10^6 \cdot 1 = \mathbf{1,000,000}$ (Effectively prevents any plastic yielding, ensuring purely elastic behavior).

---

## 📐 Mathematical Formulation of $J_2$ Plasticity

The mechanical response is governed by classical $J_2$ (von Mises) isotropic plasticity with linear isotropic hardening, implemented via a radial return mapping algorithm in MOOSE.

### 1. Strain Decomposition
The total incremental strain is additively decomposed into elastic, plastic, and eigenstrain (e.g., concentration-induced swelling) components:

```math
\Delta \boldsymbol{\varepsilon}_{\text{mech}} = \Delta \boldsymbol{\varepsilon}_{\text{total}} - \Delta \boldsymbol{\varepsilon}^*
```
```math
\Delta \boldsymbol{\varepsilon}_{\text{mech}} = \Delta \boldsymbol{\varepsilon}^e + \Delta \boldsymbol{\varepsilon}^p
```

where:
- $\Delta \boldsymbol{\varepsilon}_{\text{mech}}$ is the mechanical strain increment
- $\Delta \boldsymbol{\varepsilon}^*$ is the eigenstrain increment (phase-dependent, scaled by $h(\eta)$)
- $\Delta \boldsymbol{\varepsilon}^e$ and $\Delta \boldsymbol{\varepsilon}^p$ are elastic and plastic strain increments

### 2. Elastic Predictor
The trial stress is computed assuming a purely elastic step:

```math
\boldsymbol{\sigma}^{\text{trial}} = \boldsymbol{\sigma}_n + \mathbb{C}(\eta, \phi) : \Delta \boldsymbol{\varepsilon}_{\text{mech}}
```

where:
- $\boldsymbol{\sigma}_n$ is the stress at the previous time step
- $\mathbb{C}(\eta, \phi)$ is the phase-interpolated isotropic elasticity tensor, defined as:

```math
\mathbb{C}(\eta, \phi) = h(\eta) \mathbb{C}_{\text{elec}} + (1-h(\eta))\Big[h_\phi(\phi) \mathbb{C}_{\text{LLZO}} + (1-h_\phi(\phi)) \mathbb{C}_{\text{liquid}}\Big]
```

### 3. Yield Function with Phase Dependence
The von Mises equivalent stress $\sigma_{\text{vm}}$ is evaluated from the deviatoric stress tensor $\mathbf{s} = \boldsymbol{\sigma} - \frac{1}{3}\text{tr}(\boldsymbol{\sigma})\mathbf{I}$:

```math
\sigma_{\text{vm}} = \sqrt{\frac{3}{2} \mathbf{s} : \mathbf{s}}
```

The yield function $f$ incorporates the **phase-dependent yield stress** and linear isotropic hardening:

```math
f(\boldsymbol{\sigma}, \bar{\varepsilon}^p, \eta, \phi) = \sigma_{\text{vm}} - \Big( \sigma_y(\eta, \phi) + H \bar{\varepsilon}^p \Big) \leq 0
```

Expanding the phase-dependent yield stress:

```math
f = \sigma_{\text{vm}} - \Big( \sigma_{y,\text{elec}} \cdot h(\eta) + \sigma_{y,\text{LLZO}} \cdot h_\phi(\phi) + H \bar{\varepsilon}^p \Big) \leq 0
```

where:
- $\bar{\varepsilon}^p$ is the accumulated equivalent plastic strain (`effective_plastic_strain` in MOOSE)
- $H$ is the hardening modulus (`hardening_constant = 100` in the input file)
- $\sigma_{y,\text{elec}} = 0.36$ (yield stress of the Lithium electrode)
- $\sigma_{y,\text{LLZO}} = 10^6$ (artificially high yield stress to enforce elastic behavior in LLZO)

**Yield Condition**:
- If $f \leq 0$: Elastic response (no plastic deformation)
- If $f > 0$: Plastic yielding occurs

### 4. Plastic Flow Rule (Radial Return Mapping)
When $f > 0$, the material yields. The plastic strain increment is determined by the **associative flow rule**:

```math
\Delta \boldsymbol{\varepsilon}^p = \Delta \gamma \frac{\partial f}{\partial \boldsymbol{\sigma}} = \Delta \gamma \frac{3}{2} \frac{\mathbf{s}^{\text{trial}}}{\sigma_{\text{vm}}^{\text{trial}}}
```

where:
- $\Delta \gamma$ is the plastic multiplier (consistency parameter)
- $\mathbf{s}^{\text{trial}}$ is the deviatoric trial stress
- $\sigma_{\text{vm}}^{\text{trial}}$ is the von Mises stress from the trial state

The plastic multiplier $\Delta \gamma$ is solved iteratively to satisfy the **consistency condition** $f = 0$:

```math
\Delta \gamma = \frac{\sigma_{\text{vm}}^{\text{trial}} - \Big(\sigma_y(\eta, \phi) + H \bar{\varepsilon}_n^p\Big)}{3G + H}
```

where $G$ is the shear modulus.

The stress is then updated (returned) to the yield surface:

```math
\boldsymbol{\sigma}_{n+1} = \boldsymbol{\sigma}^{\text{trial}} - 2G \Delta \gamma \frac{3}{2} \frac{\mathbf{s}^{\text{trial}}}{\sigma_{\text{vm}}^{\text{trial}}}
```

The accumulated plastic strain is updated as:

```math
\bar{\varepsilon}_{n+1}^p = \bar{\varepsilon}_n^p + \Delta \gamma
```

---

## ⚙️ Physics & Modeling Details

### 1. Phase-Field Evolution
- **Variables**:
  - `eta`: Order parameter for the electrode active material.
  - `phi`: Order parameter for the solid electrolyte (LLZO) / liquid phase.
  - `c`: Lithium ion solute concentration.
  - `pot`: Electric overpotential.
- **Governing Equations**: Coupled Cahn-Hilliard (for `c`) and Allen-Cahn (for `eta`, `phi`) equations, driven by a total free energy functional ($F_{\text{chem}} + F_{\text{mech}}$).

### 2. Chemo-Mechanical Coupling
- **Eigenstrain**: Concentration-induced and phase-transformation-induced volumetric expansion is applied primarily to the electrode phase via the $h(\eta)$ prefactor:

  ```math
  \boldsymbol{\varepsilon}^* = h(\eta) \cdot \boldsymbol{\varepsilon}^*_{\text{base}}
  ```

- **Elastic Properties**: Young's modulus ($E_{\text{eff}}$) and Poisson's ratio ($\nu_{\text{eff}}$) are interpolated across phases using the switching functions:

  ```math
  E_{\text{eff}} = h(\eta) E_{\text{elec}} + (1-h(\eta))\Big[h_\phi(\phi) E_{\text{LLZO}} + (1-h_\phi(\phi)) E_{\text{liquid}}\Big]
  ```

### 3. Plastic Free Energy
The plastic work term is defined but deactivated for thermodynamic feedback:

```math
F_{\text{mech}} = F_{\text{el}} + \frac{1}{2} H (\bar{\varepsilon}^p)^2
```

In the input file, $H$ is set to `0` in `elastic_plastic_free_energy`, meaning plastic dissipation is tracked (`viz_ep`) but does not alter the chemical potential driving phase evolution.

---

## 📊 Post-Processing & Visualization

The input file is configured to output several critical mechanical variables to the Exodus file for visualization in ParaView:

| Variable Name | Description | Purpose |
| :--- | :--- | :--- |
| `viz_ep` | Accumulated equivalent plastic strain ($\bar{\varepsilon}^p$) | Visualize plastic zones (should be strictly confined to the $\eta$ phase). |
| `stress_vm` | Von Mises stress ($\sigma_{\text{vm}}$) | Verify that stress in LLZO stays below the artificial $10^6$ threshold, and electrode stress caps near the yield surface. |
| `stress_hydro` | Hydrostatic stress ($\frac{1}{3}\text{tr}(\boldsymbol{\sigma})$) | Critical for analyzing stress-assisted lithium diffusion and void formation. |
| `stress_xx`, `stress_yy`, `stress_zz` | Normal stress components | Evaluate directional stress states at the electrode/electrolyte interface. |
| `viz_Fel` | Elastic strain energy density ($F_{\text{el}}$) | Monitor stored elastic energy driving phase evolution or potential fracture. |

---

## 🚀 How to Run

Ensure that the MOOSE environment is activated. Run the simulation using the standard MOOSE execution command:

```bash
mpiexec -n 4 ~/moose/framework/app/moose-opt -i hybrid_electrolyte.i
```

*(Adjust the number of processors `-n` and the path to `moose-opt` based on the local setup).*
