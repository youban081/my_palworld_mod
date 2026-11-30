# Palworld Optimizer

UE4SS 모드의 C++23 계측 도구입니다. 프로세스 CPU, 작업 집합 메모리, private bytes, 시스템 메모리 사용률을 CSV에 기록합니다. 내부 정책의 구현 범위는 [구현 현황](COMPLETION_REPORT.md)에 정리했습니다.

> [!NOTE]
> 현재 빌드의 기능은 프로세스 계측입니다. 게임 FPS와 빠른 이동 계측에는 검증된 게임 훅이 필요하며, 게임 내 최적화 효과는 아직 검증하지 않았습니다.

## 소스 빌드

Windows, Visual Studio 2022 C++ x64 도구, Windows SDK, CMake와 Python 3가 필요합니다. 저장소 루트 또는 Optimizer 소스 ZIP의 최상위 프로젝트 폴더에서 실행합니다.

```powershell
.\scripts\build.ps1
.\scripts\package.ps1
```

패키징된 DLL은 `dist/palworld_optimizer/dlls/main.dll`에 생성됩니다. UE4SS 빌드는 `ba2efd55`로 고정되어 있습니다. 준비 절차와 일치 조건은 [의존성](DEPENDENCIES.md)과 [호환성](COMPATIBILITY_REPORT.md)을 참고하세요.

## 설치와 제거

호환되는 UE4SS가 있는 Steam판 게임 폴더를 지정합니다. 게임을 종료한 상태에서 실행하세요. 경로는 자신의 설치 위치에 맞춥니다.

```powershell
$game = 'C:\Program Files (x86)\Steam\steamapps\common\Palworld'
.\scripts\install.ps1 -GameDirectory $game -Enable
```

`-Enable`을 생략하면 비활성 상태로 설치됩니다. 설치 스크립트는 기존 같은 이름의 폴더가 있으면 중단합니다. 설정과 로그를 보존하며 제거하려면 아래 명령을 사용합니다.

```powershell
.\scripts\uninstall.ps1 -GameDirectory $game
```

## 로그와 설정

모드가 실행되면 UE4SS의 `Mods/palworld_optimizer/logs/`에 `status.txt`와 `metrics.csv`를 기록합니다. 값이 없는 지표는 CSV에서 빈 필드로 표시합니다. 설정은 모드 폴더의 `config/optimizer.toml`에 있습니다. [설정·CSV 안내](CONFIGURATION.md) · [테스트 결과](TEST_REPORT.md)
