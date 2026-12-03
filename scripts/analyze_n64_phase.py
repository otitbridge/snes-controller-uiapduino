# SPDX-License-Identifier: MIT
"""Decode sequential UIAPduino phase-comparison epochs from a Mac HID capture."""
import argparse
from collections import Counter
import json
from pathlib import Path
from statistics import mean
from struct import unpack


def read_epochs(path, count):
    first = None
    current = None
    epochs = []
    for line in path.read_text().splitlines():
        words = line.split()
        if not words or words[0] not in ("marker", "phase"):
            continue
        kind, epoch, seq = words[0], int(words[1]), int(words[2])
        if first is None:
            first = epoch
        if epoch == first and current is None:
            continue  # May contain samples acquired before the Mac reader opened.
        if epoch != current:
            if current is not None and len(packets) != 288:
                raise ValueError(f"incomplete epoch {current}: {len(packets)} fragments")
            current = epoch
            marks, packets = {}, {}
        if kind == "marker":
            if packets or seq != len(marks) or not 0 <= seq < 96:
                raise ValueError(f"missing/out-of-order marker {epoch}/{seq}")
            marks[seq] = int(words[3])
            continue
        part = int(words[3])
        key = seq, part
        if key != divmod(len(packets), 3) or not 0 <= seq < 96:
            raise ValueError(f"missing/out-of-order fragment {epoch}/{key}")
        packets[key] = bytes.fromhex(words[4])
        if len(packets) != 288:
            continue
        if len(marks) != 96:
            raise ValueError(f"missing markers in epoch {epoch}: {len(marks)}/96")
        if epochs and epoch != (epochs[-1][0] + 1) % 256:
            raise ValueError("nonconsecutive epochs")
        rows = []
        for i in range(96):
            wire = b"".join(packets[i, j] for j in range(3))
            if len(wire) != 15 or wire[-1] or marks[i] != ((i >= 48) ^ (epoch & 1)):
                raise ValueError(f"invalid envelope {epoch}/{i}")
            start, dt, age, code, lag, raw = unpack("<IHHBB4s", wire[:-1])
            rows.append((marks[i], start, dt, age, code & 15, code >> 4, lag, raw.hex()))
        epochs.append((epoch, rows))
        if len(epochs) == count:
            return epochs
    raise ValueError(f"need {count} complete fresh epochs, got {len(epochs)}")


def summarize(epochs, expected):
    result = {}
    for arm, name in enumerate(("fixed", "ack")):
        statuses, valid_raw, markers = Counter(), Counter(), Counter()
        gaps, intervals, lags, ages = [], [], [], []
        streak = 0
        for _, rows in epochs:
            last_start = last_good = None
            consecutive_failures = 0
            for mode, start, _, age, status, flags, lag, raw in rows:
                if mode != arm:
                    continue
                statuses[status] += 1
                if status == 11:
                    # No usable input in this slot. The gap between valid samples spans it.
                    last_start = None
                    consecutive_failures = 0
                    continue
                if last_start is not None:
                    if start <= last_start:
                        raise ValueError("nonmonotonic trial time")
                    intervals.append((start - last_start) / 48)
                last_start = start
                ages.append(age)
                markers[f"{flags}/{status}"] += 1
                if arm:
                    lags.append(lag)
                if not status:
                    valid_raw[raw] += 1
                    if last_good is not None:
                        gaps.append((start - last_good) / 48)
                    last_good = start
                    consecutive_failures = 0
                else:
                    consecutive_failures += 1
                    streak = max(streak, consecutive_failures)
        result[name] = dict(status=dict(statuses), valid_raw=dict(valid_raw),
                            unexpected_raw=sum(n for raw, n in valid_raw.items() if raw != expected),
                            usb_mask_status=dict(markers), max_failed_streak=streak,
                            max_ok_gap_us=round(max(gaps), 1) if gaps else None,
                            mean_interval_us=round(mean(intervals), 1) if intervals else None,
                            ack_observed_lag_us=[min(lags), max(lags)] if lags else None,
                            se0_age_us_range=[min(ages), max(ages)] if ages else None)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("condition", choices=("neutral", "a"))
    parser.add_argument("--epochs", type=int, default=2)
    args = parser.parse_args()
    if not 1 <= args.epochs < 256:
        parser.error("--epochs must be between 1 and 255")
    epochs = read_epochs(args.log, args.epochs)
    print(json.dumps({"epochs": [e for e, _ in epochs], "condition": args.condition,
                      "arms": summarize(epochs, "00000000" if args.condition == "neutral" else "80000000")},
                     indent=2))
