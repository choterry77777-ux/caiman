from pathlib import Path
from markdown_it import MarkdownIt
import re, html

D = Path(__file__).parent.resolve()
out = D.parent
src = (out / "GUIDE.ko.md").read_text()
src = src.split('<a id="appendix">', 1)[0]
lead, body = src.split('## 01 · ', 1)
src = lead.split('<a id="contents">', 1)[0] + '## 01 · ' + body
src = re.sub(r'<a id="ch\d+"></a>', '', src)
src = re.sub(r'\]\(#ch(\d+)\)', r'](#s\1)', src)
# The standalone guide ships beside the VSIX and offline playground.
src = re.sub(r"\]\(https://github\.com/choterry77777-ux/caiman/releases/download/[^/]+/", "](", src)
src = src.replace("](Caiman-2.2.0-r2.vsix)", "](Caiman-2.2.0.vsix)")
src = src.replace("](GUIDE.ko.md#ch11)", "](#s11)")
md = MarkdownIt("commonmark", {"html": False}).enable("table")
esc = html.escape
parts = re.split(r"^## (\d\d) · ([^\n]+)\n", src, flags=re.M)
lead = parts.pop(0)
keys = set(
    "pick when repeat until each where function if else for of while break continue return throw try catch import GET POST PUT PATCH DELETE HEAD OPTIONS async await yield from lambda del as in is not with class extends this super finally match case default pass nonlocal global assert".split()
)
modules = set("http fs json math args req".split())
color = re.compile(
    r"""(?P<comment>//[^\n]*|\#[^\n]*)|(?P<str>"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')|(?P<num>\b\d+(?:\.\d+)?(?:[eE][+-]?\d+)?\b)|(?P<name>[^\W\d]\w*)"""
)


def paint(s):
    result = []
    last = 0
    for m in color.finditer(s):
        result.append(esc(s[last : m.start()]))
        last = m.end()
        v = m.group(0)
        t = m.lastgroup
        if t == "name":
            if v in keys:
                t = "kw"
            elif v in ["true", "false", "null"]:
                t = "num"
            elif v in modules:
                t = "mod"
            elif s[last:].lstrip().startswith("("):
                t = "fn"
            else:
                t = ""
        result.append(f'<span class="{t}">{esc(v)}</span>' if t else esc(v))
    return "".join(result) + esc(s[last:])


def fence(tokens, i, options, env):
    tok = tokens[i]
    lang = tok.info.strip()
    label = {
        "caiman": "Caiman",
        "sh": "터미널",
        "text": "대화 모드",
        "json": "JSON",
        "python": "Python",
    }.get(lang, lang)
    body = tok.content.rstrip("\n")
    s = paint(body) if lang in ["caiman", "json"] else esc(body)
    copy = (
        '<button class="copy" type="button" aria-label="이 예제 복사"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><rect x="8" y="8" width="12" height="13" rx="2"/><path d="M4 16H3V4a1 1 0 0 1 1-1h11v2"/></svg><span>복사</span></button>'
        if lang != "text"
        else ""
    )
    return f'<div class="block"><div class="codehead"><span>{label}</span>{copy}</div><pre tabindex="0"><code>{s}</code></pre></div>'


md.renderer.rules["fence"] = fence


def formatmd(t):
    return (
        md.render(t)
        .replace("<table>", '<div class="table"><table>')
        .replace("</table>", "</table></div>")
    )


cols = {
    1: "시작하기",
    4: "기본 문법",
    8: "값과 함수",
    14: "파일과 프로그램",
    18: "HTTP",
    20: "클래스와 자료 처리",
    25: "비동기와 패키지",
    29: "실전과 개발 도구",
    33: "참고 자료",
}
nav = ""
sections = ""
for num, title, content in zip(parts[0::3], parts[1::3], parts[2::3], strict=True):
    if int(num) in cols:
        nav += f"<h3>{cols[int(num)]}</h3>"
    nav += f'<a href="#s{num}"><small>{num}</small><span>{esc(title)}</span></a>'
    sections += (
        f'<section id="s{num}"><h2><span>{num}</span>{esc(title)}</h2>{formatmd(content)}</section>\n'
    )
logo = (
    (out / "vscode/media/caiman.svg")
    .read_text()
    .strip()
    .replace("<svg ", '<svg class="logo" aria-hidden="true" ')
)
tpl = (D / "template.html").read_text()
for k, v in dict(
    LOGO=logo,
    NAV=nav,
    SECTIONS=sections,
    LEAD=formatmd(lead.split("\n", 1)[1].split("**처음이라면**")[0]),
).items():
    tpl = tpl.replace("@" + k + "@", v)
(out / "Guide.html").write_text(tpl)
print("Guide.html ready")
