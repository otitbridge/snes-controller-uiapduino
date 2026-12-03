# SPDX-License-Identifier: MIT
"""Summarize the first complete, freshly captured N64 timing epoch in a Mac log."""
import argparse
import collections
import itertools
import struct
from pathlib import Path


def read_epoch(lines):
    epoch = None
    first = True
    parts = {}
    for line in lines:
        if not line.startswith("timing "):
            continue
        _, run, index, part, payload = line.split()
        run, index, part = map(int, (run, index, part))
        if run != epoch:
            first = epoch is None
            epoch = run
            parts.clear()
        if first:
            continue  # This batch may have been captured before the reader opened.
        key = index, part
        data = bytes.fromhex(payload)
        if not (0 <= index < 96 and 0 <= part < 3 and len(data) == 5):
            raise ValueError("Invalid timing fragment")
        if key in parts and parts[key] != data:
            raise ValueError("Conflicting duplicate timing fragment")
        parts[key] = data
        if len(parts) == 288:
            rows = []
            for seq in range(96):
                packet = b"".join(parts[seq, i] for i in range(3))
                if packet[-1] != 0:
                    raise ValueError("Bad packet padding")
                rows.append(struct.unpack("<IHHBB4s", packet[:-1]))
            return epoch, rows
    raise ValueError("No complete fresh epoch (96 samples, three fragments each)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("condition", choices=("neutral", "a"))
    args = parser.parse_args()
    epoch, rows = read_epoch(args.log.read_text().splitlines())
    status_counts = collections.Counter()
    markers = collections.defaultdict(collections.Counter)
    values = collections.Counter()
    last_ok = None
    gaps = []
    wrong_buttons = 0
    for seq, (start, duration, age, code, edge, raw) in enumerate(rows):
        if seq and start <= rows[seq - 1][0]:
            raise ValueError("Non-monotonic capture timestamps")
        status, flags = code & 15, code >> 4
        label = "+".join(name for bit, name in enumerate(("EP1", "EP2", "EP3", "SE0"))
                         if flags & (1 << bit)) or "none"
        status_counts[status] += 1
        markers[label][status] += 1
        if status == 0:
            if last_ok is not None:
                gaps.append(start - last_ok)
            last_ok = start
            values[raw.hex()] += 1
            wrong_buttons += raw[:2] != (b"\x80\x00" if args.condition == "a" else b"\x00\x00")
        else:
            print(f"seq={seq} start_us={start/48:.1f} duration_ticks={duration} "
                  f"status={status} marks={label} prior_SE0_us={age} in_poll_SE0_us={edge}")
    streak = max((len(list(items)) for failed, items in
                  itertools.groupby(rows, lambda row: bool(row[3] & 15)) if failed), default=0)
    print(f"epoch={epoch} condition={args.condition} counts={dict(status_counts)}")
    print("markers -> status counts", {k: dict(v) for k, v in markers.items()})
    print(f"valid_raw={dict(values)} wrong_buttons={wrong_buttons} max_failed_streak={streak}")
    if gaps:
        print(f"max_success_start_gap_us={max(gaps)/48:.1f}")
    print("SE0 age 65535 = unavailable/saturated; in-poll 255 = no timed edge, 254 = saturated.")


if __name__ == "__main__":
    main()
