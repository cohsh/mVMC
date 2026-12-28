# Report a matched experiment

Run one frozen-state job per seed, with the same number of observations,
warmup and estimator in each replica. For the simple case below use one
MPI chain per job and the same seed list across cases. A different starting
seed does not by itself guarantee disjoint parallel streams. Check the actual
streams and establish equilibration before declaring independence.

Save a JSON manifest like this, with paths relative to the manifest. Replace
the illustrative workload and binary identifiers with exact versioned IDs.
The energy files must each contain a single ordinary six-field PhysCal result.

```json
{
  "workload": "square-4x2-fixed-state-1",
  "samples_per_replica": 1000,
  "independent_fixed_state": true,
  "fixed_work": true,
  "cases": [
    {"name":"serial","binary_id":"revision-A","ranks":1,"threads":1,
     "replicas":[{"seed":11,"cost":"a/cost.json","energy":"a/zvo_out_001.dat"},
                 {"seed":23,"cost":"b/cost.json","energy":"b/zvo_out_001.dat"}]},
    {"name":"threaded","binary_id":"revision-A","ranks":1,"threads":4,
     "replicas":[{"seed":11,"cost":"c/cost.json","energy":"c/zvo_out_001.dat"},
                 {"seed":23,"cost":"d/cost.json","energy":"d/zvo_out_001.dat"}]}
  ]
}
```

```sh
python3 skills/mvmc-performance/scripts/report.py cases.json --target-se 0.001
```

Two seeds illustrate the schema. Use enough replicas to assess between-run
variability. Set `fixed_work` to true only after checking the total proposal
and sample counts, including the number of independent MPI groups. Without
that confirmation the report retains the raw costs and withholds speed ratios
and precision projections. The first case is the speed reference. Parallel efficiency divides
the speedup by the worker-count ratio for one binary with fixed work.
Projected seconds scale total replica time by the squared ratio of observed
to requested SE. This assumes repetition of equally costly independent jobs,
including each job's startup. It is a planning estimate. Bias, thermalization,
multiple simultaneous observables and the time of concurrent jobs require
separate analysis. Distinct revisions can be compared for cost, but their
speed ratio includes algorithm changes.
