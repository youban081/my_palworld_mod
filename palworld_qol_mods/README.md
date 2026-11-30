# 팰월드 제작 시간 / 상자 미리보기

두 모드는 각각 UE4SS Lua 모드입니다. 최적화 모드나 Chunk Loader가 필요하지 않습니다. 팰월드 Steam 싱글플레이와 설치된 UE4SS 버전 `ba2efd55`를 기준으로 작성했습니다.

| 폴더 | 사용법 |
|---|---|
| `craft_time` | 제작을 시작한 다음 가까이에서 제작대를 조준합니다. 현재 항목의 진행률과 남은 예상 시간, 남은 개수를 표시합니다. 작업 속도를 관측할 때까지 기다리며, 진행을 멈추면 예상 시간이 사라집니다. |
| `chest_preview` | 가까이에서 본인이 설치한 상자를 조준합니다. 같은 품목의 수량을 합산해 최대 10종과 나머지 품목 수를 표시합니다. 이름은 게임 내부 아이템 ID로 표시합니다. |

게임 종료 후 설치할 모드 폴더를 `D:\steam\steamapps\common\Palworld\Pal\Binaries\Win64\ue4ss\Mods`에 복사하세요. 각 모드 폴더에 `enabled.txt`와 `Scripts\main.lua`가 있어야 합니다. 비활성화하려면 해당 모드 폴더를 `Mods` 밖으로 옮기고 게임을 다시 실행하세요.

독립 동작 검사는 Lua에서 실행했습니다. 이 버전의 실제 인게임 HUD 표시와 팰월드 리플렉션 호출은 아직 확인하지 못했습니다. 오류가 나면 `ue4ss\UE4SS.log`에서 `[craft_time]` 또는 `[chest_preview]`를 확인할 수 있습니다. 두 모드 모두 싱글플레이에서만 읽기와 표시를 수행합니다.

게임 호출 참고: [Palworld 리플렉션 덤프](https://gist.github.com/DRayX/1839565378bc7fb7c92232e25a131d8a), [UE4SS 로컬 인벤토리 및 UMG 활용 사례](https://github.com/luibots/palworld-local-llm-companion/blob/master/mods/PalCompanionUI/scripts/main.lua). ETA는 진행률 샘플 간 변화로 산출하며 작업자 교대나 일시 정지 등에 따라 달라집니다.

