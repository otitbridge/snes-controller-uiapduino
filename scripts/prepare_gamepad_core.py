#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 otitbridge
"""Prepare the isolated experimental gamepad core, retaining both keyboard cores."""
from prepare_sfc_core import main
import argparse

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--dpad', action='store_true', help='prepare the separate DPad/Home comparison')
    group.add_argument('--transport', action='store_true', help='prepare the separate transport candidate')
    group.add_argument('--powera', action='store_true', help='prepare the SFC wired gamepad core')
    args = parser.parse_args()
    main('gamepad-powera' if args.powera else 'gamepad-dpad' if args.dpad else 'gamepad-transport' if args.transport else 'gamepad')
