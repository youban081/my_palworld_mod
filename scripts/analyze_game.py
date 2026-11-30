"""Read-only, bounded inventory. Does not launch the game or modify installation."""
import argparse
import hashlib
import json
from pathlib import Path
import re

parser = argparse.ArgumentParser()
parser.add_argument("game_directory", type=Path)
parser.add_argument("--output", type=Path, required=True)
args = parser.parse_args()
binary = args.game_directory / "Pal/Binaries/Win64"
ue = binary / "ue4ss"
result = {"game_directory": str(args.game_directory), "sdk_headers": [], "mods": [], "evidence": []}
for name in ["UE4SS.dll", "MemberVariableLayout.ini"]:
    path = ue / name
    if path.exists():
        with path.open("rb") as file:
            result[name] = {"size": path.stat().st_size, "sha256": hashlib.file_digest(file, "sha256").hexdigest()}
log = ue / "UE4SS.log"
if log.exists():
    with log.open(encoding="utf-8", errors="replace") as file:
        # Only version and engine evidence; don't copy unrelated logs/user data.
        for line in file:
            if re.search(r"UE4SS - v|Found EngineVersion|Using engine version:", line):
                result["evidence"].append(line.strip())
            if len(result["evidence"]) >= 10:
                break
mods = ue / "Mods"
if mods.exists():
    result["mods"] = sorted(p.name for p in mods.iterdir() if p.is_dir())
result["sdk_headers"] = [str(p.relative_to(binary)) for p in binary.rglob("*.hpp")][:100]
result["gameplay_functions_verified"] = []
result["limitations"] = "No runtime reflection dump. Log evidence does not verify Palworld gameplay function signatures."
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text(json.dumps(result, indent=2, ensure_ascii=False), encoding="utf-8")
print(args.output)
