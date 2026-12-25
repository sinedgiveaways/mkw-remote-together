"""Draw docs/images/modes.svg and modes.fr.svg: the ways to play MKW Together (solo, up to 4 on one PC, LAN, LAN over
the internet), for the READMEs.

Why: a picture made elsewhere had the Internet LAN as a VPN and as a chain of PCs; this one is drawn from what the
code does (runtime/sdk/ov/ov_socket.c, internet/lan_route.cjs: a star through the host, 12 PCs, 2 players each), in
code so a change of the numbers is a change of this file, in both languages at once.

Usage: uv run tools/docs/modes_diagram.py   (writes both SVGs; --png DIR also renders them, with cairosvg, to look at)
"""

from __future__ import annotations

import argparse
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "docs/images"

W, H = 1800, 910
INK, DIM, LINE, PANEL = "#1f2d3d", "#5b6b7c", "#8a99a8", "#f4f7fa"
BLUE, GREEN, ORANGE = "#2f7fd8", "#2fae7f", "#e8893a"

TEXT = {
    "en": {
        "title": "Ways to play MKW Together",
        "solo": "SOLO",
        "multi": "ON ONE PC",
        "lan": "LAN",
        "inet": "LAN OVER THE INTERNET",
        "player": "Player",
        "pc": "PC",
        "host": "PC 1 (host)",
        "switch": "Same local network",
        "cloud": "Internet: direct link to the host",
        "solo_note": ["1 PC, 1 player"],
        "multi_note": [
            "Up to 4 players on one PC.",
            "Players 2 to 4: a controller on the PC,",
            "Steam Remote Play Together,",
            "or a browser (up to 3 friends).",
        ],
        "lan_note": [
            "Up to 12 PCs, 2 players each:",
            "24 players.",
            "Player 2 of a PC can be remote",
            "(Steam or browser).",
        ],
        "inet_note": [
            "Up to 12 PCs (the host and 11 friends),",
            "2 players each: 24 players.",
            "Invitation and response codes, no VPN,",
            "no server: each friend links to the host,",
            "which passes on what they send each other.",
        ],
        "foot": "Two PCs at home and a friend far away: all three join the host's internet session "
        "(a PC is either in LAN or in LAN over the internet, not both).",
        "dots": "up to PC 12",
        "legend_pad": "Controller",
        "legend_steam": "Steam Remote Play Together",
        "legend_web": "Browser: Chrome, Edge, Firefox (also on a phone)",
    },
    "fr": {
        "title": "Les façons de jouer à MKW Together",
        "solo": "SOLO",
        "multi": "SUR UN PC",
        "lan": "LAN",
        "inet": "LAN PAR INTERNET",
        "player": "Joueur",
        "pc": "PC",
        "host": "PC 1 (hôte)",
        "switch": "Même réseau local",
        "cloud": "Internet : lien direct avec l'hôte",
        "solo_note": ["1 PC, 1 joueur"],
        "multi_note": [
            "Jusqu'à 4 joueurs sur un PC.",
            "Joueurs 2 à 4 : une manette sur le PC,",
            "Steam Remote Play Together,",
            "ou un navigateur (jusqu'à 3 amis).",
        ],
        "lan_note": [
            "Jusqu'à 12 PC, 2 joueurs chacun :",
            "24 joueurs.",
            "Le joueur 2 d'un PC peut être à",
            "distance (Steam ou navigateur).",
        ],
        "inet_note": [
            "Jusqu'à 12 PC (l'hôte et 11 amis),",
            "2 joueurs chacun : 24 joueurs.",
            "Codes d'invitation et de réponse, sans VPN",
            "ni serveur : chaque ami se relie à l'hôte,",
            "qui transmet ce qu'ils s'envoient.",
        ],
        "foot": "Deux PC chez soi et un ami à distance : les trois rejoignent la session internet de l'hôte "
        "(un PC est soit en LAN, soit en LAN par internet, pas les deux).",
        "dots": "jusqu'au PC 12",
        "legend_pad": "Manette",
        "legend_steam": "Steam Remote Play Together",
        "legend_web": "Navigateur : Chrome, Edge, Firefox (aussi sur téléphone)",
    },
}


