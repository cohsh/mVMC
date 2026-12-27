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
