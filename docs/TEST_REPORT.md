# Optimizer 테스트 결과

2026-11-30 검증 환경은 MSVC 19.44.35222.0, x64, C++23, Windows SDK 10.0.26100.0입니다. [검증 기록](../artifacts/validation.json)

| 검사 | 결과 |
| --- | --- |
| Release 빌드 | UE4SS용 `main.dll` 생성 |
| Release CTest | `optimizer_regression` 1/1 통과, 검사 87개 |
| AddressSanitizer / RelWithDebInfo | 독립 코어 CTest 1/1 통과, 검사 범위에서 잘못된 메모리 접근 미검출 |
| DLL export·import | `start_mod`, `uninstall_mod` 및 UE4SS·Windows·MSVC 의존성 확인 |
| UE4SS DLL 해시 | 실제 설치 파일과 지정 개발 바이너리 일치 |
| 설치·제거 | 테스트 폴더에서 Windows PowerShell 5.1과 PowerShell 7로 각각 10개 통과 |
| 소스 ZIP | 압축 해제한 프로젝트에서 Release 재빌드 및 CTest 통과 |

## 실행

저장소 루트 또는 Optimizer 소스 ZIP의 프로젝트 폴더에서 실행합니다.

```powershell
.\scripts\build.ps1
.\scripts\build.ps1 -Asan
.\scripts\package.ps1
.\tests\install_tests.ps1
```

## 검증 범위

- 거점 보호 우선순위, 잘못된 거리 입력, AI 거리 히스테리시스
- 프레임 통계, 표본 부족, 고정 용량 덮어쓰기
- 작업 중복·한도·우선순위·실행 예산, 콜백 오류 격리, 스레드 제약
- 캐시의 월드·세대·리비전 검사와 무효화
- 모의 스트리밍 요청의 중복 제거, 목적지 변경, 취소, 타임아웃 및 오류 격리
- TOML 타입·범위·중복 검증, 파일 상한, 기록 회전과 디스크 오류 격리
- Windows 프로세스 지표의 CSV 출력과 측정할 수 없는 필드의 빈 값 처리
- 설치 해시, 활성화, 덮어쓰기 방지, 설정 보존, 제거 시 백업과 소유권 검사

CSV 파일 상한은 헤더와 줄바꿈까지 포함하는 경계값을 추가해 검증했습니다. Windows PowerShell 5.1의 기본 경로 계산 오류를 수정한 뒤, `-File ... -GameDirectory ... -Enable` 형태로도 테스트 폴더에 설치했습니다. ASan 검사는 해당 테스트 출력 폴더의 런타임 DLL을 사용했습니다.

## 남은 검증

실제 인게임 DLL 로드·종료, 월드 로드, 장시간 메모리 누수·경쟁 상태, 빠른 이동, 거점 생산·운반·전투, 전용 서버 및 다른 모드와의 동시 실행이 남아 있습니다. 설치 검사는 테스트 폴더에서 진행했습니다.
