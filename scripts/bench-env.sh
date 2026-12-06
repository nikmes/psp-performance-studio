#!/usr/bin/env bash
# bench-env.sh - the one maintained place for benchmark environment facts.
# The harness refuses to write a result without these and a git commit.
export BENCH_MODEL="${BENCH_MODEL:-PSP Street (E1000), 64 MB}"
export BENCH_CFW="${BENCH_CFW:-ARK-5}"