class Svg:
    def __init__(self) -> None:
        self.parts: list[str] = []

    def add(self, s: str) -> None:
        self.parts.append(s)

    def text(self, x, y, s, size=18, weight=400, fill=INK, anchor="middle") -> None:
        self.add(
            f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" fill="{fill}" '
            f'text-anchor="{anchor}">{escape(s)}</text>'
        )

    def line(self, x1, y1, x2, y2, color=LINE, width=2.5, dash="", arrow=False) -> None:
        d = f' stroke-dasharray="{dash}"' if dash else ""
        m = ' marker-end="url(#arrow)"' if arrow else ""
        self.add(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="{width}"{d}{m}/>')

    def pc(self, x, y, label, accent=INK, scale=1.0) -> None:
        """A monitor and its tower, centred on x, the top of the screen at y; label above."""
        w, h = 92 * scale, 60 * scale
        self.add(
            f'<rect x="{x - w / 2 - 14 * scale}" y="{y}" width="{w}" height="{h}" rx="6" fill="#ffffff" '
            f'stroke="{accent}" stroke-width="3"/>'
        )
        self.add(
            f'<rect x="{x - w / 2 - 14 * scale + 7}" y="{y + 7}" width="{w - 14}" height="{h - 14}" rx="3" '
            f'fill="#dcebfa"/>'
        )
        self.add(f'<rect x="{x - 24 * scale}" y="{y + h}" width="{20 * scale}" height="{10 * scale}" fill="{accent}"/>')
        self.add(
            f'<rect x="{x - 40 * scale}" y="{y + h + 10 * scale}" width="{52 * scale}" height="5" rx="2" '
            f'fill="{accent}"/>'
        )
        self.add(
            f'<rect x="{x + w / 2 - 6 * scale}" y="{y - 4}" width="{26 * scale}" height="{h + 19 * scale}" '
            f'rx="4" fill="#ffffff" stroke="{accent}" stroke-width="3"/>'
        )
        if label:
            self.text(x, y - 14, label, 18, 700)

    def player(self, x, y, label, color, kind, size=16, cols=2) -> None:
        """A person (head and shoulders) at x, y (the head's centre), the label and how they play under it."""
        k = size / 16
        self.add(f'<circle cx="{x}" cy="{y}" r="{15 * k}" fill="{color}"/>')
        self.add(
            f'<path d="M {x - 24 * k} {y + 42 * k} Q {x - 24 * k} {y + 19 * k} {x} {y + 19 * k} Q {x + 24 * k} '
            f'{y + 19 * k} {x + 24 * k} {y + 42 * k} Z" fill="{color}"/>'
        )
        self.text(x, y + 42 * k + 22, label, size, 700)
        if kind:
            self.ways(x, y + 42 * k + 46, kind, 11 * k, cols)

    # ---- icons, drawn here (simplified, to say how a player plays: no logo file is copied)
    def pad(self, x, y, r) -> None:
        """A controller, centred on x, y, about 2r wide."""
        self.add(
            f'<rect x="{x - r}" y="{y - 0.55 * r}" width="{2 * r}" height="{1.1 * r}" rx="{0.5 * r}" fill="{INK}"/>'
        )
        self.add(f'<rect x="{x - 0.68 * r}" y="{y - 0.08 * r}" width="{0.5 * r}" height="{0.16 * r}" fill="#fff"/>')
        self.add(f'<rect x="{x - 0.51 * r}" y="{y - 0.25 * r}" width="{0.16 * r}" height="{0.5 * r}" fill="#fff"/>')
        self.add(f'<circle cx="{x + 0.42 * r}" cy="{y - 0.15 * r}" r="{0.11 * r}" fill="#fff"/>')
        self.add(f'<circle cx="{x + 0.62 * r}" cy="{y + 0.08 * r}" r="{0.11 * r}" fill="#fff"/>')

    def steam(self, x, y, r) -> None:
        """Steam: a dark disc with its piston (two joined wheels)."""
        self.add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#1b2838"/>')
        self.add(
            f'<line x1="{x - 0.45 * r}" y1="{y + 0.35 * r}" x2="{x + 0.28 * r}" y2="{y - 0.22 * r}" '
            f'stroke="#fff" stroke-width="{0.18 * r}"/>'
        )
        self.add(
            f'<circle cx="{x + 0.3 * r}" cy="{y - 0.25 * r}" r="{0.32 * r}" fill="none" stroke="#fff" '
            f'stroke-width="{0.14 * r}"/>'
        )
        self.add(f'<circle cx="{x - 0.45 * r}" cy="{y + 0.35 * r}" r="{0.2 * r}" fill="#fff"/>')

    def chrome(self, x, y, r) -> None:
        """Chrome: three coloured thirds round a blue centre."""
        import math

        for i, c in enumerate(("#db4437", "#f4b400", "#0f9d58")):
            a0, a1 = math.radians(-150 + 120 * i), math.radians(-30 + 120 * i)
            x0, y0, x1, y1 = x + r * math.cos(a0), y + r * math.sin(a0), x + r * math.cos(a1), y + r * math.sin(a1)
            self.add(f'<path d="M {x} {y} L {x0:.2f} {y0:.2f} A {r} {r} 0 0 1 {x1:.2f} {y1:.2f} Z" fill="{c}"/>')
        self.add(f'<circle cx="{x}" cy="{y}" r="{0.46 * r}" fill="#fff"/>')
        self.add(f'<circle cx="{x}" cy="{y}" r="{0.34 * r}" fill="#4285f4"/>')

    def firefox(self, x, y, r) -> None:
        """Firefox: an orange disc round a purple globe."""
        self.add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#ff7139"/>')
        self.add(f'<circle cx="{x + 0.12 * r}" cy="{y + 0.05 * r}" r="{0.6 * r}" fill="#9059ff"/>')
        self.add(
            f'<path d="M {x - r} {y} A {r} {r} 0 0 1 {x - 0.1 * r} {y - r} Q {x - 0.7 * r} {y - 0.4 * r} '
            f'{x - 0.5 * r} {y + 0.2 * r} Z" fill="#ffbd4f"/>'
        )

    def ways(self, x, y, kinds, r=11, cols=4) -> None:
        """The icons of how a player plays, centred on x from y down, cols to a row."""
        gap = 2.4 * r
        for row in range(0, len(kinds), cols):
            line = kinds[row : row + cols]
            x0 = x - gap * (len(line) - 1) / 2
            for i, k in enumerate(line):
                getattr(self, k)(x0 + i * gap, y + gap * (row // cols), r)

    def note(self, x, y, lines, size=15) -> None:
        for i, s in enumerate(lines):
            self.text(x, y + i * 21, s, size, 400, INK)


def draw(lang: str) -> str:
    t = TEXT[lang]
    s = Svg()
    s.add(
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
        f'font-family="Noto Sans, Segoe UI, Helvetica, Arial, sans-serif">'
    )
    s.add(
        '<defs><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" '
        f'orient="auto-start-reverse"><path d="M 0 0 L 10 5 L 0 10 z" fill="{LINE}"/></marker></defs>'
    )
    s.add(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')
    s.text(W / 2, 62, t["title"], 38, 800)
    panels = [(20, 300), (330, 470), (810, 440), (1260, 520)]
    for x, w in panels:
        s.add(f'<rect x="{x}" y="100" width="{w}" height="700" rx="18" fill="{PANEL}"/>')
    for (x, w), key in zip(panels, ("solo", "multi", "lan", "inet")):
        s.text(x + w / 2, 145, t[key], 24, 800)
    ctrl, remote, p = ["pad"], ["pad", "steam", "chrome", "firefox"], t["player"]

    # SOLO
    cx = 170
    s.pc(cx, 230, f"{t['pc']} 1")
    s.line(cx, 330, cx, 400, arrow=True)
    s.player(cx, 430, f"{p} 1", BLUE, ctrl)
    s.note(cx, 640, t["solo_note"])

    # ON ONE PC: players 1 to 4
    cx = 565
    s.pc(cx, 230, f"{t['pc']} 1")
    xs = [400, 510, 620, 730]
    s.line(xs[0], 352, xs[-1], 352)
    s.line(cx, 330, cx, 352)
    for i, x in enumerate(xs):
        s.line(x, 352, x, 400, arrow=True)
        s.player(x, 430, f"{p} {i + 1}", BLUE if i == 0 else GREEN, ctrl if i == 0 else remote)
    s.note(cx, 640, t["multi_note"])

    # LAN: PC 1 and PC 2 on a switch, up to 12
    s.add(f'<rect x="990" y="260" width="80" height="26" rx="5" fill="#ffffff" stroke="{INK}" stroke-width="2.5"/>')
    for i in range(5):
        s.add(f'<rect x="{998 + i * 14}" y="269" width="8" height="8" fill="{GREEN}"/>')
    s.text(1030, 248, t["switch"], 11, 400, DIM)
    for cx, name in ((905, f"{t['pc']} 1"), (1155, f"{t['pc']} 2")):
        s.pc(cx, 230, name)
        s.line(cx + (55 if cx < 1030 else -70), 273, 990 if cx < 1030 else 1070, 273)
        s.line(cx - 50, 352, cx + 50, 352)
        s.line(cx, 330, cx, 352)
        s.player(cx - 50, 430, f"{p} 1", BLUE, ctrl)
        s.player(cx + 50, 430, f"{p} 2", GREEN, remote)
        s.line(cx - 50, 352, cx - 50, 400, arrow=True)
        s.line(cx + 50, 352, cx + 50, 400, arrow=True)
    s.text(1030, 345, "…  " + t["dots"], 14, 700, DIM)
    s.note(1030, 640, t["lan_note"])

    # LAN OVER THE INTERNET: a star through the host, whose two players sit on its left
    hx, hy = 1560, 205
    s.pc(hx, hy, t["host"], ORANGE)
    s.player(1325, hy + 18, f"{p} 1", BLUE, ctrl, 15)
    s.player(1410, hy + 18, f"{p} 2", GREEN, remote, 15, cols=2)
    s.add(
        f'<path d="M 1495 352 q -10 -22 12 -28 q 6 -24 34 -18 q 16 -16 38 0 q 26 -4 30 20 q 22 6 10 26 z" '
        f'fill="#ffffff" stroke="{ORANGE}" stroke-width="2.5"/>'
    )
    s.line(hx - 6, 300, hx - 6, 312, ORANGE, 3)
    s.text(hx, 380, t["cloud"], 13, 400, DIM)
    friends = [(1350, f"{t['pc']} 2"), (1520, f"{t['pc']} 3"), (1690, f"{t['pc']} 12")]
    for fx, name in friends:
        s.line(hx - 6, 392, fx - 6, 448, ORANGE, 3, "7 6")
        s.pc(fx, 478, name, INK, 0.75)
        s.player(fx - 40, 552, f"{p} 1", BLUE, ctrl, 14)
        s.player(fx + 40, 552, f"{p} 2", GREEN, remote, 14, cols=2)
    s.text(1605, 520, "…", 26, 800, DIM)
    s.note(1520, 696, t["inet_note"], 14)

    lx = W / 2 - 520
    for icon, label in (("pad", t["legend_pad"]), ("steam", t["legend_steam"]), (None, t["legend_web"])):
        if icon:
            getattr(s, icon)(lx, 826, 10)
            s.text(lx + 18, 832, label, 16, 400, INK, "start")
            lx += 40 + len(label) * 8.6
        else:
            s.chrome(lx, 826, 10)
            s.firefox(lx + 26, 826, 10)
            s.text(lx + 44, 832, label, 16, 400, INK, "start")
    s.text(W / 2, 876, t["foot"], 17, 700, INK)
    s.add("</svg>")
    return "\n".join(s.parts) + "\n"


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--png", type=Path, help="also render each SVG to a PNG in this folder (needs cairosvg)")
    args = ap.parse_args()
    for lang, name in (("en", "modes.svg"), ("fr", "modes.fr.svg")):
        svg = draw(lang)
        (OUT / name).write_text(svg, encoding="utf-8")
        print(OUT / name)
        if args.png:
            import cairosvg

            args.png.mkdir(parents=True, exist_ok=True)
            cairosvg.svg2png(bytestring=svg.encode(), write_to=str(args.png / name.replace(".svg", ".png")))


if __name__ == "__main__":
    main()
