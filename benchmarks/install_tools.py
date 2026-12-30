"""Provision the benchmark environment from its single release declaration."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory


def requirements():
    pin = json.loads(Path(__file__).with_name("speedup-toolkit.json").read_bytes())
    revision = pin["revision"]
    if not re.fullmatch("[0-9a-f]{40}", revision):
        raise ValueError("Expected a full released revision")
    archive = f"https://github.com/cohsh/speedup-toolkit/archive/{revision}.zip"
    return ["numpy", "speedup-toolkit @ " + archive]


def provision(target=None):
    command = [sys.executable, "-m", "pip", "install"]
    if target is None:
        subprocess.run([*command, *requirements()], check=True)
        return
    # CTest uses a private, pin-specific directory. Never change a package
    # used by the interpreter, another build or a running campaign.
    if not target.exists():
        with TemporaryDirectory(dir=target.parent) as directory:
            stage = Path(directory) / "package"
            subprocess.run([*command, "--no-deps", "--target", str(stage), requirements()[1]],
                           check=True)
            stage.rename(target)
    sys.path.insert(0, str(target))
    from provenance import toolkit
    toolkit()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test-target", type=Path)
    provision(parser.parse_args().test_target)
