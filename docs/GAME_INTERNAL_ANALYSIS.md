# Optimizer의 팰월드 내부 조사

2026-11-30에 Steam 설치 파일과 기존 UE4SS 로그를 조사했습니다. 아래는 확인한 로컬 빌드 정보입니다. [조사 결과](../artifacts/game_inventory.json)

| 항목 | 관찰값 | 확인 위치 |
| --- | --- | --- |
| Steam 설치 빌드 | `25246127` | `steamapps/appmanifest_1623730.acf` |
| Unreal Engine | `5.1` | 기존 UE4SS 로그 |
| UE4SS | `3.0.1 Beta #0`, `ba2efd55` | 기존 UE4SS 로그 |
| UE4SS DLL | 19,772,928바이트. 지정 개발 바이너리와 해시 일치 | 설치 파일 및 개발 패키지 |
| 팰월드 C++ SDK 헤더 | 발견하지 못함 | 설치 폴더 `Win64` 아래 헤더 검색 |

## 확인한 UE4SS 인터페이스

고정 소스의 `UE4SS/include/Mod/CppUserModBase.hpp`, `UE4SS/src/Mod/CppMod.cpp`, `UE4SS/src/UE4SSProgram.cpp`에서 생성자·가상 소멸자와 이벤트 루프의 `on_update()`를 확인했습니다. 모드 로더는 `GetProcAddress`로 `start_mod`와 `uninstall_mod`를 찾고, 시작 시 `nullptr`을 반환하면 실패로 처리합니다. 개발 DLL에서 관련 export 20개를 확인해 import library를 생성했습니다.

## 게임 어댑터에 필요한 정보

| 기능 | 확인할 인터페이스 |
| --- | --- |
| 거점 보호 | 거점·팰의 소속 판별, 작업·운반·시설 변경 이벤트 |
| 빠른 이동 | 선택·취소·지도 닫힘, 이동 시작 및 조작 복귀 |
| World Partition | 비동기 요청·취소·준비 상태 |
| 인벤토리 및 공유 재료 | 변경 리비전과 모드 간 무효화 알림 |
| AI | 탐색 입력·수명, 내비게이션 변경, 결과 재사용 조건 |
| 월드 전환 및 GC | 약한 참조와 객체 수명 이벤트 |
| 렌더링 | 엔진 빌드의 셰이더·PSO·LOD API |
| 서버 및 저장 | 서버 권한, 복제·저장 수명주기 |

[설치 파일 조사 도구](../scripts/analyze_game.py)는 버전, 파일 해시, 모드 목록을 읽습니다. [리플렉션 조사 도구](../scripts/capture_reflection.lua)는 일회성으로 후보를 찾습니다. 실제 훅을 연결하려면 UE4SS 덤프와 게임 안에서 확인한 시그니처가 필요합니다.

## 참고 자료

- [고정된 UE4SS 소스](https://github.com/Okaetsu/RE-UE4SS/tree/ba2efd55c6f033df807ade1f100ab8debfe34f39)
- [UE4SS 팰월드 개발 패키지](https://github.com/Okaetsu/RE-UE4SS/releases/tag/experimental-palworld)
- [UE4SS C++ 모드 작성 안내](https://docs.ue4ss.com/dev/guides/creating-a-c%2B%2B-mod.html)
