# Optimizer 빌드 의존성

| 의존성 | 확인한 버전 또는 식별자 | 용도 |
| --- | --- | --- |
| Okaetsu/RE-UE4SS C++ 선언 | `ba2efd55c6f033df807ade1f100ab8debfe34f39` | 모드의 최소 C++ 어댑터 헤더 |
| UE4SS 개발 바이너리 | SHA-256 `2d76eee05cd3de480539f1d96da7366bf8fe445ef6b85a5c9ddd38bd503e508e` | DLL export에서 import library 생성 |
| Visual Studio 2022의 MSVC x64 | MSVC 도구 세트 14.44.35207 | C++23 빌드 및 동적 런타임 |
| Windows SDK | 10.0.26100.0 | Windows API 헤더 및 라이브러리 |
| CMake | 최소 버전은 [CMakeLists.txt](../CMakeLists.txt) 참고 | 프리셋 구성 및 테스트 실행 |
| Python 3 | 3.13.7에서 검증 | SDK 준비, 게임 파일 조사, ZIP 생성 |
| AddressSanitizer | 빌드에 사용한 MSVC와 일치하는 런타임 | 선택적 코어 메모리 검사 |

UE4SS 선언과 바이너리는 프로젝트의 `third_party/`에서 가져옵니다. 소스 ZIP에는 빌드에 필요한 최소 UE4SS 파일과 해당 라이선스가 들어 있습니다. Visual Studio와 Windows SDK는 개발 환경에 설치해야 합니다. 추가 런타임 파일은 해당 테스트 출력 폴더에서 참조합니다.

[UE4SS 라이선스](../third_party/ue4ss/ue4ss/LICENSE) · [호환성](COMPATIBILITY_REPORT.md) · [빌드 명령](OPTIMIZER.md)
