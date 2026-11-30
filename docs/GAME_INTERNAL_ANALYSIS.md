# Game Internal Analysis

분석일: 2026-11-30. 실제 설치 폴더: `D:\steam\steamapps\common\Palworld`.

## 로컬 확인 결과

| 항목 | 확인 내용 | 근거 |
|---|---|---|
| Steam 설치 빌드 | buildid 25246127 | steamapps/appmanifest_1623730.acf (빌드 식별자만 사용) |
| Unreal Engine | 5.1 | 기존 UE4SS.log의 엔진 탐지 결과 |
| UE4SS | 3.0.1 Beta #0, ba2efd55 | 기존 로그 |
| UE4SS.dll | 19,772,928 bytes | 설치 파일 |
| UE4SS.dll SHA-256 | 2d76eee05cd3de480539f1d96da7366bf8fe445ef6b85a5c9ddd38bd503e508e | 설치 파일과 공식 zDev 파일이 일치 |
| C++ 게임 SDK 헤더 | 발견하지 못함 | Win64 아래 *.hpp 탐색 |
| Chunk Loader 소스 | 제공되지 않음; 이번 개발 대상에서 제외 | 사용자 지시 |
| 기존 모드 | ModIntegratedStorageCpp 외 기본 모드 | 설치 디렉터리 목록, 기능 호환성은 미검증 |

로그는 과거 실행의 증거입니다. 이번 세션에 게임을 실행하여 엔진을 새로 탐지한 결과가 아닙니다. Palworld의 사용자 표시 버전과 현재 온라인 최신 버전은 이 결과로 확정하지 않습니다.

## 검증된 UE4SS C++ 인터페이스

소스 커밋 `ba2efd55c6f033df807ade1f100ab8debfe34f39`의 `UE4SS/include/Mod/CppUserModBase.hpp`, `UE4SS/src/Mod/CppMod.cpp`, `UE4SS/src/UE4SSProgram.cpp`를 확인했습니다.

- `RC::CppUserModBase` 생성자/가상 소멸자, `on_update()`.
- `start_mod`, `uninstall_mod`를 GetProcAddress로 찾는 모드 로더.
- start_mod가 nullptr을 반환하면 시작 실패로 처리.
- on_update는 UE4SS 이벤트 루프에서 실행. Game Thread 또는 프레임 훅이 아님.
- 공식 DLL의 20개 CppUserModBase 관련 export를 확인하고 import library 생성.

## 아직 검증되지 않은 항목

| 항목 | 구현에 필요한 입력 | 현재 처리 |
|---|---|---|
| 거점 및 소속 팰 | 실제 클래스, 멤버 및 소속 판별 API | 모든 불명 대상을 보호하는 정책만 구현 |
| 거점 밖 작업 객체 의존성 | 작업/운반/시설 관계 이벤트 | 게임 스케줄링 변경 없음 |
| 빠른 이동 | 선택/취소/지도 닫힘/이동 시작/조작 복귀 이벤트 | 실제 훅 없음 |
| World Partition | 비동기 요청, 취소, 준비 상태 API | 스트리밍 백엔드 없음 |
| 인벤토리/공유 재료 | 변경 revision 및 모드 간 무효화 통지 | 게임 조회 대체 없음 |
| AI 및 경로 탐색 | 탐색 입력, 수명, 내비 revision, 결과 재사용 조건 | 정책 테스트만 수행 |
| 객체 생성/소멸/GC/월드 전환 | 엔진 약한 참조 및 이벤트 수명 API | UObject 저장/접근 없음 |
| 셰이더/PSO/LOD/렌더링 | 해당 엔진 빌드의 지원 API 및 계측 | 변경 없음 |
| 서버/복제/저장 | 서버 권한 및 수명주기 검증 | 변경 없음 |

`scripts/analyze_game.py`는 버전 근거, 파일 해시, 모드 목록을 다시 수집합니다. `capture_reflection.lua`는 선택적인 일회성 후보 검색 도구이며 패키지에서 자동 실행하지 않습니다. 이 파일의 클래스 문자열은 검색 후보이지 확인된 게임 API가 아닙니다. 이후 UE4SS의 C++/UHT dumper 출력과 실제 월드의 함수 목록을 확보해 시그니처를 확인해야 합니다. 문자열 검색만으로 안전한 훅 주소가 확인되었다고 간주하지 않습니다.

## 출처

- https://github.com/Okaetsu/RE-UE4SS/tree/ba2efd55c6f033df807ade1f100ab8debfe34f39
- https://github.com/Okaetsu/RE-UE4SS/releases/tag/experimental-palworld
- https://docs.ue4ss.com/dev/guides/creating-a-c%2B%2B-mod.html

개발 패키지에는 PDB·샘플이 있지만 C++ SDK 헤더/import library는 없었습니다. 비공개/접근 권한이 필요한 Unreal 서브모듈을 임의로 재구성하지 않았습니다.
