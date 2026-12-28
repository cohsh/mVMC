"""Static fixed-work comparison for one validated upstream table."""
from html import escape
from math import ceil, floor, isfinite, log10

from provenance import require


def scatter(points):
    """Use one affine transform of log10(seconds) for both axes."""
    if not points:
        return ""
    times = [v for _, x, y, _ in points for v in (x, y)]
    require(all(isfinite(v) and v > 0 for v in times), "Invalid time on logarithmic axis")
    low, high = floor(log10(min(times))) - .12, ceil(log10(max(times))) + .12
    if high - low < 2:
        low -= 1
        high += 1
    side = 264
    unit = side / (high - low)
    left, top = 68, 16
    right, bottom = left + side, top + side
    height = max(bottom + 56, 54 + 23 * len(points))
    width = max(768, 495 + 9 * max(len(name) for name, *_ in points))
    elements = [f'<div class="timing"><svg xmlns="http://www.w3.org/2000/svg" role="img" '
                f'width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
                '<title>Fixed work in seconds on equal logarithmic axes</title>',
                '<desc>Below the diagonal the fork is faster. Numbers identify table rows. '
                'Only comparable fixed-work times are plotted.</desc>']

    def line(x, y, a, b, stroke="#ccc", dash="none"):
        elements.append(f'<line x1="{x:.2f}" y1="{y:.2f}" x2="{a:.2f}" y2="{b:.2f}" '
                        f'stroke="{stroke}" stroke-dasharray="{dash}"/>')

    def label(x, y, text, anchor="middle", extra=""):
        elements.append(f'<text x="{x:.2f}" y="{y:.2f}" text-anchor="{anchor}"{extra}>'
                        f'{escape(str(text))}</text>')

    for power in range(ceil(low), floor(high) + 1):
        offset = (power - low) * unit
        x, y = left + offset, bottom - offset
        line(x, top, x, bottom)
        line(left, y, right, y)
        tick = f"{10.0**power:g}"
        label(x, bottom + 18, tick)
        label(left - 7, y + 4, tick, "end")
    line(left, top, left, bottom, "black")
    line(left, bottom, right, bottom, "black")
    label(left + side/2, bottom + 43, "Upstream mVMC 1.5.0 (s)")
    middle = top + side/2
    label(14, middle, "Fork (s)", extra=f' transform="rotate(-90 14 {middle:g})"')
    for ratio, dash in ((1, "none"), (2, "6 3"), (5, "3 3"), (10, "1 3")):
        delta = log10(ratio) * unit
        line(left + delta, bottom, right, top + delta, "#555", dash)
        label(right + 6, top + delta + 4, f"{ratio}×", "start")

    def position(x, y):
        return left + (log10(x)-low)*unit, bottom - (log10(y)-low)*unit

    coords = [position(x, y) for _, x, y, _ in points]
    occupied = []
    for index, ((name, _, _, speed), (x, y)) in enumerate(zip(points, coords), 1):
        # Keep markers at their exact times, even when generation times coincide.
        candidates = ((x + dx*r, y + dy*r) for r in range(13, side, 12)
                      for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0),
                                     (-1, -1), (1, 1), (1, -1), (-1, 1)))
        for a, b in candidates:
            if not (left+10 <= a <= right-10 and top+8 <= b <= bottom-8):
                continue
            if all(abs(a-u) > 18 or abs(b-v) > 12 for u, v in coords + occupied):
                occupied.append((a, b))
                line(x, y, a, b, "#777")
                label(a, b + 4, index, extra=' stroke="white" stroke-width="3" paint-order="stroke"')
                break
        else:
            raise ValueError("Too many labels for one timing plot")
        elements.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="3.5"><title>'
                        f'{escape(name)} {speed:.3f}×</title></circle>')
        row = 20 + 23 * index
        label(399, row, index, "end")
        label(412, row, name, "start")
        label(width - 8, row, f"{speed:.3f}×", "end")
    label(412, 20, "Fixed work", "start")
    label(width - 8, 20, "Speedup", "end")
    return "\n".join([*elements, "</svg></div>"])
