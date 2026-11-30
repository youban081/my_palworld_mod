# Optimizer 설정과 CSV

기본 설정은 [optimizer.toml](../config/optimizer.toml)입니다. 설치 후에는 모드 폴더의 `config/optimizer.toml`을 수정하고 게임을 재시작합니다. DLL 위치를 기준으로 파일을 찾습니다.

## 설정 키

| 설정 | 기본값 | 범위 또는 동작 |
| --- | --- | --- |
| `general.enabled` | `true` | 계측, 모드 작업 및 CSV 활성화 |
| `general.safe_mode` | `true` | 내부 작업 예산을 0.25 ms 이하로 제한 |
| `general.preset` | `"safe"` | `safe`, `balanced`, `performance`, `custom` |
| `frame_optimizer.enabled` | `true` | 모드 자체 작업 큐 실행 |
| `frame_optimizer.task_budget_ms` | `0.25` | 0.01~2.0 ms |
| `frame_optimizer.max_tasks` | `256` | 1~4096개 |
| `profiler.enabled` | `true` | 계측 활성화 |
| `profiler.export_metrics` | `true` | CSV 출력 활성화 |
| `profiler.sample_interval_ms` | `1000` | 250~60000 ms |
| `profiler.sample_capacity` | `60000` | 100~120000개 프레임 샘플. 게임 입력 연결 전 |
| `profiler.max_log_bytes` | `4194304` | 4096~67108864바이트 |
| `profiler.log_retention` | `3` | 현재 파일 외 회전 로그 1~10개 |
| `memory_optimizer.enabled` | `true` | 내부 값 캐시 구성 |
| `memory_optimizer.cache_entries` | `512` | 0~8192개 |
| `base_optimizer.enabled` | `true` | 내부 캐시 구성에 반영. 게임 조회 연결 전 |
| `adaptive_optimizer.enabled` | `true` | 모드 작업 예산을 부하에 따라 축소 |

`safe`, `balanced`, `performance`의 예산 상한은 각각 0.25, 0.5, 1.0 ms입니다. 설정한 더 낮은 예산은 유지되며, `safe_mode = true`이면 0.25 ms 상한을 우선합니다. `fast_travel`, `streaming_optimizer`, `ai_optimizer`, `rendering_optimizer`, `network_optimizer`, `save_optimizer`는 게임 어댑터가 연결되기 전까지 꺼진 상태로 처리합니다.

## 파일 형식

단순한 TOML 섹션과 키·값, UTF-8 BOM, 행 끝 주석을 지원합니다. 배열, 인라인 테이블, 여러 줄 문자열과 이스케이프 문자열은 지원 범위 밖입니다. 설정은 최대 64 KiB이며, 지원하지 않는 키·타입·범위나 중복 키가 있으면 기본 설정을 사용하고 상태 로그에 경고를 기록합니다.

## 지표 해석

- 프로세스 CPU 사용률은 전체 논리 프로세서 용량을 기준으로 정규화합니다.
- 작업 집합 메모리와 private bytes는 각각 별도 필드로 기록합니다.
- `mod_update_ms`는 이전 샘플 구간의 모드 업데이트 평균 처리 시간입니다.
- 게임 프레임 입력이 연결되기 전에는 프레임 통계 필드가 비어 있습니다. 독립 계산기는 nearest-rank 백분위와 느린 프레임 평균의 역수로 Low FPS를 구합니다. 1% Low에는 유효 프레임 100개, 0.1% Low에는 1000개가 필요합니다.
