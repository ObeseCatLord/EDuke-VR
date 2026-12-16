#!/usr/bin/env python3
"""Compare the button jump with a strong Monke push on the same floor.

Run smoke_xr_scene.py with --script tools/vr/scenes/monke-jump.json and
--env EDUKE32_XR_TEST_MONKE=1 on a playable, flat spawn. Pass its game.log
to this checker. Use an open space to measure height and a low ceiling to
test collision. Use monke-low.json and --low to repeat from a crouch.
Skip title screens and character selection before the scene.
"""
import argparse
from pathlib import Path
import re


def measure(log, low=False):
    before, jump, rest = log.partition("request: xr_press Jump")
    normal, enabled, push = rest.partition("VR monke: on.")
    if not jump or not enabled or push.count("VR monke: fling") != 1:
        raise ValueError("expected a button jump followed by exactly one fling")

    def ticks(block):
        return [(int(z), int(ground)) for z, ground in
                re.findall(r"VR jump: z=(-?\d+) .*?ground=(\d+)", block)]

    def height(start, samples):
        if not start or not start[-1][1] or not samples or not samples[-1][1]:
            raise ValueError("missing grounded start or landing")
        if not any(not ground for _, ground in samples):
            raise ValueError("no airborne ticks")
        return start[-1][0] - min(z for z, _ in samples)

    standing, landed = ticks(before), ticks(normal)
    button = height(standing, landed)
    if low and landed[-1][0] - standing[-1][0] < 1024:
        raise ValueError("player did not crouch before enabling Monke")
    # Use the original standing position for both peaks, even if the
    # player crouched between jumps. PMINHEIGHT leaves 1024 units overhead.
    hand = height(standing, ticks(push))
    ceilings = re.findall(r"VR jump: .*?ceil=(-?\d+)", before)
    if not ceilings:
        raise ValueError("missing ceiling trace")
    ceiling = int(ceilings[-1])
    clearance = standing[-1][0] - ceiling - 1024
    target = min(button * 1.10, clearance)
    if button <= 0 or hand <= 0 or abs(target - hand) > max(384, button * .03):
        raise ValueError(f"height mismatch, button {button}, hand {hand}")
    return button, hand


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--low", action="store_true", help="require a crouched start")
    args = parser.parse_args()
    failed = False
    for path in args.logs:
        try:
            button, hand = measure(path.read_text(errors="replace"), args.low)
            print(f"{path}  button {button}  hand {hand}")
        except (ValueError, OSError) as error:
            print(f"{path}  FAIL  {error}")
            failed = True
    raise SystemExit(int(failed))
