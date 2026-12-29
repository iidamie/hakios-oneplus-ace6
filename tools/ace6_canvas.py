#!/usr/bin/env python3
"""Compare PLQ110 display mappings offline, without changing the device configuration."""
import argparse
from dataclasses import dataclass
from fractions import Fraction

PANEL = (1272, 2800)
CANVAS = (1206, 2622)
MODES = ("native", "fit", "fill", "stretch")


@dataclass(frozen=True)
class Mapping:
    panel: tuple
    canvas: tuple
    sx: Fraction
    sy: Fraction

    @property
    def offset(self):
        """Signed inset per edge in panel pixels. Negative values mean clipping."""
        return ((self.panel[0] - self.canvas[0] * self.sx) / 2,
                (self.panel[1] - self.canvas[1] * self.sy) / 2)

    def to_panel(self, u, v):
        left, top = self.offset
        return left + u * self.sx, top + v * self.sy

    def touch(self, x, y):
        """Map a panel pixel index to its continuous canvas position, or None in a bar."""
        if not (0 <= x < self.panel[0] and 0 <= y < self.panel[1]):
            raise ValueError("pixel outside panel")
        left, top = self.offset
        u = (x + Fraction(1, 2) - left) / self.sx
        v = (y + Fraction(1, 2) - top) / self.sy
        if 0 <= u < self.canvas[0] and 0 <= v < self.canvas[1]:
            return u, v
        return None


def mapping(mode, landscape=False):
    if mode not in MODES:
        raise ValueError(mode)
    panel = PANEL[::-1] if landscape else PANEL
    canvas = CANVAS[::-1] if landscape else CANVAS
    if mode == "native":
        canvas = panel
    sx, sy = (Fraction(p, c) for p, c in zip(panel, canvas))
    if mode == "fit":
        sx = sy = min(sx, sy)
    elif mode == "fill":
        sx = sy = max(sx, sy)
    return Mapping(panel, canvas, sx, sy)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--landscape", action="store_true",
                        help="use already oriented panel and canvas coordinates")
    parser.add_argument("--touch", type=int, nargs=2, metavar=("X", "Y"),
                        help="zero-based panel pixel indices")
    args = parser.parse_args()
    width, height = mapping("native", args.landscape).panel
    if args.touch and not (0 <= args.touch[0] < width and 0 <= args.touch[1] < height):
        parser.error(f"touch outside {width}x{height} panel")

    print(f"Panel {width}x{height} px; signed insets per edge (+ bar, - crop)")
    for mode in MODES:
        view = mapping(mode, args.landscape)
        left, top = view.offset
        distortion = (view.sy / view.sx - 1) * 100
        line = (f"{mode:7} {view.canvas[0]}x{view.canvas[1]}  "
                f"inset=({float(left):.3f}, {float(top):.3f}) px  "
                f"y/x change={float(distortion):+.3f}%")
        if args.touch:
            point = view.touch(*args.touch)
            if point is None:
                line += "  outside canvas"
            else:
                u, v = point
                line += f"  canvas=({float(u):.3f}, {float(v):.3f}) px"
                if mode != "native":
                    line += f"  @3x=({float(u / 3):.3f}, {float(v / 3):.3f}) pt"
        print(line)


if __name__ == "__main__":
    main()
