#!/usr/bin/env python3
"""Builds the files of a release in dist/.

make package   needs the WebAssembly build and, on a Mac, builds a program for both processors.
Linux programs are taken from build/linux-x64/caiman and build/linux-arm64/caiman when they exist.
"""
import base64, hashlib, io, json, re, subprocess, sys, tarfile, zipfile
from pathlib import Path
import samples

root = Path(__file__).resolve().parent.parent
dist, build = root / "dist", root / "build"
version = re.search(r'CAIMAN_VERSION "([^"]+)"', (root / "src/caiman.h").read_text())[1]
stamp = (2026, 1, 1, 0, 0, 0)
docs = ["LICENSE", "AI.md", *sorted(p.name for p in root.glob("README*.md")), *sorted(p.name for p in root.glob("GUIDE.*.md"))]
examples = sorted((root / "examples").glob("*"))


def add(archive, name, data, program=False):
    info = zipfile.ZipInfo(name, stamp)
    info.compress_type = zipfile.ZIP_DEFLATED
    info.create_system = 3
    info.external_attr = (0o100755 if program else 0o100644) << 16
    archive.writestr(info, data)


def contents(program):
    folder = f"caiman-{version}"
    yield f"{folder}/caiman", program.read_bytes(), True
    for name in docs:
        yield f"{folder}/{name}", (root / name).read_bytes(), False
    for path in examples:
        yield f"{folder}/examples/{path.name}", path.read_bytes(), False


def pack_zip(program, target):
    with zipfile.ZipFile(target, "w") as archive:
        for name, data, run in contents(program):
            add(archive, name, data, run)


def pack_tar(program, target):
    with tarfile.open(target, "w:gz") as archive:
        for name, data, run in contents(program):
            info = tarfile.TarInfo(name)
            info.size, info.mode, info.mtime = len(data), 0o755 if run else 0o644, 1767225600
            archive.addfile(info, io.BytesIO(data))


def pack_extension(programs, target):
    source = root / "vscode"
    package = json.loads((source / "package.json").read_text())
    assert package["version"] == version, "vscode/package.json has another version"
    files = {str(p.relative_to(source)): p.read_bytes() for p in sorted(source.rglob("*")) if p.is_file() and p.name != ".DS_Store"}
    files["LICENSE.txt"] = (root / "LICENSE").read_bytes()
    files["AI.md"] = (root / "AI.md").read_bytes()
    files["caiman.wasm"] = (build / "caiman.wasm").read_bytes()
    # The same loader as in the browser, as a CommonJS module.
    files["caiman.js"] = (root / "wasm/caiman.mjs").read_text().replace("export async function loadCaiman", "exports.loadCaiman = async function").encode()
    names = json.loads((source / "package.nls.json").read_text())
    manifest = f"""<?xml version="1.0" encoding="utf-8"?>
<PackageManifest Version="2.0.0" xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011" xmlns:d="http://schemas.microsoft.com/developer/vsx-schema-design/2011">
  <Metadata>
    <Identity Language="en-US" Id="{package["name"]}" Version="{version}" Publisher="{package["publisher"]}" />
    <DisplayName>{package["displayName"]}</DisplayName>
    <Description xml:space="preserve">{names["description"]}</Description>
    <Tags>caiman,__ext_cai</Tags>
    <Categories>{",".join(package["categories"])}</Categories>
    <GalleryFlags>Public</GalleryFlags>
    <Properties>
      <Property Id="Microsoft.VisualStudio.Code.Engine" Value="{package["engines"]["vscode"]}" />
      <Property Id="Microsoft.VisualStudio.Code.ExtensionKind" Value="workspace" />
      <Property Id="Microsoft.VisualStudio.Code.ExecutesCode" Value="true" />
      <Property Id="Microsoft.VisualStudio.Services.Links.Source" Value="{package["repository"]["url"]}" />
      <Property Id="Microsoft.VisualStudio.Services.Links.Learn" Value="{package["homepage"]}" />
    </Properties>
    <License>extension/LICENSE.txt</License>
  </Metadata>
  <Installation><InstallationTarget Id="Microsoft.VisualStudio.Code" /></Installation>
  <Dependencies />
  <Assets>
    <Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json" Addressable="true" />
    <Asset Type="Microsoft.VisualStudio.Services.Content.Details" Path="extension/README.md" Addressable="true" />
    <Asset Type="Microsoft.VisualStudio.Services.Content.License" Path="extension/LICENSE.txt" Addressable="true" />
  </Assets>
</PackageManifest>
"""
    kinds = {"js": "application/javascript", "json": "application/json", "md": "text/markdown", "txt": "text/plain", "svg": "image/svg+xml",
             "wasm": "application/wasm", "vsixmanifest": "text/xml"}
    types = '<?xml version="1.0" encoding="utf-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">' + "".join(
        f'<Default Extension=".{k}" ContentType="{v}" />' for k, v in kinds.items()) + "".join(
        f'<Override PartName="/extension/bin/{name}" ContentType="application/octet-stream" />' for name in programs) + "</Types>\n"
    with zipfile.ZipFile(target, "w") as archive:
        add(archive, "extension.vsixmanifest", manifest)
        add(archive, "[Content_Types].xml", types)
        for name, data in files.items():
            add(archive, "extension/" + name, data)
        for name, path in programs.items():
            add(archive, "extension/bin/" + name, path.read_bytes(), True)


