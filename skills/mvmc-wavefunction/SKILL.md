---
name: mvmc-wavefunction
description: Choose and compare mVMC pairing orbitals, correlation factors, parameter sharing and quantum-number projections. Use when a trial state vanishes, samples the wrong sector or changes unexpectedly after conversion.
---

# Choose an mVMC trial state

Write down the particle sector, fixed or fluctuating spin component, target
total spin and lattice symmetry. Check which symmetries the Hamiltonian,
boundary phases and trial state preserve. A projection can restrict the
variational search even when the Hamiltonian mixes the requested sectors.

## Choose the pairing space

- For balanced opposite-spin pairs start with `OrbitalAntiParallel` (alias
  `Orbital`) and explicit `2Sz 0`. Equal up and down populations alone do
  not guarantee a singlet.
- For equal-spin pairing inspect `OrbitalGeneral` or the combination of
  `OrbitalAntiParallel` and `OrbitalParallel`. A general orbital can still
  be sampled at fixed spin component. The free-spin choice is `2Sz -1`.
- For fluctuating particle number use the [grand-canonical examples](../../samples/GrandCanonical).
  Both pairing forms require complex parameters. The two forms differ in
  how they encode the same physical pair amplitude. See the
  [paired-state checks](references/paired-states.md) before converting.

Compare parameter maps rather than raw counts. A smaller repeating cell
ties coefficients across sites and can exclude the order under study.
For example, inspect the [4 by 2 square](../../samples/Standard/Hubbard/square/StdFace.def)
with its 2 by 2 subcell, then regenerate with `Wsub = 4` while keeping
`Lsub = 2`. Check which orbital classes split. Rebuild the initial state
in the new basis before comparing optimizations.

## Add correlations deliberately

| Question | First controlled change | Inspect |
|---|---|---|
| Is double occupation too large? | Vary the onsite Gutzwiller coefficient. A negative coefficient suppresses doublons. | Double occupancy and kinetic energy |
| Are charge fluctuations poorly described? | Add or resolve charge Jastrow distance classes. | Density correlations and stability under changes of range |
| Do doublons and holes bind locally? | Compare `DH2` or `DH4` using two or four neighbors per center. | Doublon-hole correlations and repeated neighbors on small lattices |
| Are spin correlations anisotropic? | Examine spin Jastrow where supported. | Longitudinal and transverse correlations and the target spin symmetry |
| Does pairing need occupation dependence? | Compare a BackFlow identity state with the original state before releasing parameters. | Amplitudes, energy, gradients and then time to precision |

Use [the factor definitions](../../doc/en/source/expert.rst) and
[their implementation](../../src/mVMC/projection.c) for signs and normalization.
On sites constrained to single occupancy, double occupation and charge
deviations vanish. Parameters multiplying only these quantities cannot
improve the state and can produce null directions in SR.

For a restricted Boltzmann machine, start from the
[complex RBM fixture](../../test/python/data/GeneralRBM_cmp/namelist.def)
and check the physical, hidden and coupling tables together. The
general-orbital and grand-canonical paths exclude RBM in this version.

## Check the comparison

Inspect [spin and momentum projection](references/paired-states.md) before
attributing a zero overlap to numerical failure. Check that added factors
preserve the requested symmetry. At fixed parameters verify limiting cases
and a few signed amplitudes. Then optimize from several starts and compare
independent measurements of the saved states, including the target order
parameter, uncertainty and cost. A larger parameter space alone does not
establish a better optimized state.

For an automated first pass use the [input checker](../mvmc-input/SKILL.md#check-without-sampling)
on each case. Compare `general_orbitals`, `complex_arithmetic`, `NPara`,
`optimized_slots`, `NSPGaussLeg`, signed `NMPTrans` and `NQPFull`.
The slot count reflects input flags before SR filtering. A null electron
count denotes variable particle number. Confirm the intended state with
amplitudes or observables after the reader accepts the combination.
