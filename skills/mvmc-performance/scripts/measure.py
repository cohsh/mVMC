"""Time one complete command and report its local resource usage as JSON."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import time


def measure(command, directory, log):
    if not hasattr(os, "wait4") or not (sys.platform.startswith("linux") or sys.platform == "darwin"):
        raise OSError("Peak RSS reporting requires Linux or macOS with wait4")
    start = time.monotonic()
    with subprocess.Popen(command, cwd=str(directory), stdout=log, stderr=subprocess.STDOUT) as child:
        _, status, usage = os.wait4(child.pid, 0)
        child.returncode = (os.WEXITSTATUS(status) if os.WIFEXITED(status)
                            else -os.WTERMSIG(status))
    return {"wall_seconds": time.monotonic() - start,
            "max_rss_bytes": usage.ru_maxrss * (1 if sys.platform == "darwin" else 1024),
            "rss_scope": "local child high-water mark, excludes remote ranks",
            "exit_code": child.returncode}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cwd", type=Path, required=True)
    parser.add_argument("--log", type=Path, required=True, help="New log file relative to this shell")
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if len(args.command) < 2 or args.command[0] != "--":
        parser.error("Supply -- followed by the executable and its arguments")
    try:
        with args.log.open("xb") as log:
            result = measure(args.command[1:], args.cwd, log)
    except OSError as exc:
        print(json.dumps({"status": "error", "message": str(exc)}))
        return 2
    result["status"] = "completed" if result["exit_code"] == 0 else "failed"
    print(json.dumps(result, allow_nan=False))
    return 0 if result["exit_code"] == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
