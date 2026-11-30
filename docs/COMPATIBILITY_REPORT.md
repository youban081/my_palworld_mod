# Compatibility Report

Chunk Loader는 미설치 상태를 기준으로 합니다. 로더 탐지, DLL 연동, C ABI 연동은 이번 버전에 구현하지 않았습니다. 필요해지면 실제 인터페이스를 받아 추가합니다. 보호 정책에는 추후 입력을 받을 수 있는 상태 값만 있으며 외부 모드와 연결되었다고 주장하지 않습니다.

UE4SS는 설치된 파일과 동일한 `ba2efd55` 바이너리에 고정했습니다. 빌드 준비 및 시작 시 SHA-256을 검사합니다. 배포본은 UE4SS 자체를 포함해 게임 폴더에 교체하지 않습니다. 동일 해시라고 해서 실제 게임 테스트까지 완료된 것은 아닙니다.

## 최소 SDK 생성 방식

원본 CppUserModBase.hpp에는 GUI 헤더를 통한 private Unreal 의존성이 있습니다. 모드는 GUI/Unreal/Input 기능을 호출하지 않으므로 생성된 헤더에서 GUITab은 forward declaration으로 대체하고 register_tab의 함수 포인터 별칭은 동일한 타입으로 펼칩니다. 원본 클래스의 필드·가상 함수 순서·오버로드·접근 지정자는 보존합니다. 다른 타입을 임의로 추정하거나 UObject 메모리 레이아웃을 복제하지 않습니다.

import library는 실제 DLL export 테이블에 존재하는 CppUserModBase 심볼만으로 생성합니다. UE4SS의 공개된 클래스에 요구되는 C++ ABI 경계는 유지되므로 MSVC Release /MD 및 같은 SDK 버전이 필수입니다. 이 어댑터는 완전한 Unreal SDK가 아니며 임의 버전 UE4SS의 ABI 호환성을 제공하지 않습니다. 향후 전체 SDK 확보 시 upstream CMake 타깃 방식으로 교체하는 편이 좋습니다.

외부 코드·바이너리는 프로젝트 third_party 경로에서만 참조합니다. 전역 PATH 변경, 전역 include/link_directories, 시스템 설치, 패키지 관리자 전역 설치는 수행하지 않았습니다. ASan 런타임은 해당 테스트 타깃 옆에만 복사합니다.

| 환경 | 확인 수준 |
|---|---|
| Windows/MSVC x64 Release | 빌드 및 코어 테스트 |
| 설치된 UE4SS와 공식 바이너리 일치 | 파일 SHA-256 확인 |
| Steam 싱글 플레이 | 실제 실행 미검증 |
| 멀티플레이 / 전용 서버 | 미검증 |
| ModIntegratedStorageCpp | 존재만 확인, 동시 실행 미검증 |
| Chunk Loader / 공유 업그레이드 | 연동 미구현 |
| 게임 업데이트 | 게임 훅 없음; 어댑터 추가 시 별도 버전 검증 필요 |
