#!/usr/bin/env python3
"""Build a small static site from README.md and docs/. No third-party packages."""

import html
import os
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "site"
# Project Pages are served from /<repo>/, not from the domain root.
BASE = os.environ.get("NPP_SITE_BASE", "").rstrip("/")

LINK_MAP = {}

STYLE = """
:root { color-scheme: light dark; --bg:#fff; --fg:#1a1a1a; --mut:#666; --line:#ddd; --code:#f4f4f4; }
@media (prefers-color-scheme: dark) {
  :root { --bg:#151515; --fg:#eee; --mut:#aaa; --line:#333; --code:#202020; }
}
* { box-sizing:border-box }
body { margin:0; background:var(--bg); color:var(--fg); font:16px/1.6 system-ui,sans-serif }
header { border-bottom:1px solid var(--line); padding:1rem 2rem }
header a { color:var(--fg); text-decoration:none; margin-right:1.2rem }
main { max-width:52rem; margin:0 auto; padding:2rem }
h1,h2,h3 { line-height:1.25 }
a { color:#2a6bb5 }
code { background:var(--code); padding:.1rem .3rem; border-radius:3px }
pre { background:var(--code); padding:1rem; overflow-x:auto; border-radius:4px }
pre code { background:none; padding:0 }
table { border-collapse:collapse; width:100% }
th,td { border:1px solid var(--line); padding:.4rem .6rem; text-align:left }
footer { border-top:1px solid var(--line); padding:1rem 2rem; color:var(--mut) }
"""


def inline(text: str) -> str:
    text = html.escape(text)
    text = re.sub(r"`([^`]+)`", r"<code>\1</code>", text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", link, text)
    return text


def link(match: re.Match) -> str:
    label, target = match.group(1), match.group(2)
    if target.endswith(".md"):
        stem = Path(target).stem
        if stem == "README":
            target = f"{BASE}/index.html"
        elif stem in LINK_MAP:
            target = f"{BASE}/docs/{LINK_MAP[stem]}.html"
        else:
            target = "https://github.com/fanxcz/nplusplus/blob/main/" + target
    elif target.startswith("http"):
        return f'<a href="{html.escape(target)}">{label}</a>'
    return f'<a href="{html.escape(target)}">{label}</a>'


def markdown(text: str) -> str:
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            lang = line[3:].strip()
            i += 1
            code = []
            while i < len(lines) and not lines[i].startswith("```"):
                code.append(lines[i])
                i += 1
            i += 1
            cls = f' class="language-{html.escape(lang)}"' if lang else ""
            out.append(f"<pre><code{cls}>{html.escape(chr(10).join(code))}</code></pre>")
            continue
        if line.startswith("#"):
            level = len(line) - len(line.lstrip("#"))
            out.append(f"<h{level}>{inline(line[level:].strip())}</h{level}>")
            i += 1
            continue
        if not line.strip():
            i += 1
            continue
        if line.startswith("|") and i + 1 < len(lines) and re.match(r"^\|[\s:|-]+\|$", lines[i + 1]):
            header = [c.strip() for c in line.strip("|").split("|")]
            i += 2
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip("|").split("|")])
                i += 1
            out.append("<table><thead><tr>" + "".join(f"<th>{inline(c)}</th>" for c in header) + "</tr></thead><tbody>")
            for row in rows:
                out.append("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in row) + "</tr>")
            out.append("</tbody></table>")
            continue
        if line.startswith("- "):
            items = []
            while i < len(lines) and lines[i].startswith("- "):
                items.append(inline(lines[i][2:]))
                i += 1
            out.append("<ul>" + "".join(f"<li>{item}</li>" for item in items) + "</ul>")
            continue
        para = []
        while i < len(lines) and lines[i].strip() and not lines[i].startswith(("#", "```")):
            para.append(lines[i].strip())
            i += 1
        out.append(f"<p>{inline(' '.join(para))}</p>")
    return "\n".join(out)


def page(title: str, body: str) -> str:
    nav = (
        f'<a href="{BASE}/index.html">N++</a>'
        f'<a href="{BASE}/docs/quickstart.html">Начало</a>'
        f'<a href="{BASE}/docs/semantics.html">Семантика</a>'
        f'<a href="{BASE}/docs/embedding.html">Встраивание</a>'
        f'<a href="{BASE}/docs/language.html">Язык</a>'
        f'<a href="{BASE}/docs/commands.html">CLI</a>'
        f'<a href="{BASE}/docs/modes.html">Режимы</a>'
    )
    return (
        "<!doctype html><html lang=\"ru\"><head><meta charset=\"utf-8\">"
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        f"<title>{html.escape(title)}</title><style>{STYLE}</style></head><body>"
        f"<header>{nav}</header><main>{body}</main>"
        '<footer>N++ — статически типизированный язык для нативных приложений.</footer>'
        "</body></html>"
    )


def main() -> None:
    if OUT.exists():
        shutil.rmtree(OUT)
    (OUT / "docs").mkdir(parents=True)
    pages = []
    for src in sorted((ROOT / "docs").rglob("*.md")):
        rel = src.relative_to(ROOT / "docs").with_suffix("")
        dest = "-".join(rel.parts)
        pages.append((src, dest))
        LINK_MAP.setdefault(src.stem, dest)
    for name in ("CHANGELOG.md", "CONTRIBUTING.md", "SECURITY.md"):
        src = ROOT / name
        if src.exists():
            pages.append((src, src.stem))
            LINK_MAP.setdefault(src.stem, src.stem)

    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    (OUT / "index.html").write_text(page("N++", markdown(readme)), encoding="utf-8")
    for src, dest in pages:
        (OUT / "docs" / f"{dest}.html").write_text(
            page(dest, markdown(src.read_text(encoding="utf-8"))), encoding="utf-8"
        )
    aliases = {
        "quickstart": "quickstart",
        "semantics": "semantics",
        "language": "language-spec",
        "embedding": "embedding",
        "benchmarks": "benchmarks",
        "commands": "commands",
        "interpreter": "interpreter-design",
        "jit": "jit-design",
        "modes": "mode-matrix",
    }
    for alias, stem in aliases.items():
        source = LINK_MAP.get(stem, stem)
        src_file = OUT / "docs" / f"{source}.html"
        if src_file.exists() and alias != source:
            shutil.copyfile(src_file, OUT / "docs" / f"{alias}.html")
    print(f"site: {OUT}, {len(pages)} doc pages")


if __name__ == "__main__":
    main()
