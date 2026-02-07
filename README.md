Below is a **ready-to-drop `README.md`** describing exactly what was done, why, and what remains. It is written for a technical audience reviewing or extending the solver.

---

# adsorptionPimpleFoam

Custom OpenFOAM solver derived from `rhoPimpleFoam` with volumetric adsorption source terms in a **pseudo-homogeneous porous medium**.

This solver is intended as a **first-principles extension**, not a black-box model.

---

## 1. Objective

Add adsorption mass and heat source/sink terms to a compressible PIMPLE-based solver (`rhoPimpleFoam`) assuming:

* Single fluid region (pseudo-homogeneous packed bed)
* No explicit solid-phase momentum
* Adsorption represented as volumetric source terms
* Porosity treated explicitly in governing equations

This repository focuses on **solver infrastructure**, not final adsorption physics.

---

## 2. Base Solver

* OpenFOAM version: **v2212**
* Base solver: `rhoPimpleFoam`
* New solver name: `adsorptionPimpleFoam`

Copied from:

```
$WM_PROJECT_DIR/applications/solvers/compressible/rhoPimpleFoam
```

---

## 3. High-Level Modifications

### Added

* `constant/adsorptionProperties`
* Adsorption source terms in:

  * continuity (`rhoEqn.H`)
  * energy (`EEqn.H`)
* Adsorption-related fields created in `createFields.H`

### Not added (intentionally)

* Multiphase regions
* Solid momentum equation
* Species transport (single-component gas only)

---

## 4. Adsorption Properties Dictionary

File:

```
constant/adsorptionProperties
```

Must contain a valid OpenFOAM header.

Example:

```cpp
FoamFile
{
    version     2.0;
    format      ascii;
    class       dictionary;
    location    "constant";
    object      adsorptionProperties;
}

porosity        0.4;
solidDensity    1200;      // kg/m3
kAds            0.05;      // 1/s
qMax            2.0;       // kg_ads/kg_solid
heatOfAds       -4e5;      // J/kg
```

---

## 5. Reading Adsorption Parameters

In `createFields.H`:

* Scalar values are read using `readScalar`
* Dimensional consistency is enforced using `dimensionedScalar` where required

Example:

```cpp
dictionary adsorptionDict
(
    IOobject
    (
        "adsorptionProperties",
        runTime.constant(),
        mesh,
        IOobject::MUST_READ,
        IOobject::NO_WRITE
    )
);

scalar eps   = readScalar(adsorptionDict.lookup("porosity"));
scalar rhoS  = readScalar(adsorptionDict.lookup("solidDensity"));
scalar kAds  = readScalar(adsorptionDict.lookup("kAds"));
scalar qMax  = readScalar(adsorptionDict.lookup("qMax"));
dimensionedScalar dHads
(
    "dHads",
    dimensionSet(0,2,-2,0,0,0,0), // J/kg
    readScalar(adsorptionDict.lookup("heatOfAds"))
);
```

Warnings about unused variables are expected until all parameters are used.

---

## 6. Adsorption Source Term Definition

Adsorption mass sink (volumetric):

```
mDotAds = (1 - eps) * rhoS * kAds * rho
```

Units:

* `mDotAds`: kg/(m³·s)

This term is:

* Removed from gas-phase mass
* Added as a heat source/sink via `ΔH_ads`

---

## 7. Governing Equation Modifications

### Continuity (`rhoEqn.H`)

Original:

```
∂ρ/∂t + ∇·(ρU) = 0
```

Modified:

```
∂ρ/∂t + ∇·(ρU) = − mDotAds
```

Currently implemented **explicitly**.

---

### Energy (`EEqn.H`)

Added term:

```
+ mDotAds * ΔH_ads
```

Represents heat of adsorption.

---

## 8. Where Adsorption Is Included in the Solver Loop

In `adsorptionPimpleFoam.C`:

* `rhoEqn.H` is included inside the PIMPLE loop:

```cpp
if (pimple.firstIter() && !pimple.SIMPLErho())
{
    #include "rhoEqn.H"
}
```

* Energy equation is solved every outer iteration:

```cpp
#include "EEqn.H"
```

No separate `adsorption.H` file is used; adsorption is embedded directly into the governing equations.

---

## 9. Compilation

From solver directory:

```
wmake
```

Warnings about unused adsorption parameters are acceptable at this stage.

---

## 10. Runtime Behavior and Known Limitations

### Works for:

* Short transient runs
* Small adsorption rates
* Solver infrastructure validation

### Known limitations (by design)

* Adsorption source is **explicit**
* No equilibrium tracking (`q` not stored)
* No capacity limiting
* No implicit stabilization (`fvm::Sp`)

As a result:

* Long-time simulations (e.g. 10 s) **will diverge** for non-zero `kAds`
* Floating point exceptions are expected if adsorption is too strong

This is a **formulation issue**, not a timestep or scheme issue.

---

## 11. Recommended Next Steps (Not Implemented Yet)

To make the solver physically and numerically robust:

1. Introduce adsorbed-phase storage variable `q`
2. Enforce `q ≤ qMax`
3. Limit adsorption rate by available gas mass
4. Implicitize adsorption using `fvm::Sp`
5. Reformulate continuity as:

```
∂(ερ)/∂t + ∇·(ρU) = − mDotAds
```

---

## 12. Scope Statement

This repository demonstrates **how to correctly modify a compressible PIMPLE solver** to include adsorption physics.

It does **not** claim to be a production-ready adsorption model.

---

## 13. License

Same as OpenFOAM (GPL v3).

---

If you want, the next logical commit is:

* converting the adsorption sink to a **semi-implicit bounded source**
* or adding an explicit adsorbed-phase balance equation

Both can be done cleanly on top of this base.
