# palworld_optimizer

팰월드용 C++23 / MSVC x64 / CMake 프로젝트입니다. **현재 버전은 UE4SS 계측 모드와 최적화 기반 구현입니다. 빠른 이동 시간 단축이나 게임 FPS 향상이 완료된 버전은 아닙니다.** 게임 내부 함수를 추측하거나 거점 시뮬레이션을 줄이지 않습니다.

현재 작업 위치: `D:\my_palworld_mod`. Chunk Loader는 없는 상태로 개발했으며 의존하지 않습니다.

## 구현 상태

| 기능 | 현재 상태 |
|---|---|
| UE4SS DLL 진입점 / 종료 / C++23 Release 빌드 | 구현, 빌드 검증 |
| UE4SS 바이너리 SHA-256 검사 | 빌드 및 시작 시 검사, 불일치 시 시작 거부 |
| 프로세스 CPU, RAM, private bytes, 시스템 메모리 압박 | Windows API 계측 및 CSV 출력 구현 |
| 제한된 비동기 파일 기록 / 로그 회전 / 스레드 종료 | 구현, 테스트 |
| 모드 작업 스케줄러 | 중복 제거, 우선순위, 개수·시간 예산, 오류 격리 구현 |
| 거점 보호 정책 | 소속·작업·운반·전투·퀘스트·의존성·정보 불명 보호 구현 |
| 조회 캐시 | 월드·객체 세대·변경 revision 검사 구현 |
| 스트리밍 상태 관리 | 백엔드 중복 제거·취소·타임아웃·오류 처리 구현 |
| AI 거리 정책 | 히스테리시스 정책 단위 테스트, 실제 게임 적용 없음 |
| 게임 FPS / GPU / VRAM / 빠른 이동 시간 계측 | 검증된 게임 훅이 없어 측정하지 않음 |
| 게임 AI·거점·스트리밍·렌더링 최적화 | 게임 어댑터 미구현, 활성화 불가 |
| 네트워크·게임 저장 변경 | 미구현, 비활성화 |
| 실제 게임 내 성능·호환성 테스트 | 미실행 |

정책과 캐시가 테스트되었다는 사실은 게임 내 해당 기능이 연결되었다는 뜻이 아닙니다. 실제 게임에 연결되지 않은 캐시는 게임 인벤토리를 대신 조회하지 않습니다.

## 빌드

Visual Studio 2022의 C++ 도구, Windows SDK, Python 3, CMake를 사용합니다. 프로젝트 폴더를 Visual Studio에서 직접 열어도 됩니다.

```powershell
.\scripts\build.ps1
.\scripts\package.ps1
# 메모리 오류 검사 (게임 DLL 대신 독립 코어 테스트)
.\scripts\build.ps1 -Asan
```

CMake가 PATH에 없으면 빌드 스크립트가 Visual Studio의 CMake를 찾습니다. 전역 PATH, 시스템 헤더/라이브러리 폴더를 변경하지 않습니다. 외부 SDK는 `third_party`에서 준비하고, UE4SS include 및 import library는 해당 DLL 타깃에만 PRIVATE로 연결합니다. ASan 런타임도 테스트 출력 폴더에만 복사합니다.

UE4SS 소스 커밋: `ba2efd55c6f033df807ade1f100ab8debfe34f39`. 다운로드한 개발 패키지에는 헤더/import library가 없어 일치하는 공개 소스로부터 최소 어댑터 헤더와 import library를 생성합니다. 자세한 내용은 [COMPATIBILITY_REPORT](docs/COMPATIBILITY_REPORT.md)를 참고하세요.

## 설치 및 제거

패키지: `dist/palworld_optimizer/dlls/main.dll`, `config/optimizer.toml`. 설치 스크립트는 기존 UE4SS가 있는 Steam 게임 폴더를 받습니다. 게임을 종료한 상태에서 실행하세요.

```powershell
.\scripts\install.ps1 -GameDirectory 'D:\steam\steamapps\common\Palworld' -Enable
.\scripts\uninstall.ps1 -GameDirectory 'D:\steam\steamapps\common\Palworld'
```

`-Enable`을 생략하면 비활성 상태로 설치합니다. 기존 동일 이름 모드가 있으면 덮어쓰지 않습니다. 제거는 비활성화 후 백업 폴더로 이동하므로 설정과 로그가 남습니다. UE4SS 자체나 다른 모드는 설치·교체하지 않습니다.

이번 개발에서는 실제 게임 폴더에 설치하지 않았습니다. 쓰기 가능한 프로젝트 안의 테스트 폴더로 설치·제거를 검증했습니다.

게임에서 활성화되면 `ue4ss/Mods/palworld_optimizer/logs/status.txt`와 `metrics.csv`가 생성됩니다. 측정 불가능한 값은 CSV에서 빈 필드로 남습니다. `on_update()` 간격을 게임 FPS로 표시하지 않습니다.

## 다음 구현을 위한 근거

설치 게임 로그에서 UE 5.1 및 UE4SS 버전을 확인했지만 Palworld 게임 클래스·함수의 리플렉션 덤프는 발견하지 못했습니다. 빠른 이동 이벤트, 거점 소속 판별, 인벤토리 변경 이벤트, 비동기 스트리밍 API의 정확한 시그니처를 확보한 뒤 개별 어댑터를 연결해야 합니다. [GAME_INTERNAL_ANALYSIS](docs/GAME_INTERNAL_ANALYSIS.md)에 필요한 정보를 정리했습니다.

문서: [구현 결과](docs/COMPLETION_REPORT.md), [테스트](docs/TEST_REPORT.md), [제약](docs/KNOWN_ISSUES.md), [설정](docs/CONFIGURATION.md).

## 라이선스 (Open Source)

이 프로젝트(`palworld_optimizer`)는 **MIT License**를 따르는 완전한 오픈소스 소프트웨어입니다. 누구나 자유롭게 사용, 복제, 수정, 배포 및 상업적 이용을 할 수 있습니다. 자세한 전문은 [LICENSE](LICENSE) 파일을 참고하세요.

`third_party/`에 포함된 UE4SS 소스 및 바이너리는 각 원저작자의 라이선스([third_party/ue4ss/ue4ss/LICENSE](third_party/ue4ss/ue4ss/LICENSE))를 따릅니다.
