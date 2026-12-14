# 게임 리소스

## MELTDOWN 게임 리소스

게임에서 사용하는 리소스는 [meltdown/](meltdown/) 아래에 있습니다. 기본 실행은 `scenes/meltdown.tscn`에서 F5, 보스전 단독 실행은 `scenes/kiln_boss.tscn`에서 F6입니다.

| 편집하려는 대상 | 위치 |
|---|---|
| 마당의 궁문 위치, 보스방 장식 | [마당 배치 씬](meltdown/maps/palace_courtyard/palace_courtyard.tscn), [보스방 장식 씬](meltdown/maps/kiln_chamber/kiln_chamber.tscn) |
| 기본 플레이어 | [마법기사](meltdown/characters/player/astral_knight/)의 `player.tscn`, `astral_knight.glb`, `astral_knight.gd` |
| 기본 보스 | [고룡 닉사라](meltdown/characters/bosses/astral_drake/)의 `kiln_warden.tscn`, `nyxara.glb`, `nyxara.gd`. 씬 루트의 `boss_title`로 이름을 지정합니다. |
| 이전 조합 | [퇴마사](meltdown/characters/player/player.tscn)와 [도깨비](meltdown/characters/bosses/kiln_warden/kiln_warden.tscn)는 [비교 씬](../scenes/moonfire_boss.tscn)에서 실행합니다. 두 조합의 체력바는 [warden_bar.gd](meltdown/characters/bosses/kiln_warden/warden_bar.gd)에서 그립니다. |
| 플레이어·보스 공용 재질 | [characters/](meltdown/characters/)의 `lacquer.gdshader`, `lacquer_rig.gd`. GLB의 정점 색과 UV를 사용합니다. |
| 일반 적 | [characters/enemies/](meltdown/characters/enemies/) 아래 개체별 폴더 |
| 여러 맵에 배치하는 물건 | [objects/](meltdown/objects/) 아래 건축물 `architecture/`, 파괴물 `destructibles/`, 함정 `traps/`, 일반 물체·연습 표적 `props/` |
| 적과 플레이어가 함께 쓰는 포신·방패 | [equipment/](meltdown/equipment/) |
| 사슬 고리·향로 불꽃·도깨비불 외형 | [effects/](meltdown/effects/) 아래 `chain/`, `censer/`, `spirit_bolt/` |
| 보스·일반 적 탄막의 타입, 탄속, 발사 순서와 궤도 | [탄막 설정 JSON](meltdown/combat/barrages/barrage_catalog.json)에서 보스 22종·일반 적 2종의 밀도와 지름을 편집. [1~10번 도감](../docs/implementation/barrage-atlas-01-10.png) · [11~22번 도감](../docs/implementation/barrage-atlas.png) |
| 지형·하늘·화면 윤곽 및 공용 재질 | [rendering/](meltdown/rendering/) |

## 외부 캐릭터 원본 팩

외부 팩은 `characters/<캐릭터명>/` 아래에 모델·재질·텍스처·애니메이션·배치용 씬을 함께 보관합니다.

- [SciFi Beast06 Bull](characters/scifi_beast06_bull/README.md): 스킨 3종, 애니메이션 29개.
- [Zombie Starter](characters/zombie_starter/README.md): MotusMan 모델, 좀비 동작 26종의 제자리/이동 포함 버전 총 52개.

## Git LFS

이 폴더의 `.fbx`, `.png`, `.jpg`, `.scn`, `.res`, `.ma` 파일은 Git LFS로 관리합니다. 코드·씬 텍스트(`.tscn`)·재질(`.tres`)·문서는 일반 Git으로 관리합니다.

Git LFS가 설치된 환경에서 평소처럼 커밋·푸시하면 대용량 파일도 함께 업로드됩니다. `.gitattributes`를 반드시 함께 커밋하세요.

다른 컴퓨터에서 저장소를 받은 뒤에는 프로젝트 폴더에서 다음을 실행합니다.

```powershell
git lfs install --local
git lfs pull
```

모델을 임포트하기 전에 LFS 다운로드를 마쳐야 합니다. LFS 포인터 파일만 받은 상태에서는 Godot가 모델·텍스처를 읽을 수 없습니다.
