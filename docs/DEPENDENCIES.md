# Dependencies

외부 의존성은 이 프로젝트 안에서만 참조합니다.

| Dependency | Pin / provenance | Usage |
|---|---|---|
| Okaetsu/RE-UE4SS C++ declarations | ba2efd55c6f033df807ade1f100ab8debfe34f39 | Project-local generated ABI header, private include |
| UE4SS.dll development binary | SHA-256 2d76eee05cd3de480539f1d96da7366bf8fe445ef6b85a5c9ddd38bd503e508e | Export table to generate local import library; not redistributed into game by installer |
| Windows SDK / MSVC | Installed VS 2022 14.44.35207 | System build toolchain; Windows APIs / MD runtime |
| Python 3 | Installed Python 3.13.7 | Build preparation and archive scripts only |
| ASan runtime | Matching installed MSVC toolchain | Copied only beside ASan test executables |

No global package installs, PATH edits, include_directories, link_directories or registry edits.
Third-party UE4SS license is retained in third_party. The source archive keeps the minimal original declaration files, dependency headers, original lifecycle/event-loop sources, binary and license required to reproduce this build. Full downloaded source/PDBs remain available in the development workspace but are excluded from the deliverable archive.

The source archive is sufficient to configure/build this project without fetching UE4SS or accessing the private Unreal submodule. CMake's own compiler/Windows SDK detection still requires installed build tools.
