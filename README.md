# Palworld Mods

팰월드용 UE4SS 모드와 개발 도구를 모은 저장소입니다. 각 프로젝트의 설치 방법과 검증 범위는 아래 문서에서 확인할 수 있습니다.

| 프로젝트 | 하는 일 | 현재 상태 |
| --- | --- | --- |
| [Palworld Optimizer](docs/OPTIMIZER.md) | Windows 프로세스 CPU·메모리 사용량을 CSV에 기록 | C++23 빌드와 코어·설치 테스트 통과. 실제 게임 성능 개선은 개발 중 |
| [Craft Time](palworld_qol_mods/README.md#craft-time) | 조준한 제작대의 진행률, 남은 개수, 예상 시간을 표시 | Lua 모의 테스트 통과. 실제 HUD 검증 전 |
| [Chest Preview](palworld_qol_mods/README.md#chest-preview) | 직접 설치한 상자를 조준하면 품목과 수량을 표시 | Lua 모의 테스트 통과. 실제 HUD 검증 전 |
| [Shared Base Upgrade](shared_base_upgrade/README.md) | 같은 길드의 여러 거점에 지은 건축물을 합산 | 합산 로직과 진단 모드 구현. 게임의 승인·UI 및 멀티플레이 연동 개발 중 |

## 문서

| 주제 | 문서 |
| --- | --- |
| 계측 모드 사용 | [빌드·설치](docs/OPTIMIZER.md) · [설정·CSV](docs/CONFIGURATION.md) · [호환성](docs/COMPATIBILITY_REPORT.md) |
| 구현 및 개발 상태 | [구조](docs/ARCHITECTURE.md) · [구현 현황](docs/COMPLETION_REPORT.md) · [내부 분석](docs/GAME_INTERNAL_ANALYSIS.md) |
| 검증과 제약 | [테스트](docs/TEST_REPORT.md) · [벤치마크](docs/BENCHMARK_REPORT.md) · [알려진 제약](docs/KNOWN_ISSUES.md) |
| 개발 환경 | [빌드 의존성](docs/DEPENDENCIES.md) · [코어 최적화](docs/OPTIMIZATION_REPORT.md) |

## 라이선스

프로젝트 코드는 [MIT 라이선스](LICENSE)를 따릅니다. 동봉된 UE4SS는 [별도 라이선스](third_party/ue4ss/ue4ss/LICENSE)를 따릅니다.
