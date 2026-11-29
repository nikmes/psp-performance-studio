#!/usr/bin/env python3
"""Reconcile an agent's tick count against what reached the trace.

The agent reports how many sampling ticks it ran. Per tick it emits one sample
on the counter stream, plus one memory sample every `rate` ticks starting at
tick 0. So the numbers must close exactly, or the difference must be explained
by reported drops and quarantined files.

    scripts/reconcile.py --trace soak.psptrace --ticks 36002 --rate 60
"""

import argparse
import re
import subprocess
import sys

DEFAULT_CLI = "./build/host-debug/tools/cli/psp-studio-cli"


def summary_of(trace, cli):
    out = subprocess.run([cli, "replay", trace], capture_output=True, text=True, check=True).stdout
    fields = {}
    for line in out.splitlines():
        match = re.match(r"\s*([a-z_]+):\s*(\d+)", line)
        if match:
            fields[match.group(1)] = int(match.group(2))
    return fields


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--trace", required=True)
    parser.add_argument("--ticks", type=int, required=True)
    parser.add_argument("--rate", type=int, default=60)
    parser.add_argument("--cli", default=DEFAULT_CLI)
    args = parser.parse_args()

    summary = summary_of(args.trace, args.cli)
    if "samples" not in summary:
        print("reconcile: not a readable trace", file=sys.stderr)
        return 2

    memory_samples = ((args.ticks - 1) // args.rate) + 1 if args.ticks > 0 else 0
    expected = args.ticks + memory_samples
    present = summary.get("samples", 0)
    drops = summary.get("drops", 0)
    quarantined = summary.get("quarantined", 0)

    print(f"ticks            {args.ticks}")
    print(f"memory samples   {memory_samples} (one per {args.rate} ticks, including tick 0)")
    print(f"expected samples {expected}")
    print(f"present samples  {present}")
    print(f"reported drops   {drops}")
    print(f"quarantined      {quarantined}")

    delta = expected - present - drops
    print(f"unexplained      {delta}")
    if delta == 0:
        print("result: reconciled")
        return 0
    print("result: MISMATCH — explain before publishing", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
