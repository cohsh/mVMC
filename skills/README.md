# mVMC research and development skills

These guides and command-line tools use the C solver and its existing
reference cases. Start from a checkout that includes the matching
`test/python`, `samples` and `tool` directories. Commands below run from the
source root. Use a separate writable directory for each calculation.

| Task | Start here |
|---|---|
| Configure a compiler, numerical libraries and MPI | [Build](mvmc-build/SKILL.md) |
| Generate definitions or check an Expert restart without sampling | [Input](mvmc-input/SKILL.md) |
| Select a pairing space, correlations and projection | [Wave function](mvmc-wavefunction/SKILL.md) |
| Investigate noisy SR steps or failed solves | [Optimization](mvmc-optimization/SKILL.md) |
| Assess acceptance, equilibration and independent runs | [Sampling](mvmc-sampling/SKILL.md) |
| Extract energy, ordered correlations and reciprocal-space paths | [Analysis](mvmc-analysis/SKILL.md) |
| Compare time, memory and precision under matched controls | [Performance](mvmc-performance/SKILL.md) |
| Distinguish numerical, sampling and variational errors | [Validation](mvmc-validation/SKILL.md) |
| Choose regression coverage or diagnose a slow test suite | [Regression guide](mvmc-validation/references/regression.md) |
| Trace a calculation or add a regression | [Development](mvmc-development/SKILL.md) |

## Try a small case

Use a matching test-enabled build. Python 3 and NumPy support the analysis
scripts. Matplotlib is optional for SVG output. Build `mvmc_series` for ordered
series diagnostics. The dimer command runs four short, independent
fixed-state measurements and expects a new directory.

```sh
python3 skills/mvmc-build/scripts/check_build.py build Version_Option SerialMPI_Unit --run
python3 skills/mvmc-input/scripts/check_input.py --build build --json \
  --standard samples/Standard/Hubbard/square/StdFace.def
OMP_NUM_THREADS=1 python3 skills/mvmc-validation/scripts/hubbard_dimer.py \
  build dimer-example --samples 512 --seeds 11 23 47 83
python3 skills/mvmc-analysis/scripts/extract.py energy \
  dimer-example/seed-11/output/zvo_out_001.dat --format json
```

The dimer report separates the exact trial energy, exact ground energy,
sampled mean and checks on the same configurations. A short run can verify
the workflow while leaving statistical precision unresolved. Inspect status
and diagnostic fields before interpreting a number.

## Use with an agent

Each directory contains a standard `SKILL.md` with a name and description.
Read the relevant file directly, or point the agent to its path in the
checkout. For automatic discovery on systems supporting symbolic links,
choose only the desired skills and link them into the project directory
used by [Codex](https://developers.openai.com/codex/skills/) or
[Claude Code](https://code.claude.com/docs/en/skills). For example, the
following optional commands register the performance guide in both clients.
Run them only in a trusted checkout. Keep the links local.

```sh
for location in .agents/skills .claude/skills; do
  mkdir -p "$location"
  target="$location/mvmc-performance"
  if [ ! -e "$target" ] && [ ! -L "$target" ]; then
    ln -s ../../skills/mvmc-performance "$target"
  fi
done
```

For a read-only discovery check, ask the client to use `mvmc-performance`
to plan coverage for `src/mVMC/stcopt_cg.c`. Compare its plan with
`python3 benchmarks/bench.py focus --changed src/mVMC/stcopt_cg.c`.
Expect standard and large. No solver launch is needed.

Use the original checkout paths for commands and references. Reopen the
agent session if its skill list is cached. The CLI tools work without an
agent, account or running service.
