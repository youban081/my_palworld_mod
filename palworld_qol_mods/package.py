from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

root = Path(__file__).resolve().parent
dist = root / "dist"
dist.mkdir(exist_ok=True)
archive = dist / "palworld_qol_mods.zip"
with ZipFile(archive, "w", ZIP_DEFLATED) as output:
    output.write(root / "README.md", "README.md")
    for mod in ("craft_time", "chest_preview"):
        output.writestr(f"{mod}/enabled.txt", "")
        output.write(root / "common" / "aim_ui.lua", f"{mod}/Scripts/aim_ui.lua")
        for script in sorted((root / mod / "Scripts").glob("*.lua")):
            output.write(script, f"{mod}/Scripts/{script.name}")
with ZipFile(archive) as output:
    assert output.testzip() is None
print(archive)

