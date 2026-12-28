"""Check the CLI planner and campaign boundaries without timing any programs."""
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from benchmark_case import BenchmarkCase
from provenance import candidate_settings
import workflow


class Workflow(BenchmarkCase):
    def test_focus(self):
        self.assertEqual(workflow.focus(None, changed=["README.md"])["suites"], ["standard"])
        selection = workflow.focus(None, changed=["src/mVMC/stcopt_pdposv.c", "src/mVMC/qp.c"])
        self.assertEqual(tuple(selection["suites"]), workflow.SUITES)
        with self.assertRaises(ValueError):
            workflow.focus(None, changed=["../other"])
        repo = self.workspace()
        (repo / ".git").mkdir()
        with patch.object(workflow, "output", side_effect=[
                "a" * 40, "b" * 40, "src/mVMC/average.c", "+#pragma omp parallel"]):
            self.assertIn("scaling", workflow.focus(repo)["suites"])

    def test_solver_alternatives(self):
        choices = ["spin", "reuse", "stream", "sr-cg", "sr-sample"]
        groups = workflow.variants(choices, True)
        self.assertEqual(groups[0], [])
        self.assertEqual(len({tuple(g) for g in groups}), 24)
        self.assertEqual(candidate_settings(["stream"]), {"MVMC_STREAM_SR": "1"})
        for group in groups:
            self.assertEqual(len(candidate_settings(group)), len(group))
        with self.assertRaises(ValueError):
            workflow.variants(choices, False)
        with self.assertRaises(ValueError):
            workflow.variants(["spin", "spin"], True)

    def test_sweep_resume(self):
        args = SimpleNamespace(suite="standard", since=None, changed=[], candidate_option=["spin"],
                               sweep=True, _selected={}, candidate_id="a" * 40, base_id=None, fresh=False,
                               version="v2", reference="upstream", out=self.workspace() / "group",
                               resume=False)
        seen = []

        def visit(job):
            seen.append((job.out.name, job.resume))
            if not job.resume:
                job.out.mkdir()

        with patch("toolchain.prepare", side_effect=lambda job: job), patch.object(
                workflow, "measure", side_effect=visit):
            paths = workflow.automate(args)
            paths[1].rmdir()
            args.resume = True
            self.assertEqual(workflow.automate(args), paths)
            self.assertEqual(seen[-2:], [("standard-default", True), ("standard-spin", False)])
            args.fresh = True
            with self.assertRaisesRegex(ValueError, "Changed workflow"):
                workflow.automate(args)
            self.assertEqual(len(seen), 4)


if __name__ == "__main__":
    unittest.main()
