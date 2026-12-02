#!/usr/bin/env python3
"""Convertit les fiches content/cours/*.pmd pour PlusOS Lite (Python officiel).

    python tools/pmd2lite.py           # écrit python/lite/lfiches.py
    python tools/pmd2lite.py --check   # vérifie qu'il est à jour

Le Python de la calculatrice n'affiche que de l'ASCII : les accents sont
retirés et les formules sont écrites en texte (1/2, x^2, racine(x)...).
"""
import re
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "content" / "cours"
OUT = ROOT / "python" / "lite" / "lfiches.py"
MAX_CHUNK = 200          # caractères par chaîne (lignes de 255 au plus)

SYMBOLS = {
    r"\pi": "pi", r"\theta": "theta", r"\alpha": "alpha", r"\beta": "beta",
    r"\lambda": "lambda", r"\mu": "mu", r"\sigma": "sigma", r"\Delta": "Delta",
    r"\Omega": "Omega", r"\infty": "inf", r"\leq": "<=", r"\geq": ">=",
    r"\neq": "!=", r"\approx": "~", r"\times": "x", r"\div": "/", r"\pm": "+/-",
    r"\to": "->", r"\Rightarrow": "=>", r"\iff": "<=>", r"\in": " dans ",
    r"\R": "R", r"\N": "N", r"\sum": "somme ", r"\int": "integrale ",
    r"\cdot": ".", r"\ldots": "...", r"\cup": " U ", r"\cap": " inter ",
    "\\ ": " ",
}


def group(s: str, i: int) -> tuple[str, int]:
    """Argument {…} ou un seul caractère à partir de s[i]."""
    if i < len(s) and s[i] == "{":
        depth, j = 1, i + 1
        while j < len(s) and depth:
            depth += {"{": 1, "}": -1}.get(s[j], 0)
            j += 1
        return s[i + 1:j - 1], j
    return (s[i], i + 1) if i < len(s) else ("", i)


def math_text(s: str) -> str:
    """Formule LaTeX simplifiée -> texte ASCII lisible."""
    out, i = [], 0
    while i < len(s):
        if s.startswith(r"\frac", i):
            a, i = group(s, i + 5)
            b, i = group(s, i)
            a, b = math_text(a), math_text(b)
            wrap = lambda t: t if re.fullmatch(r"[\w.]+", t) else "(" + t + ")"
            out.append(wrap(a) + "/" + wrap(b))
        elif s.startswith(r"\sqrt", i):
            a, i = group(s, i + 5)
            out.append("racine(" + math_text(a) + ")")
        elif s.startswith(r"\binom", i):
            a, i = group(s, i + 6)
            b, i = group(s, i)
            out.append("C(" + math_text(a) + "," + math_text(b) + ")")
        elif s.startswith(r"\bar", i) or s.startswith(r"\vec", i):
            prefix = "non " if s.startswith(r"\bar", i) else "vec "
            a, i = group(s, i + 4)
            out.append(prefix + math_text(a))
        elif s[i] in "^_":
            op = s[i]
            a, i = group(s, i + 1)
            a = math_text(a)
            out.append(op + (a if len(a) == 1 else "(" + a + ")"))
        elif s[i] == "\\":
            m = re.match(r"\\([A-Za-z]+|.)", s[i:])
            cmd = "\\" + m.group(1)
            out.append(SYMBOLS.get(cmd, m.group(1)))
            i += len(m.group(0))
        elif s[i] in "{}":
            i += 1
        else:
            out.append(s[i])
            i += 1
    return re.sub(r"  +", " ", "".join(out))


def ascii_text(s: str) -> str:
    s = re.sub(r"\$([^$]*)\$", lambda m: math_text(m.group(1)), s)
    s = s.replace("**", "")
    s = s.replace("«", '"').replace("»", '"').replace("²", "^2").replace("°", " deg")
    s = s.replace("×", "x").replace("·", ".").replace("±", "+/-")
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode("ascii")
    return s.replace('"', "'")


def course(path: Path) -> tuple[str, list[str]]:
    title, lines = path.stem, []
    for raw in path.read_text(encoding="utf-8").replace("\r\n", "\n").split("\n"):
        if raw.startswith("@"):
            continue
        if raw.startswith("# "):
            title = ascii_text(raw[2:])
            continue
        if raw.startswith("## "):
            lines += ["", "== " + ascii_text(raw[3:]) + " =="]
        elif raw.startswith("$$"):
            lines.append("    " + math_text(raw.strip("$")))
        elif raw.startswith("- "):
            lines.append("- " + ascii_text(raw[2:]))
        elif raw.startswith(">"):
            lines.append("| " + ascii_text(raw[1:].strip()))
        elif raw.strip():
            lines.append(ascii_text(raw))
    while lines and not lines[0]:
        lines.pop(0)
    return title, lines


def generate() -> str:
    order = []
    levels = ["3e", "2de", "1re", "Tle"]
    for p in SRC.glob("*.pmd"):
        text = p.read_text(encoding="utf-8")
        # Seules les fiches « @lite: oui » vont dans PlusOS Lite : un script
        # Python de la calculatrice est limité à 300 lignes.
        if not re.search(r"^@lite:\s*oui", text, re.M):
            continue
        m = re.search(r"^@ordre:\s*(\d+)", text, re.M)
        lv = re.search(r"^@niveau:\s*(\w+)", text, re.M)
        rank = levels.index(lv.group(1)) if lv and lv.group(1) in levels else 2
        order.append((rank, int(m.group(1)) if m else 99, p))
    out = [
        "# PlusOS Lite : fiches de cours (produit par tools/pmd2lite.py).",
        "# Ne pas modifier : modifier content/cours/*.pmd puis relancer le script.",
        "FICHES = [",
    ]
    for _, _, p in sorted(order):
        title, lines = course(p)
        out.append("  ('" + title + "', [")
        for line in lines:
            # Les longs paragraphes sont coupés en morceaux (lignes <= 255).
            while len(line) > MAX_CHUNK:
                cut = line.rfind(" ", 0, MAX_CHUNK)
                cut = cut if cut > 0 else MAX_CHUNK
                out.append("    '" + line[:cut].replace("'", "\\'") + "',")
                line = line[cut + 1:]
            out.append("    '" + line.replace("'", "\\'") + "',")
        out.append("  ]),")
    out.append("]")
    return "\n".join(out) + "\n"


def main() -> int:
    code = generate()
    if "--check" in sys.argv:
        ok = OUT.exists() and OUT.read_bytes().replace(b"\r\n", b"\n") == code.encode("ascii")
        print("lfiches.py est à jour" if ok else "lfiches.py n'est pas à jour")
        return 0 if ok else 1
    OUT.write_bytes(code.encode("ascii"))
    print(f"{OUT.relative_to(ROOT)} écrit ({code.count(chr(10))} lignes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
