"""Quick programmatic inspection of exported frames (no vision needed).

Prints per-frame statistics plus a coarse ASCII map of luminance and redness
so the composition can be sanity-checked from a terminal.
"""

import sys
from pathlib import Path

import numpy as np
from PIL import Image

RAMP = " .:-=+*#%@"


def ascii_map(values: np.ndarray, cols: int = 64) -> list[str]:
    rows, col_count = values.shape
    block = max(1, col_count // cols)
    col_count = min(cols, col_count // block)
    rows = max(1, rows // block)
    cropped = values[: rows * block, : col_count * block]
    pooled = cropped.reshape(rows, block, col_count, block).max(axis=(1, 3))
    # Halve the vertical resolution: terminal characters are about twice as tall as wide.
    row_count = max(1, rows // 2)
    pooled = pooled[: row_count * 2].reshape(row_count, 2, col_count).max(axis=1)
    hi = float(pooled.max())
    if hi <= 1e-5:
        return [" " * col_count for _ in range(row_count)]
    lines = []
    for row in pooled:
        line = "".join(RAMP[min(len(RAMP) - 1, int(v / hi * (len(RAMP) - 1)))] for v in row)
        lines.append(line)
    return lines


def inspect(path: Path) -> None:
    image = np.asarray(Image.open(path).convert("RGB")).astype(np.float32) / 255.0
    r, g, b = image[..., 0], image[..., 1], image[..., 2]
    luminance = 0.2126 * r + 0.7152 * g + 0.0722 * b
    coverage_mask = luminance > 0.02
    coverage = float(coverage_mask.mean())
    warm = (r > 0.12) & (r > g + 0.03) & (r > b + 0.03)
    bright = luminance > 0.05
    print(f"\n== {path.name} ==")
    print(f"  mean luminance   {luminance.mean():.4f}")
    print(f"  peak luminance   {luminance.max():.4f}")
    print(f"  coverage >2%     {coverage * 100:5.1f}%")
    print(f"  mean rgb         ({r.mean():.3f}, {g.mean():.3f}, {b.mean():.3f})")
    print(f"  red dominance    {r.sum() / max(g.sum() + b.sum(), 1e-6):.2f}x (r / g+b)")
    if warm.any():
        wr = r[warm].mean()
        wg = g[warm].mean()
        wb = b[warm].mean()
        print(f"  warm pixels      {warm.mean() * 100:5.1f}%  avg ({wr:.3f}, {wg:.3f}, {wb:.3f})")
    if bright.any():
        br = r[bright].mean()
        bg = g[bright].mean()
        bb = b[bright].mean()
        print(f"  lit pixels       {bright.mean() * 100:5.1f}%  avg ({br:.3f}, {bg:.3f}, {bb:.3f})")
    print("  luminance map:")
    for line in ascii_map(luminance):
        print("   " + line)
    red_ratio = r / (r + g + b + 1e-6)
    print("  redness map (r/(r+g+b)):")
    for line in ascii_map(red_ratio * (luminance > 0.05)):
        print("   " + line)
    print("  coverage grid (% pixels >2% luminance):")
    regions = 4
    h_step = image.shape[0] // regions
    w_step = image.shape[1] // regions
    for ry in range(regions):
        cells = []
        for rx in range(regions):
            block = coverage_mask[ry * h_step : (ry + 1) * h_step, rx * w_step : (rx + 1) * w_step]
            cells.append(f"{block.mean() * 100:5.1f}")
        print("    " + " ".join(cells))


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: inspect_frames.py <frames-dir-or-png>...")
        return 2
    targets: list[Path] = []
    for argument in sys.argv[1:]:
        path = Path(argument)
        if path.is_dir():
            targets.extend(sorted(path.glob("*.png")))
        elif path.is_file():
            targets.append(path)
    if not targets:
        print("no PNG files found")
        return 1
    for target in targets:
        inspect(target)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
