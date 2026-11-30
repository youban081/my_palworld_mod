"""Prepare a source-derived ABI header and import library for ONE pinned build.

No private Unreal submodule is needed: this adapter calls only CppUserModBase.
GUI forward declarations replace transitive GUI includes; class members and
virtual method order remain exactly as in the pinned upstream header.
"""
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import sys

source, binary, output, tools = map(Path, sys.argv[1:])
expected = "2d76eee05cd3de480539f1d96da7366bf8fe445ef6b85a5c9ddd38bd503e508e"
if hashlib.sha256(binary.read_bytes()).hexdigest() != expected:
    raise SystemExit("UE4SS binary differs from the verified ba2efd55 build")
header = source / "UE4SS/include/Mod/CppUserModBase.hpp"
if hashlib.sha256(header.read_bytes()).hexdigest() != "3b35876aad2109b51c435745cda4ea4e9de8e4f33349f93c0ca1167e239f2e79":
    raise SystemExit("CppUserModBase header differs from pinned source")
text = header.read_text(encoding="utf-8-sig")
text = text.replace("#include <GUI/GUITab.hpp>", "namespace RC::GUI { class GUITab; }")
text = text.replace("GUI::GUITab::RenderFunctionType", "void (*)(CppUserModBase*)")
include = output / "include"
for relative in ["Mod/CppUserModBase.hpp", "Common.hpp"]:
    target = include / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    if relative.startswith("Mod/"):
        target.write_text(text, encoding="utf-8")
    else:
        shutil.copy2(source / "UE4SS/include" / relative, target)
for library in ["File", "String", "Input"]:
    shutil.copytree(source / "deps/first" / library / "include", include, dirs_exist_ok=True)
exports = subprocess.check_output([str(tools / "dumpbin.exe"), "/exports", str(binary)], text=True)
names = []
for line in exports.splitlines():
    match = re.match(r"\s*\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(\S+)", line)
    if match and "CppUserModBase@RC@@" in match[1]:
        names.append(match[1])
if not names or not any(n.startswith("??0CppUserModBase") for n in names):
    raise SystemExit("Required UE4SS exports not found")
definition = output / "UE4SS.def"
definition.write_text("LIBRARY UE4SS.dll\nEXPORTS\n" + "\n".join(names) + "\n", encoding="ascii")
subprocess.run([str(tools / "lib.exe"), "/nologo", "/machine:x64", f"/def:{definition}", f"/out:{output / 'UE4SS.lib'}"], check=True)
print(f"Prepared pinned SDK: {len(names)} exports; no global installation")
