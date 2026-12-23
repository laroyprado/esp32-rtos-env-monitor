#!/usr/bin/env python3
"""Check that cpp-can-gateway can decode what the monitor sends.

Runs the simulated monitor on a scenario, which writes a candump log, then replays
that log in the gateway with this repository's contract/signals.cfg and compares the
decoded temperatures with the JSON lines the monitor printed.

    python tools/replay_in_gateway.py --sim build/sim_host --gateway ../cpp-can-gateway/build/cangw \
        --scenario scenarios/heat_up.csv
"""
import argparse
import json
import pathlib
import subprocess
import sys
import tempfile


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--sim", required=True, help="path to the sim_host executable")
    ap.add_argument("--gateway", required=True, help="path to the cangw executable")
    ap.add_argument("--scenario", default="scenarios/heat_up.csv")
    ap.add_argument("--signals", default="contract/signals.cfg")
    args = ap.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        out = pathlib.Path(tmp, "monitor.jsonl")
        log = pathlib.Path(tmp, "monitor.candump")
        subprocess.run([args.sim, "--scenario", args.scenario, "--speed", "100",
                        "--out", str(out), "--candump", str(log)], check=True)

        gw = subprocess.run([args.gateway, "--replay", str(log), "--signals", args.signals],
                            check=True, capture_output=True, text=True)

        mine = [json.loads(l) for l in out.read_text().splitlines() if '"temp_c"' in l]
        theirs = [json.loads(l) for l in gw.stdout.splitlines() if l.strip()]

    if not theirs:
        print("the gateway decoded no frames", file=sys.stderr)
        return 1

    names = {"temp_c", "hum_pct", "press_hpa", "alarm_state", "fault_count"}
    for frame in theirs:
        missing = names - set(frame.get("signals", {}))
        if missing:
            print(f"signals missing in the gateway output: {sorted(missing)}", file=sys.stderr)
            return 1

    # The k-th CAN frame carries the k-th sample line (both are written by alarm_task).
    worst = 0.0
    for sample, frame in zip(mine, theirs):
        worst = max(worst, abs(sample["temp_c"] - frame["signals"]["temp_c"]["value"]))
    print(f"{len(theirs)} frames decoded by the gateway, largest temperature difference {worst:.3f} C")
    return 0 if worst < 0.011 else 1


if __name__ == "__main__":
    sys.exit(main())
