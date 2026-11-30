# Palworld QoL Mods

제작 시간 표시와 상자 미리보기를 제공하는 독립 UE4SS Lua 모드입니다. Steam 싱글플레이와 UE4SS `ba2efd55`를 기준으로 개발했습니다.

> [!NOTE]
> 두 모드는 Lua 모의 테스트를 통과했습니다. 실제 게임에서 HUD 표시와 리플렉션 호출은 아직 검증하지 않았습니다.

## Craft Time

제작대를 가동한 뒤 가까이에서 조준하면 현재 항목의 진행률, 예상 남은 시간, 남은 개수가 표시됩니다. 예상 시간은 관측한 진행률 변화로 계산하므로 작업자나 작업 속도가 바뀌면 달라집니다. 작업이 멈추면 예상 시간 표시가 사라집니다.

## Chest Preview

싱글플레이에서 직접 설치한 상자를 가까이에서 조준하면 내용물이 표시됩니다. 같은 품목은 수량을 합산합니다. 최대 10종을 게임 내부 아이템 ID로 표시하고, 더 많은 종류가 있으면 생략된 종류 수를 표시합니다.

## 설치

1. 게임을 종료하고 배포 ZIP을 풉니다.
2. 원하는 모드 폴더인 `craft_time` 또는 `chest_preview`를 게임 설치 폴더 아래 `Pal/Binaries/Win64/ue4ss/Mods/`에 복사합니다.
3. 복사한 폴더에 `enabled.txt`와 `Scripts/main.lua`가 있는지 확인하고 게임을 실행합니다.

각 모드는 따로 설치할 수 있습니다. 비활성화하려면 해당 폴더를 UE4SS의 `Mods` 밖으로 옮긴 뒤 게임을 재시작합니다. 진단 로그는 `UE4SS.log`의 `[craft_time]`과 `[chest_preview]` 줄에서 확인할 수 있습니다.

## 개발 및 테스트

소스 폴더에 있는 `package.py`로 배포 ZIP을 만듭니다. 모의 테스트는 Lua 5.4에서 압축을 푼 패키지를 입력으로 받습니다.

```powershell
python package.py
Expand-Archive dist/palworld_qol_mods.zip -DestinationPath .\qol_test_package
lua tests/check.lua .\qol_test_package
```

## 참고 자료

- [Palworld 리플렉션 덤프](https://gist.github.com/DRayX/1839565378bc7fb7c92232e25a131d8a)
- [UE4SS 인벤토리 및 UMG 사용 사례](https://github.com/luibots/palworld-local-llm-companion/blob/master/mods/PalCompanionUI/scripts/main.lua)
