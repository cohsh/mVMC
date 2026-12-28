# A Hubbard dimer with three independent checks

Use the [comparison script](../scripts/hubbard_dimer.py) with Python 3,
NumPy and the full source tree. It uses the existing
[Expert fixture writers](../../../test/python/nbodyg_exact_oracle.py),
the [measurement reader](../../mvmc-analysis/scripts/mvmc_data.py) and
[replica statistics](../../mvmc-sampling/scripts/diagnose.py).
Each seed runs one serial solver process in a new directory. Keep its
`run.log`, definitions and data together. Use a new destination on repeat.

## Fix the basis and the Hamiltonian

The model has one bond, hopping −1 in each direction for each spin,
on-site repulsion 4, one up electron and one down electron. A periodic
two-site lattice can count the same bond twice. Check the four directed
spin-resolved rows in `trans.def`. The positive transfer coefficient in
that file enters the [local Hamiltonian](../../../src/mVMC/calham_real.c)
with a minus sign.

In up-then-down Fock order the pair matrix has diagonal entries 1/2 and
off-diagonal entries 1. This yields a covalent singlet plus half the even
doublon state, up to normalization. The singlet block has diagonal entries
0 and 4 and off-diagonal entries −2. The remaining triplet and odd doublon
have energies 0 and 4. All energies here refer to the whole dimer.

## Read the JSON report

1. **Variational gap.** Exact diagonalization gives `ground_energy` equal to
   2 − 2√2. The fixed state has `fixed_energy` equal to −0.8, so its
   `variational_gap` is approximately 0.0284271 even with infinite sampling.
2. **Numerical identities.** The exact local energies are −1 for separated
   electrons and 0 for a doublon. On the sampled configurations the energy
   must equal total double occupancy minus one. The measured hopping
   and interaction terms must also reconstruct the same energy. An
   `identity_failure` warrants checking operator order, sign and state
   consistency before changing the sampling budget.
3. **Statistical error.** Compare `measured_minus_fixed` with `sampling.se`
   from equal-budget seed means. `deviation_in_se` is descriptive. A short
   four-seed example is a workflow check. Use more independent starts
   and vary the warmup and measurement length to investigate a persistent
   shift. The exact total double occupancy is 0.2.

An `estimated` result means that replica scatter could be measured.
With one seed or identical replica means, `inconclusive` leaves the standard
error and standardized deviation null. Both statuses exit successfully.
Failed numerical identities return 1. A solver error, malformed record or
existing destination returns 2. Retain such runs in the record of attempts.

## Distinguish a singular projection term from a node

Run the [projected dimer regression](../../../test/python/runtest_projected_dimer.py)
from the repository root. Run the first command with a test build.
Use the second only with MPI enabled.

```sh
check=skills/mvmc-build/scripts/check_build.py
python3 "$check" build ProjectedDimer_np1 ClassicPfaffianLegacyExecutionAB_Unit \
  Canonical_SP_SlaterDiff_PFONLY_omp1 Canonical_SP_SlaterDiff_PFONLY_omp4 --run
python3 "$check" build-mpi ProjectedDimer_np2_mpi ProjectedDimer_np4_mpi --run
```

For one up and one down electron, each component Pfaffian equals one entry
of the pair matrix. Let T swap the two sites. Project with equal weights
for the identity and T. Up to normalization, both input families below
give the same matrix after averaging F and T F Tᵀ.

```text
A(λ) = [[λ, 1], [1, λ]]
B(λ) = [[1, 2], [0, 2λ − 1]]
```

At λ = 1/2 each configuration in B has one zero component. The projected
probabilities in site order (0,0), (0,1), (1,0), (1,1) are 0.1, 0.4, 0.4
and 0.1. A hop may restore a zero component. Omitting that term when
evaluating the destination changes both transition rates and hopping
observables.

The derivative of the lower right entry of B is 2 even at its zero.
The exact energy along this family is (4λ² − 4λ)/(1 + λ²), with slope
0.64 at λ = 1/2. The one-step SR test activates only the lower right
entry and compares the update after removing the global parameter
rescaling. The sampled variance cancels in this scalar equation when
both energy levels occur. A separate four-electron test checks nonempty
Pfaffian minors against finite differences.

Use the node control to check the opposite failure. Opposite diagonal
entries cancel under translation, so no doublon can be sampled. The
energy and sampled second moment vanish. The regression checks that
only the relative variance is undefined. The true second moment can
include contributions from the excluded nodes.

A rank with zero local weight, or no assigned components, still participates
in the full projected sum. The four-rank test exercises both conditions.
