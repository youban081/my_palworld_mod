"""Create a reproducible project archive, excluding build trees and test fixtures."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

root = Path(__file__).resolve().parent.parent
archive = root / "dist/palworld_optimizer_project.zip"
revision = "RE-UE4SS-ba2efd55c6f033df807ade1f100ab8debfe34f39"
source = root / "third_party/ue4ss_source" / revision
files = [root / name for name in ["CMakeLists.txt", "CMakePresets.json", "README.md"]]
for directory in ["include", "src", "config", "tests", "benchmarks", "scripts", "docs"]:
    files += [p for p in (root / directory).rglob("*") if p.is_file() and "__pycache__" not in p.parts]
files += [p for p in (root / "dist/palworld_optimizer").rglob("*") if p.is_file()]
for name in ["microbenchmark.csv", "game_inventory.json", "validation.json"]:
    path = root / "artifacts" / name
    if path.exists():
        files.append(path)
files += [source / "LICENSE", source / "UE4SS/include/Common.hpp", source / "UE4SS/include/Mod/CppUserModBase.hpp"]
for name in ["CppUserModBase.cpp", "CppMod.cpp"]:
    files.append(source / "UE4SS/src/Mod" / name)
files.append(source / "UE4SS/src/UE4SSProgram.cpp")
for library in ["File", "String", "Input"]:
    files += [p for p in (source / "deps/first" / library / "include").rglob("*") if p.is_file()]
# Dependency binary is for local link preparation only, not game installation.
files += [root / "third_party/ue4ss/ue4ss" / name for name in ["LICENSE", "UE4SS.dll"]]
archive.parent.mkdir(exist_ok=True)
with ZipFile(archive, "w", ZIP_DEFLATED) as package:
    for path in sorted(set(files)):
        package.write(path, "palworld_optimizer/" + path.relative_to(root).as_posix())
print(f"{archive} ({archive.stat().st_size} bytes)")
