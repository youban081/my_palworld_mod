# Optimizer 구현 현황

현재 게임 연동 코드는 Windows 프로세스 지표를 수집해 CSV로 기록합니다. Release DLL, 기본 설정, 빌드·패키징·설치·제거 스크립트를 제공합니다.

| 영역 | 작성한 범위 | 다음 단계 |
| --- | --- | --- |
| 계측 | DLL 진입점, 버전 해시 검사, CPU·메모리 샘플링, 비동기 로그 | 게임 프레임·GPU·이벤트 계측 |
| 거점 보호 | 소속·의존성·분류 불명 보호 정책 | 실제 거점 판별 이벤트 연결 |
| 작업·캐시 | 작업 분산, 중복 제거, 리비전 기반 조회 | 게임 조회 및 인벤토리 변경 이벤트 연결 |
| 스트리밍 | 목적지 요청 관리 및 취소 정책 | 실제 빠른 이동·비동기 로딩 어댑터 |
| AI | 거리 히스테리시스와 내부 작업 예산 | 게임 AI·렌더링·네트워크·저장 분석 |
| 검증 | Release·ASan·설치 테스트, 배포 ZIP 재빌드 | 인게임·서버·장시간 검증 |

## 빌드 출력

- `dist/palworld_optimizer/dlls/main.dll`에는 고정 UE4SS용 계측 DLL이 있습니다.
- `dist/palworld_optimizer/config/optimizer.toml`에는 기본 설정이 있습니다.
- `dist/palworld_optimizer_project.zip`은 독립적으로 빌드할 수 있는 Optimizer 소스 패키지입니다.

[빌드와 설치](OPTIMIZER.md) · [테스트 결과](TEST_REPORT.md) · [게임 내부 조사](GAME_INTERNAL_ANALYSIS.md)
