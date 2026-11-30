# Optimizer 호환성

C++ 모드는 UE4SS `ba2efd55` 바이너리를 기준으로 빌드합니다. 빌드 준비 및 모드 시작 시 지정한 SHA-256과 일치하는지 검사합니다. 설치에는 기존 호환 UE4SS가 필요합니다.

| 환경 또는 조합 | 확인한 범위 |
| --- | --- |
| Windows / MSVC x64 Release | 빌드 및 코어 테스트 통과 |
| 로컬 UE4SS와 지정 개발 바이너리 | SHA-256 일치 |
| Steam 싱글플레이 | 실제 인게임 수명주기 미검증 |
| 멀티플레이 및 전용 서버 | 미검증 |
| ModIntegratedStorageCpp | 설치 여부만 확인, 동시 실행 미검증 |
| Chunk Loader 및 Shared Base Upgrade | 현재 의존성 없음, 연동 개발 전 |

## 최소 SDK 준비

[준비 스크립트](../scripts/prepare_sdk.py)가 고정된 UE4SS 소스 헤더와 DLL export 테이블을 사용해 로컬 어댑터를 생성합니다. GUI 헤더의 비공개 Unreal 의존성을 피하기 위해 `GUITab`을 전방 선언하고 `register_tab`의 별칭을 동등한 함수 포인터 타입으로 펼칩니다. 원본 클래스의 필드, 가상 함수 순서, 오버로드 및 접근 지정자를 유지합니다.

Import library는 실제 DLL의 `CppUserModBase` 심볼에서 생성합니다. MSVC Release `/MD` 및 고정 UE4SS 빌드를 사용합니다. CMake는 이 어댑터를 해당 DLL 타깃에 연결합니다. ASan 런타임은 테스트 실행 파일 옆에 배치합니다.

[빌드 의존성](DEPENDENCIES.md) · [실행 검증 범위](TEST_REPORT.md)
