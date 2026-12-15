#!/usr/bin/env python3
# @file    check_contrast.py
# @brief   Checks the WCAG AA contrast of the design tokens, light and dark
# @author  Drazen Plavsic
# @date    2026-12-15
#
# Reads design/tokens.css (the :root block and the [data-theme="dark"] block)
# and checks every text/background pair the UI uses: 4.5:1 for text, 3:1 for
# borders and focus rings. A filled button needs no 3:1 against its
# surface (its label identifies it); its focus ring does. Exits with 1 if a
# pair fails.
#
# Usage: tools/check_contrast.py [path/to/tokens.css]
import re
import sys
from pathlib import Path

TEXT = 4.5
UI = 3.0
BACKGROUNDS = ["bg", "surface", "surface-sunken"]

# (foreground, [backgrounds], minimum)
PAIRS = [
    *[(fg, BACKGROUNDS, TEXT) for fg in [
        "text", "text-muted", "link", "income", "expense", "transfer",
        "negative", "warning", "success", "estimated", "sync-pending",
        "sync-rejected"]],
    ("text", ["sidebar", "accent-soft"], TEXT),
    ("text-muted", ["sidebar"], TEXT),
    ("link", ["accent-soft"], TEXT),
    ("on-accent", ["accent", "accent-hover"], TEXT),
    ("surface", ["negative"], TEXT),  # hovered danger button
    ("surface", ["sync-rejected", "sync-pending"], TEXT),  # outbox badge on the phone tab bar
    ("text-muted", ["accent-soft"], TEXT),  # muted text in a selected row
    ("negative", ["negative-soft"], TEXT),
    ("warning", ["warning-soft"], TEXT),
    ("text", ["negative-soft", "warning-soft"], TEXT),
    ("border", ["surface", "surface-sunken", "bg"], UI),
    ("focus", ["surface", "bg"], UI),
]


def block(css: str, selector: str) -> dict[str, str]:
    match = re.search(re.escape(selector) + r"\s*\{(.*?)\n\}", css, re.S)
    if not match:
        sys.exit(f"no {selector} block")
    return dict(re.findall(r"--color-([\w-]+):\s*(#[0-9a-fA-F]{6})\s*;", match.group(1)))


def luminance(hex_colour: str) -> float:
    def channel(c: int) -> float:
        c = c / 255
        return c / 12.92 if c <= 0.03928 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (int(hex_colour[i:i + 2], 16) for i in (1, 3, 5))
    return 0.2126 * channel(r) + 0.7152 * channel(g) + 0.0722 * channel(b)


def contrast(a: str, b: str) -> float:
    la, lb = sorted((luminance(a), luminance(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)


def main() -> int:
    path = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).parent.parent / "design" / "tokens.css")
    css = path.read_text()
    light = block(css, ":root")
    themes = {"light": light, "dark": {**light, **block(css, '[data-theme="dark"]')}}
    failed = 0
    for theme, colours in themes.items():
        for fg, bgs, minimum in PAIRS:
            for bg in bgs:
                if fg not in colours or bg not in colours:
                    print(f"FAIL {theme}: --color-{fg} or --color-{bg} missing")
                    failed += 1
                    continue
                ratio = contrast(colours[fg], colours[bg])
                ok = ratio >= minimum
                failed += not ok
                if not ok or "-v" in sys.argv:
                    print(f"{'ok  ' if ok else 'FAIL'} {theme:5} {fg:>14} on {bg:<15} {ratio:5.2f} (>= {minimum})")
    checked = sum(len(bgs) for _, bgs, _ in PAIRS) * len(themes)
    print(f"{checked - failed}/{checked} pairs pass")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
