#!/usr/bin/env python3
"""Builds web/manual.html (illustrated manual for the website) from docs/MANUAL.md."""
import markdown, re, shutil, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
md = (root / "docs/MANUAL.md").read_text()
md = md.replace("images/manual/", "manual/")
md = re.sub(r'^# .*\n', '', md, count=1)
html = markdown.markdown(md, extensions=["tables", "md_in_html", "toc"])
# give every h2 an id for the contents list
toc, n = [], 0
def h2(m):
    global n; n += 1
    t = re.sub('<[^>]+>', '', m.group(1)); toc.append((n, t))
    return f'<h2 id="s{n}"><span class="num">{n:02d}</span>{m.group(1)}</h2>'
html = re.sub(r'<h2[^>]*>(.*?)</h2>', h2, html)
html = re.sub(r'<img src="([^"]+)" width="(\d+)"', lambda m: f'<img src="{m.group(1)}" style="width:{m.group(2)}px"', html)
html = html.replace("<table>", '<div class="tw"><table>').replace("</table>", "</table></div>")
nav = "".join(f'<a href="#s{i}">{t}</a>' for i, t in toc)
dst = root / "web/manual"
if dst.exists(): shutil.rmtree(dst)
shutil.copytree(root / "docs/images/manual", dst)
page = f"""<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Epsilon Halo · Manual</title>
<style>
@font-face {{ font-family:"Epsilon Dial"; src:url("fonts/EpsilonDial-Regular.ttf"); font-weight:400; }}
@font-face {{ font-family:"Epsilon Dial"; src:url("fonts/EpsilonDial-Bold.ttf"); font-weight:700; }}
:root {{ --bg:#090d15; --surface:#101726; --line:#2a3754; --ink:#eef4fc; --muted:#9eacc4; --ice:#8fd8ff; --bass:#ffb36b; }}
* {{ box-sizing:border-box; }}
body {{ margin:0; color:var(--ink); font:16px/1.6 -apple-system, "Segoe UI", Roboto, sans-serif;
       background:radial-gradient(1000px 700px at 30% 0%, #12264a 0%, var(--bg) 60%) fixed, var(--bg); }}
header {{ display:flex; align-items:flex-end; gap:22px; padding:26px 28px 10px; max-width:1100px; margin:auto; flex-wrap:wrap; }}
.word {{ font:700 18px "Epsilon Dial", sans-serif; letter-spacing:.28em; }}
.title {{ font:700 32px "Epsilon Dial", sans-serif; letter-spacing:.22em; background:linear-gradient(90deg,#fff,var(--ice));
         -webkit-background-clip:text; background-clip:text; color:transparent; }}
.go {{ margin-left:auto; display:flex; gap:10px; }}
.go a {{ color:#07101c; background:linear-gradient(#bfe9ff,#6cc4f0); padding:8px 16px; border-radius:10px; font-weight:700;
        text-decoration:none; letter-spacing:.08em; font-size:13px; }}
.go a.ghost {{ background:none; color:var(--ice); border:1px solid var(--ice); }}
nav {{ max-width:1100px; margin:6px auto 0; padding:0 28px; display:flex; flex-wrap:wrap; gap:6px; }}
nav a {{ font-size:12.5px; color:var(--muted); border:1px solid var(--line); border-radius:999px; padding:4px 11px; text-decoration:none; }}
nav a:hover {{ color:var(--ink); border-color:var(--ice); }}
main {{ max-width:1100px; margin:auto; padding:10px 28px 60px; }}
h2 {{ font:700 22px "Epsilon Dial", sans-serif; letter-spacing:.08em; margin:46px 0 14px; padding-top:12px; border-top:1px solid var(--line); }}
h2 .num {{ color:var(--ice); margin-right:14px; font-size:15px; }}
h3 {{ color:var(--ice); letter-spacing:.06em; margin:26px 0 8px; font-size:17px; }}
p, li {{ color:#d6e0ee; }} strong {{ color:var(--ink); }} a {{ color:var(--ice); }}
code {{ background:#18223a; padding:1px 6px; border-radius:6px; font-size:.92em; }}
img {{ max-width:100%; border-radius:12px; display:block; margin:14px 0; border:1px solid var(--line); }}
.tw {{ overflow-x:auto; margin:12px 0; }}
table {{ border-collapse:collapse; width:100%; background:rgba(16,23,38,.85); border-radius:12px; overflow:hidden; font-size:14.5px; }}
th, td {{ padding:10px 12px; border-bottom:1px solid var(--line); text-align:left; vertical-align:middle; }}
th {{ color:var(--muted); font-size:12px; letter-spacing:.12em; text-transform:uppercase; background:#101a2c; }}
td img {{ margin:0; border:none; border-radius:10px; max-width:none; }}
td:first-child:has(img) {{ width:1%; white-space:nowrap; background:#0c1322; }}
footer {{ text-align:center; color:#66748c; font-size:12px; letter-spacing:.2em; padding:30px; }}
@media (max-width:640px) {{ td:first-child:has(img) img {{ width:auto !important; max-width:42vw; }} .title {{ font-size:26px; }} }}
</style></head><body>
<header><div class="word">EPSILON</div><div class="title">HALO</div>
<div class="go"><a href="./">OPEN THE LAB</a><a class="ghost" href="https://github.com/Epsilonmuz/Epsilon-Halo/releases/latest">DOWNLOAD</a></div></header>
<nav>{nav}</nav>
<main>{html}</main>
<footer>EPSILON SOUNDS · HALO MANUAL</footer>
</body></html>"""
(root / "web/manual.html").write_text(page)
print("web/manual.html", len(page), "bytes,", len(toc), "sections")
