# Configuration

설정 위치는 모드 디렉터리의 `config/optimizer.toml`입니다. DLL 경로를 기준으로 찾으므로 현재 작업 디렉터리에 의존하지 않습니다. 실행 중 재로드는 지원하지 않습니다. 변경 후 게임을 재시작하세요.

TOML의 단순 section/key/value 형식을 지원합니다. 지원 값은 true/false, 명시된 숫자 및 preset 문자열입니다. UTF-8 BOM과 행 끝 주석은 처리합니다. 배열, inline table, 복수행 문자열, escape를 포함한 문자열은 지원하지 않습니다. 임의의 일반 TOML 문서를 읽는 라이브러리가 아닙니다.

| 키 | 범위 및 효과 |
|---|---|
| general.enabled | false면 코어 계측/작업/CSV 중지 |
| general.safe_mode | 자체 작업 예산을 0.25 ms 이하로 제한 |
| general.preset | safe/balanced/performance/custom, 게임 동작 변경 없음 |
| frame_optimizer.enabled | 자체 작업 큐 실행 여부 |
| frame_optimizer.task_budget_ms | 0.01–2.0, 협력적 예산 |
| frame_optimizer.max_tasks | 1–4096 |
| profiler.enabled/export_metrics | 계측 및 CSV 출력 각각 제어 |
| profiler.sample_interval_ms | 250–60000 |
| profiler.sample_capacity | 100–120000 프레임 입력; 실제 프레임 훅은 없음 |
| profiler.max_log_bytes | 4096–67108864 |
| profiler.log_retention | 1–10, 현재 파일 외 회전 파일 수 |
| memory_optimizer.cache_entries | 0–8192, 내부 값 캐시 최대 개수 |
| base_optimizer.enabled | 향후 게임 어댑터용 플래그; 현재 게임 캐시 미연결 |
| adaptive_optimizer.enabled | 모드 작업 예산의 동적 축소 |

safe는 기본 설정이며 상한 0.25 ms입니다. balanced/performance의 상한은 각각 0.5/1.0 ms지만 사용자가 지정한 더 낮은 예산을 올리지 않습니다. safe_mode가 true면 항상 0.25 ms 상한을 우선합니다. 프리셋으로 그래픽/AI를 변경하지 않습니다.

Fast Travel/Streaming/AI/Rendering/Network/Save는 검증된 게임 어댑터가 없어 true를 적어도 false로 정규화하고 상태 파일에 경고합니다. 문서 원안의 아직 지원하지 않는 키를 추가하면 안전한 기본값으로 돌아갑니다. 위험한 기능을 실행할 수 있는 숨겨진 설정은 없습니다.

잘못된 타입/범위/중복/알 수 없는 키가 있으면 파일 전체를 Safe 기본값으로 되돌리고 경고를 남깁니다. 개별 값만 무시하여 부분적으로 실험적 설정이 적용되는 일을 피합니다. 설정 파일은 64 KiB로 제한합니다.

CSV의 CPU는 전체 논리 프로세서 용량을 기준으로 정규화한 프로세스 CPU 비율입니다. 시스템 전체 CPU나 특정 게임 스레드 사용량이 아닙니다. RAM working set과 private bytes는 다른 지표입니다. `mod_update_ms`는 앞선 샘플링 구간의 자체 on_update 처리 시간 평균입니다. GPU/VRAM/Actor 수/게임 스레드 시간은 제공하지 않습니다. 게임 프레임 입력이 없으므로 프레임 통계 필드는 비워 둡니다.

Low FPS 정의: 느린 프레임 시간 상위 N%의 평균에 대한 역수입니다. 1% Low에는 100개, 0.1% Low에는 1000개 이상의 유효 프레임이 필요합니다. 백분위는 nearest-rank 방식입니다. 이는 계산기 구현의 정의이며 현재 게임 FPS 측정 결과가 아닙니다.
