"""Shared workspace and import path for benchmark tests."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "benchmarks"))


class BenchmarkCase(unittest.TestCase):
    def workspace(self):
        directory = TemporaryDirectory(dir=Path.cwd())
        self.addCleanup(directory.cleanup)
        return Path(directory.name).resolve()