def pack_editor(target):
    """One HTML file with the editor, the interpreter and the examples. It works without a network."""
    web = root / "web"
    text = lambda name: (web / name).read_text()
    safe = lambda value: json.dumps(value, ensure_ascii=False).replace("<", "\\u003c")
    opens = json.loads((root / "vscode/language-configuration.json").read_text())["indentationRules"]["increaseIndentPattern"]
    worker = (root / "wasm/caiman.mjs").read_text().replace("export async function", "async function") + text("worker.js")
    data = {
        "WORDS": samples.words(),
        "SAMPLES": {l: {name: code for name, (code, _) in samples.load(l).items()} for l in samples.LANGUAGES},
        "WORKER": worker,
        "WASM": base64.b64encode((build / "caiman.wasm").read_bytes()).decode(),
    }
    script = '"use strict";(() => {\n' + text("code.js").replace("@OPENS@", safe(opens)).replace("export function", "function") \
        + "".join(f"const {name} = {safe(value)};\n" for name, value in data.items()) + text("editor.js") + "})();"
    style = text("editor.css")
    digest = lambda s: "'sha256-" + base64.b64encode(hashlib.sha256(s.encode()).digest()).decode() + "'"
    policy = f"default-src 'none'; script-src {digest(script)} 'wasm-unsafe-eval'; style-src {digest(style)}; worker-src blob:; img-src data:; base-uri 'none'; form-action 'none'"
    icon = "data:image/svg+xml;base64," + base64.b64encode((root / "vscode/media/caiman.svg").read_bytes()).decode()
    page = text("editor.html")
    for mark, value in {"@POLICY@": policy, "@ICON@": icon, "@STYLE@": style, "@SCRIPT@": script}.items():
        assert page.count(mark) == 1, mark
        head, tail = page.split(mark)
        page = head + value + tail
    target.write_text(page)


dist.mkdir(exist_ok=True)
for old in dist.glob("*"):
    old.unlink()
programs = {}
if sys.platform == "darwin":
    mac = build / "caiman-macos"
    sources = sorted(str(p) for p in (root / "src").glob("*.c"))
    subprocess.run(["cc", "-std=gnu11", "-O2", "-flto", "-DNDEBUG", "-arch", "arm64", "-arch", "x86_64", "-mmacosx-version-min=11.0", "-Wl,-x", "-o", str(mac), *sources, "-lm", "-ledit"], check=True)
    programs["caiman-macos"] = mac
    pack_zip(mac, dist / f"caiman-{version}-macos.zip")
for arch in ("x64", "arm64"):
    program = build / f"linux-{arch}/caiman"
    if program.exists():
        programs[f"caiman-linux-{arch}"] = program
        pack_tar(program, dist / f"caiman-{version}-linux-{arch}.tar.gz")
    else:
        print(f"without Linux {arch}: {program.relative_to(root)} is missing")
pack_extension(programs, dist / f"caiman-{version}.vsix")
pack_editor(dist / f"caiman-{version}.html")
sums = "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in sorted(dist.glob("caiman-*")))
(dist / "SHA256SUMS.txt").write_text(sums)
for path in sorted(dist.glob("*")):
    print(f"{path.stat().st_size:>10,}  {path.name}")
