# MELTDOWN — 기술 설계

- 버전: v0.14.0 / 2026-12-14
- 상태: 기존 빌드 조사, 순수 C++ 전투 및 Godot 연결 구현, Windows Debug/Release DLL 빌드와 Debug 실행 검증.
- 참조: [GAME_DESIGN.md](GAME_DESIGN.md), [COMBAT_DESIGN.md](COMBAT_DESIGN.md), [ROADMAP.md](ROADMAP.md)

## 1. 기술 기준 및 기존 프로젝트

- 대상은 Codex에 연결된 기존 `Project_Empty` Godot C++ GDExtension 프로젝트다. 이 문서는 신규 프로젝트 생성 요청이 아니다.
- 정확한 Godot 4.x 버전, godot-cpp 리비전, SCons/CMake 빌드 설정, 플랫폼, 등록 진입점, 현재 씬과 InputMap을 먼저 확인한다. 확인 없이 특정 버전으로 업그레이드하거나 기존 빌드 체계를 바꾸지 않는다.
- 핵심 게임 로직은 C++. C++ 표준은 기존 프로젝트와 godot-cpp 호환 범위를 따른다. 기존 씬, Resource, 셰이더, 에디터 기능을 활용한다. UI·연출용 보조 스크립트는 명확히 필요할 때만 사용하고 핵심 전투 규칙을 중복 구현하지 않는다.
- 확인 환경: Godot `4.7.2.stable.official.ed1daf0bf`, godot-cpp API 4.7 / 기존 스냅샷 `cedbd9e71b24eb2898b28867c5faf6114da9e5e2`, C++17, MSVC v145, SCons, 기존 로컬 Windows SDK. 엔진/의존성/빌드 스크립트는 교체하지 않았다.
- 복셀 스타터 프로젝트를 새로 가져올 필요 없음. 기존 복셀 코드가 있다면 삭제하지 않고, 실제 사용 필요성이 검증될 때만 통합한다.

## 2. 책임 분리(가벼운 구조)

`project.godot`에서 활성화한 Tripo Bridge 1.0.1(`addons/Tripo3d_Godot_Bridge/`)은 Tripo Studio 모델을 Godot 에디터로 가져오는 도구다. 가져온 외형을 전투에 적용할 때는 아래 플레이어·적 모델 교체 절차를 따른다. 사슬 접점, 복셀 차폐, 향로 발열은 C++ 전투 모델에서 관리한다.

아래 클래스명은 권장 예시다. 기존 프로젝트의 명명·폴더 관례를 우선하고, 필요하지 않은 매니저/인터페이스는 만들지 않는다.

실제 구현은 순수 C++ 모델과 Godot 표현으로 나눴고, v0.2.0에서 복셀 데이터/구현 파일을 추가했다. 표의 모든 권장 클래스를 생성한 것은 아니다.

| 실제 파일 | 책임 |
|---|---|
| `cpp/src/meltdown_sim.h/.cpp` | Godot 의존성이 없는 XZ 전투 모델. Heat, Attack/AttackRecord, 적/투사체/파편, 환경 상태·양쪽 피해·벽 충돌/우회, 강화, 웨이브·결과·초기화 |
| `cpp/src/meltdown_arena.h/.cpp` | 등록 노드 MeltdownArena. 키/마우스 입력 변환, 물리 틱 호출, 메시/HUD/합성음, 포커스 일시정지 |
| `cpp/src/dungeon_grid.h/.cpp` | 1m 정수 셀, 8m 청크, 변경 버전, 구간 질의·sweep, 청크 경계를 넘는 지지 연결 검사. Godot 의존 없음 |
| `cpp/src/meltdown_dungeon.cpp` | Simulation의 던전 배치·셀 피해·붕괴 전조/낙하 전환·착지 예상. 새 등록 클래스 없음 |
| `cpp/src/meltdown_dungeon_view.cpp` | MeltdownArena의 변경 청크별 노출 면 생성 및 교체 가능한 지형 Material 연결 |
| `tests/dungeon_grid_test.h`, `tests/meltdown_dungeon_test.gd` | 음수/경계/충돌/연결·모델 전투, 실제 입력·GPU·표현 교체·먼 청크 보존·복원 |
| `scenes/meltdown.tscn` | 원근 추적 카메라, 조명/환경, HUD와 실제 게임 루트. 프로젝트 기본 실행 씬 |
| `resources/meltdown/objects/` | 파괴 기둥·벽, 함정, 연습 표적, 재사용 궁문과 각 외형 스크립트 |
| `tests/meltdown_environment_test.gd` | 실제 입력의 기둥 손상/낙하/양쪽 피해/통과/복원 및 두 외형 비교. `-- capture`로 GPU 캡처 |
| `tests/meltdown_sim_test.cpp` | 순수 C++ 상태·충돌·공격 테스트, 사망/클리어/강화/재시작 및 결정적 봇 실행 |
| `tests/meltdown_scene_test.gd` | 실제 씬·InputMap·마우스 조준·타격/열·포커스·재시작 검증 |
| `tests/meltdown_feedback_test.gd` | 실제 Q/E 입력과 효과 수명·냉각 전환·큰 맵 이동·카메라/화면 밖 적 안내·초기화 검사. `-- capture`로 GPU 캡처 |
| `tests/meltdown_playthrough.gd` / `meltdown_visual.gd` | 실제 Godot 입력 3회 재생 / GPU 화면 캡처. 핵심 게임 규칙은 중복 구현하지 않음 |

기존 EntryPoint/GameInput/GameCamera, `scenes/main.tscn`, 복셀 코드·자산을 보존했다. `register_types.cpp`에 클래스 등록을 추가하고, `build_profile.json`에 BoxMesh/Label/InputMap/AudioStreamPlayer/AudioStreamWAV/PackedScene을 추가했다. 기존 SConstruct의 `src/*.cpp` 수집을 사용하며 vcxproj에는 파일 목록만 추가했다. `project.godot` 변경은 기본 실행 씬 한 줄이다. v0.1.4에서는 기존 MELTDOWN 모듈과 씬을 확장했으며 새 C++ 등록 클래스나 빌드 도구는 도입하지 않았다.

### v0.1.6 코드 정리

- 긴 `MeltdownArena::present()`를 환경 → 플레이어 → 적 → 공격 → 투사체 → 파편 → HUD 순서의 역할별 함수로 나눴다. 호출 순서와 표시 조건은 유지한다.
- 열 단계 색상은 `heat_color()`, PackedScene 생성·Node3D 확인·자식 등록은 `instantiate_visual()`로 모았다. 외형 리소스 교체 속성과 기본 메시 대체 동작은 유지한다.
- 환경 종류를 두 bool 대신 `EnvironmentKind::{Pipe, Wall, Pillar}`로 표현한다. `get_snapshot()`의 기존 `wall`/`pillar` bool 키는 열거형에서 계산해 테스트·Godot 연결 계약을 보존한다.
- 기둥 생성은 `Simulation::create_environment()`로 분리하고 블록 수·층 간격·기울기를 이름 있는 상수로 모았다. 값, 생성 순서, ID, 전투 규칙은 바꾸지 않았다. 새 모듈·등록 클래스·빌드 설정은 추가하지 않았다.

| 클래스 또는 모듈 | 책임 |
|---|---|
| PlayerController | 이동, 조준, 입력, 대시 상태, 캐릭터 표시 연동 |
| PlayerCombat | 공격 시작/예고/타격/회복, 공격 ID, 피해 요청, 검기 생성 |
| HeatSystem | 열 단계, 증가/소모, 오버드라이브 및 냉각 상태 머신 |
| CombatResolver | 범위·방향 판정, 피해 적용, 중복 적중 방지, 탄막 파괴 |
| EnemyController | 적 유형별 상태 머신, 공격 예고 및 이동 |
| ProjectileSystem | 적 탄환·플레이어 검기 생성/이동/수명/판정 |
| ArenaDirector / RunState | 스폰, 웨이브, 보상, 승패, 재시작 |
| UpgradeState | 런 내 강화 적용과 상한 |
| CombatPresentation | 파편, 검기, 섬광, 히트스톱, 사운드, 카메라 효과 |
| HUD | HP, 열, 상태, 웨이브, 입력 안내, 결과 |

```mermaid
flowchart TD
    Input[Input] --> PC[PlayerController]
    PC --> Attack[PlayerCombat]
    PC --> Heat[HeatSystem]
    Heat --> Attack
    Attack --> Resolver[CombatResolver]
    Resolver --> Enemies[EnemyController]
    Resolver --> Projectile[ProjectileSystem]
    Resolver --> Heat
    Resolver --> FX[CombatPresentation]
    Enemies --> Projectile
    Heat --> HUD
    Arena[ArenaDirector] --> Enemies
    Arena --> HUD
    Arena --> Upgrade[UpgradeState]
    Upgrade --> Attack
    Upgrade --> Heat
```

- `HeatSystem`은 가능하면 Godot 씬 의존성이 낮은 C++ 로직으로 작성하고 단위 테스트 가능하게 한다.
- `PlayerController`와 `EnemyController`는 Godot Node/CharacterBody3D 기반으로 등록 가능. 계산과 표현의 상태 소유권을 명확히 한다.
- 이벤트는 필요한 범위에서 직접 호출 또는 Godot signal을 사용한다. 전역 이벤트 버스, ECS, 서비스 로케이터, 복잡한 DI를 선제 도입하지 않는다.

## 3. 권장 씬 트리(논리 구조)

```text
Main (Node3D)
├── Arena (Node3D)
│   ├── Floor / Boundary (static collision)
│   ├── EnemyContainer (Node3D)
│   ├── ProjectileContainer (Node3D)
│   └── EffectContainer (Node3D)
├── ArenaDirector
├── Player (Node3D, 판정은 C++ 모델)
│   ├── VisualRoot (Node3D)
│   │   ├── FeedbackMesh
│   │   └── WeaponPivot / Weapon
│   └── Combat / Hit feedback (필요한 노드만)
├── CameraRig (Node3D)
│   └── Camera3D
├── Lighting / WorldEnvironment
└── HUD (CanvasLayer)
    ├── HP / Heat / State / Wave
    ├── UpgradePanel
    └── ResultPanel
```

WASD와 근접 방향은 카메라 전방의 XZ 투영을 따른다. 상하 입력은 1픽셀당 0.002라디안으로 어깨 높이 1.25m를 중심으로 시점을 회전시킨다. 초기 각도에서 위로 20°, 아래로 24°까지 허용한다. 카메라는 일반 점프 높이에서는 수평으로 추적하고 발이 1m를 넘으면 초과 높이만큼 올라간다. Space 점프의 시작 속도는 6m/s, 중력은 20m/s²이다.

`HUD/Aim` 중앙을 카메라에서 월드로 투영하고, 플레이어 깊이부터 조준선에 처음 닿는 적·지형을 찾는다. 총탄은 발 위 0.65m의 총구에서 그 점으로 향한다. 와이어는 조준선에 닿은 지형을 대상으로 삼으며, `Simulation::trace_wire()`가 총구 경로의 첫 접점과 선택 표면이 2cm 안에서 일치하는지 확인한다. 고정 셀과 이동 중 몸체 검사는 전투 모델이 담당한다.

`meltdown_dungeon.cpp`는 공중 앵커를 실제 `Rune` 셀로 한 개만 생성하고, 석재를 옮길 때 원래 셀의 내구도를 보관한다. 블록 크기로 견인 경로를 검사하고 도착 때 점유·바닥 지지를 다시 검사한다. 붕괴 발판은 두 전투 공간의 X=2…4, Z=−9…−7에 있는 바닥 셀 아홉 개를 제거·복원한다. `meltdown_sim.cpp`가 접지, 스윙의 접선 속도, 앵커 접촉 후 반동, 향로 발열·냉각을 갱신한다.

`meltdown_arena.cpp`는 입력을 전달하고 두 끝점 사이에 최대 48개의 고리를 재사용한다. 운반 중인 돌, 향로 불꽃, HUD는 모델 상태를 따라 그린다. `palace_gate.tscn`과 `palace_roof.gdshader`는 궁문과 담, `spirit_bolt.gdshader`는 적탄의 꼬리 표현을 담당한다. 탄속·피해와 엄폐 충돌은 C++에서 판정한다.

현재 실제 Player는 Node3D 아래의 기본 메시와 WeaponPivot이다. 평면 아레나에서는 CharacterBody3D/Jolt 충돌 대신 모델의 원형 몸체·분할 이동·선분 충돌을 사용한다. v0.2.0에서는 1m 셀 충돌과 평면 격자 우회를 추가했다. 고저차/임의 회전 구조물/다층 내비게이션은 지원하지 않는다. 카메라는 플레이어 주위를 좌우·상하로 회전하는 원근 카메라다. 씬 기준 오프셋 (1.25, 2.75, 5.9)m, 회전 (-14°, 4°, 0°), 수직 FOV 50°로 설정했다. 가로 마우스 이동 1픽셀당 0.0025라디안을 적용해 초기 오프셋과 방향을 함께 Y축 회전한다. 마우스 이동 즉시 시점을 갱신하고 이동 후 발 위치를 추적한다. 전투 중 커서를 캡처하고 일시정지·포커스 상실·강화 선택·전투 종료·씬 종료에서 해제한다. 재시작하면 씬의 초기 방향으로 복귀한다. 적·투사체·파편 노드는 모델 ID와 연결하여 생성/삭제하며 queue_free를 사용한다. 모델 컨테이너는 순회 후 삭제한다.

`meltdown_sim.h`의 `arena_half_size=24`, `arena_limit=23`을 바닥·그리드·외곽선·이동·스폰·탄환 수명의 공통 기준으로 쓴다. 맵을 넓힌 뒤 옛 ±12m에서 탄환이 사라지는 문제를 방지한다. 적 스폰은 현재 플레이어 위치 기준이며 9개 중앙/변/모서리 위치에서 안전 거리와 경계 조건을 테스트한다.

Q의 피해 반경/연출 수명은 `vent_radius`, `vent_effect_duration`으로 공유한다. 공격과 Q의 재질을 분리해 검기 색 변화가 충격파 색에 섞이지 않게 한다. Q 충격파와 E/냉각 링은 ArrayMesh, 증기는 고정 8개 메시, 잔상은 최대 6개 메시를 재사용한다. 표현 타이머는 시뮬레이션 진행 시간만큼 감소하므로 일시정지/결과/강화 선택에서는 멈춘다. 재시작 시 타이머·잔상을 초기화한다. 추가 엔진 클래스나 빌드 의존성은 도입하지 않았다.

## 4. 공격 및 열 처리 계약

- `AttackSpec`: 공격 종류, 피해, 사거리, 각도, 타격 지연, 쿨다운, 열 증가량, 열 단계에서 계산된 플래그 등.
- `AttackContext`: 고유 attack ID, 시전자, 시작 방향, 시작 시 열 단계 스냅샷, 이미 피해를 준 대상 집합, 열 획득 여부.
- `DamageResult`: 유효 적중, 실제 피해량, 처치, 장갑 손상 여부 등.
- `HeatState`: Normal / Overdrive / Cooling, 수치와 남은 시간. 상태 전이는 COMBAT_DESIGN의 명세를 따른다.
- 수치의 단일 소유자 유지. HUD나 셰이더가 열을 직접 변경하지 않는다.
- 공격 전진 방향과 범위는 타격 시점에 고정된 스냅샷을 사용한다. 검기가 지연 적중하는 경우 공격 ID와 수명이 유지되어야 한다. 오래된 공격이 오버드라이브/냉각을 넘겨 열을 부정하게 추가하지 않도록 초기에는 상태 전이 시 세대 ID를 증가시켜 이전 세대의 열 충전을 거부하는 방식을 권장한다.
- 물리 프레임 중심으로 이동·피해·충돌을 처리한다. 쿨다운과 타이머는 delta 기반으로 프레임 속도와 무관하게 동작하도록 한다. 화면 효과/히트스톱이 타이머에 미치는 영향은 일관되게 정한다.
- 한 프레임에 객체를 제거하면서 순회 중인 컨테이너를 무효화하지 않도록 삭제 예약 또는 안정적 ID를 사용한다. Godot 노드의 생명주기를 존중한다.

### 전투 프레임의 권장 순서

다음은 최초 권장안이다. 실제 v0.1.1은 플레이어 공격을 적 AI보다 먼저 처리하며, 정확한 순서는 COMBAT_DESIGN 10절을 따른다. 모델 `_physics_process` 호출은 기본 60Hz, delta 기반이며 0~0.1초 범위의 유효 delta만 받는다. 사망/결과/강화 선택/일시정지에서는 진행을 멈춘다. 현재 히트스톱은 없어 전역 시간 배율을 바꾸지 않는다.

1. 입력 및 플레이어 상태 전이(E/Q, 대시 포함).
2. 이동, 적 AI, 공격 예고·타격 예약.
3. 공격 판정 및 파괴 가능 탄환 제거.
4. 남은 적 탄환 이동/피격, 적 공격 피해와 적 사망 처리. 공격에 따른 열 갱신은 중복 없이 처리한다.
5. 상태·웨이브 갱신, 시각 효과와 UI 갱신.

Godot 노드별 콜백 순서에만 의존하지 말고 필요한 충돌 처리 순서를 명시한다. 실제 구현에서 순서 조정이 필요하면 COMBAT_DESIGN의 판정 계약과 테스트를 함께 갱신한다.

## 5. 탄막과 물리

- 레이어 예시: World, PlayerBody, EnemyBody, EnemyProjectile, PlayerProjectile. 실제 번호는 기존 설정과 충돌하지 않도록 조사 후 결정.
- 근접 공격은 `intersect_shape` + 방향 검사 또는 단순 XZ 거리/내적 기반 판정으로 시작한다. 범위가 넓은 탄막 파괴도 동일한 시각적 부채꼴 기준 사용.
- 빠른 대시·탄환은 이전 위치에서 현재 위치까지 sweep 또는 ray/segment 검사를 고려하여 터널링을 방지한다.
- 초기 탄환은 단순 위치/속도/수명 데이터로 충분. Area3D 등 기존 구조가 적합하면 재사용한다. 실제 병목이 나타난 후 풀링, 일괄 업데이트, MultiMesh를 도입한다.
- Godot 내비메시는 사용하지 않는다. 열린 시야는 방향 벡터로 이동하고, 복셀 벽으로 막히면 점유 격자의 A*와 몸체 여유 검사로 우회한다.

## 6. 복셀과 파괴 연출

지상 적은 직선 추격이나 기존 경유점을 먼저 시도한다. 우회가 필요할 때는 목표의 지면 위치에 해당 적의 몸체가 들어갈 수 있는지 같은 충돌 검사로 확인하고, 막힌 목표에는 A* 탐색을 시작하지 않는다. 플레이어가 석벽에서 내려오거나 장애물이 사라지면 다음 추격 갱신에서 다시 판단한다.

전투 예고의 부채꼴은 각도별로 단위 반경 메시를 공유하고, 각 인스턴스가 방향과 실제 피해 반경을 적용한다. 고정 크기의 완전한 고리와 돌진 예고도 재사용한다. 보스 탄막의 예고선은 현재 엄폐물까지의 거리를 반영하며, 강타에서 탄막으로 전환할 때 강타의 회전과 배율을 초기화한다.

v0.2.0 사용자 요청으로 제한된 복셀 던전을 구현했다. 아래 1m 격자·청크 재메싱·연결 분리는 현재 범위에 포함하며, 무한 월드·Godot 동적 삼각형 콜라이더 재생성·개별 블록 RigidBody는 도입하지 않는다.

### 1m 격자와 공간 분할

- 월드 1단위 = 1m. 셀 `(x,y,z)`는 `[x,x+1) × [y,y+1) × [z,z+1)`을 점유하고 중심은 `+0.5`다. 모든 축의 월드→셀은 floor, 셀→청크는 음수를 보정한 floor division이다. 예: 셀 -1은 청크 -1/로컬 7, 셀 -9는 청크 -2/로컬 7.
- `DungeonGrid`는 청크 좌표를 키로 한 map과 청크 내부 8³ 셀 배열이다. 초기 48m 바닥/벽/기둥 배치는 44개 청크, 바닥 2,304셀, 벽 54셀, 기둥 20셀이다. 저장 청크 수는 비어 있는 높이 영역을 포함한 공간 배치에 따른다.
- 셀 변경 시 자기 청크와 맞닿은 면의 이웃 청크 버전만 변경한다. 메시 생성은 노출된 면만 포함하며 청크 밖 이웃도 조회한다. 숨은 면·중복 경계 면 없이 청크별 ArrayMesh로 묶는다. 현재는 면별 쿼드이며 greedy meshing/옥트리/스트리밍은 없다.
- 공격/이동/sweep의 AABB가 겹치는 청크와 셀만 조회한다. 빠른 탄환/낙하 블록은 후보 셀의 확장 AABB와 선분 진입 시각을 비교한다. DDA는 사용하지 않았으며 큰 월드/긴 대각선은 후보 범위 비용을 다시 측정해야 한다.
- 벽 이동 충돌과 공격 차단의 기준은 같은 점유 데이터다. 파괴 상태가 바뀐 물리 틱에서 충돌도 변경하고 이어지는 표현 갱신에서 청크를 다시 만든다. Godot 물리 콜라이더와 중복 소유하지 않는다. 임의 Godot RigidBody/CharacterBody가 자동으로 이 지형에 충돌하는 기능은 없다.
- 적 우회는 현재 평면 영역의 1m 격자 A*이며 몸체 여유와 높이를 검사한다. 선택한 다음 지점까지 이동하도록 유지해 모서리에서 경로가 왕복하지 않게 했다. 직접 시야가 열리면 직선 이동으로 돌아간다. 복잡한 다층/대규모 내비게이션은 대상이 아니다.

### 파괴, 지지와 낙하

- 벽 셀의 HP/종류/전조는 `DungeonGrid`가 소유한다. 기존 기둥은 `EnvironmentObject`의 지지부 HP·전조와 `FallingBlock`의 외형을 유지하고, 1m 셀에 소유자 ID로 등록한다. 기둥 전조 종료 때 해당 셀을 비우고 벽 지지를 다시 검사한다.
- 한 근접 공격의 대상 셀을 먼저 수집한 뒤 피해를 일괄 적용한다. `AttackRecord::hit_cells`로 직접 타격과 같은 공격의 검기 중복을 방지한다. 셀에 피해를 줘도 열을 충전하지 않는다.
- 여섯 면 연결로 벽 성분을 탐색한다. 청크 경계를 넘어 바닥/기둥에 연결되면 유지하고, 끊긴 성분은 1초 예고 후 전체를 비운 다음 낙하 블록으로 만든다. 현재는 작은 던전의 벽 전체 연결을 파괴 사건 시 검사하며, 청크마다 독립 붕괴시키지 않는다. 구조 강도/하중은 계산하지 않는다.
- 벽 조각은 수직 낙하, 기둥 조각은 기존 방향성 탄도 운동이다. 낙하 충돌은 1m 축 정렬 상자, 대상 몸체의 수평 반경으로 확장한 상대 선분과 높이 구간이다. 바닥/고정 셀에 닿는 시점까지만 접촉 피해를 검사하고 정지한다. 쌓임·반발·회전·잔해 재복셀화는 없다.
- 착지 예상은 1/60초 간격의 탄도 sweep으로 현재 고정 지형을 조회한다. 착지 원의 높이도 지형 접촉 높이를 따른다. 굵은 틱/벽 모서리에서 예측과 실제 접촉에는 근사 오차가 있을 수 있으며 원은 피해 영역이 아니다.
- 현재 배치의 파괴 가능 셀은 총 74개로 한 판의 큰 조각 수도 그 이하로 제한된다. 런타임 지형 추가/무한 생성은 없다. 더 큰 맵을 도입할 때 활성 낙하 개수, 연결 탐색, 재메싱의 프레임 예산을 먼저 설정한다. 8m와 16m 청크의 성능 비교는 아직 하지 않았다.

### 표현 리소스 계약

v0.2.2에서 작은 복셀 샘플 생성기/시각 스크립트/셰이더/씬 6개와 `detail_pillar_visual` C++ 속성을 제거했다. 기본 씬과 환경 테스트는 기존 두 외형으로 복원했다. v0.2.3은 이 형상 위에 석재/잉크 렌더링을 적용한다. 지형 모델·8m 청크·카메라·프로젝트 설정은 유지한다.

- `scenes/meltdown.tscn` 루트의 `dungeon_material`은 교체 가능한 Material이다. 기본 `dungeon_stone.gdshader`는 면별 UV 0..1과 셀 상태의 vertex COLOR로 바닥/벽·손상·예고를 구분한다. 바닥에는 엇갈린 석판 무늬를 그리고 벽에는 1m 줄눈을 표시한다. 교체 셰이더도 전조와 손상을 구분해야 한다.
- 고정 지형 형상은 1m 큐브의 노출 면이다. 재질·텍스처 교체가 점유나 HP를 바꾸지 않는다. 임의 모양의 고정 메시로 바꾸려면 노출 면 생성 계약을 별도로 확장해야 한다.
- 기둥과 떨어진 벽 조각은 기존 `pillar_block_visual` PackedScene을 공유하며 중심 피벗/1m 외형을 따른다. 기본/대체 씬 모두 1m로 갱신했다. 교체 가능한 효과음 속성은 유지한다.

### 셀 셰이딩과 외형 교체 (v0.14.0)

- `dungeon_stone.gdshader`: 노출된 `floor_color`, `wall_color`, `ink_color`, `texture_strength`로 팔레트/무늬를 조정한다. 기둥은 `terrain_palette=false`와 상태별 `tint`를 사용한다. 로컬 좌표에 고정된 얼룩/긁힘은 낙하 블록과 같이 움직이며 시간 노이즈나 추가 형상을 생성하지 않는다.
- 바닥 석판은 표면 좌표를 1/16m 단위로 샘플링한다. 궁문의 등불과 보스방 성화는 청회색 석재 위의 방향 표식이다. `foundry_sky.gdshader`는 달과 여러 겹의 산등성이를 그린다.
- `resources/meltdown/characters/`의 GLB에는 관절 역할을 하는 노드와 메시가 있다. 동작은 게임 상태에 맞춰 스크립트에서 계산한다. Blender에서 모델을 수정할 때는 각 씬의 `Rig` 아래 노드 이름·계층과 회전 중심을 유지한다. `lacquer_rig.gd`가 개체마다 재질을 따로 만들며 `lacquer.gdshader`는 정점 색을 바탕색으로, 셰이더의 `UV.x`를 금속 마스크로, `1 - UV.y`를 발광 마스크로 읽는다.
- `scenes/meltdown.tscn`은 `player_visual`에 `player/astral_knight/player.tscn`, `kiln_warden_visual`에 `bosses/astral_drake/kiln_warden.tscn`을 지정한다. `astral_knight.gd`는 추진·과열 시 망토의 날개를 펴고 `Loadout`에 표시된 장비가 있으면 장식 방패를 숨긴다. `nyxara.gd`는 탄막 충전·발사와 내려찍기 진행도에 따라 턱, 앞발, 날개를 움직인다. 보스 외형 루트의 `boss_title` 메타데이터를 생성 시 읽어 HUD에 표시한다.
- `scenes/moonfire_boss.tscn`은 같은 보스전을 상속하고 두 외형만 아래 조합으로 바꾼다. `boss_title`이 없으면 기존 도깨비 이름을 사용한다.
- `player/player.tscn`은 `moon_runner.glb`를 사용한다. `MeltdownArena`는 `pose_runner`와 `fire_pulse`가 모두 있으면 이동·사슬·추진·가열·공격 상태를 전달한다. `moon_runner.gd`는 시뮬레이션 시간과 이동 거리로 자세를 계산한다. 숨긴 `Rig/TrailProfile`의 메시를 오버드라이브 잔상에 재사용한다. 두 메서드가 없는 외형은 기존 `FeedbackMesh` 또는 작은 표시기로 열과 피격을 보여 준다.
- `bosses/kiln_warden/kiln_warden.tscn`은 `sun_warden.glb`를 사용한다. 전조가 시작되면 시뮬레이션이 지정한 방향을 따르고 `pose_warden`이 발사 단계·내려찍기 진행도·체력에 맞춰 탈과 팔, 노심, 고리를 움직인다. 승리 시 보스 판정은 즉시 종료되고 `play_defeat`가 남은 외형을 한 번만 소멸시킨다. `warden_bar.gd`는 상단 체력바를 그린다. 외형은 충돌·피해·탄막 타이밍을 결정하지 않는다.
- 카메라의 `InkOutline`은 불투명 장면의 색과 깊이를 같은 픽셀 격자에서 읽는다. 기본 전투 씬의 `pixel_height=0`은 화면 픽셀 단위로 샘플링한다. `400`으로 설정하면 1280×800 화면에서 한 칸이 2×2px이다. 기본 씬은 1.75픽셀 이웃과 비교하고 기본 깊이 임계값 0.12m를 거리에 따라 늘린다. Forward+에서는 화면의 법선 차이로 꺾이는 면의 경계도 그린다. 11~42m 구간의 원경은 안개색을 섞는다. 윤곽 패스 이후 반투명 전투 효과와 HUD를 그린다.
- 석재 `dungeon_stone.gdshader`, 궁문의 `cel_surface.gdshader`, 기와 `palace_roof.gdshader`는 `cel_light.gdshaderinc`의 세 단계 방향광과 푸른 그림자 색을 공유한다. 노심실의 점광원은 거리 감쇠를 적용한다. 궁문의 단청 팔레트는 `palace_gate.tscn`, 하늘색은 `foundry_sky.gdshader`, 안개와 윤곽은 `scenes/meltdown.tscn`의 `Ink_material`에서 조정한다.
- `render_priority=-128`인 이 패스 뒤에 반투명 전조·기술 효과와 Canvas HUD를 그린다. `width_pixels=0`으로 윤곽만 끌 수 있다. `tests/meltdown_render_test.gd`는 GPU에서 같은 정지 장면의 윤곽과 격자를 각각 바꿔 비교하고 체력바 픽셀 및 시뮬레이션 상태를 검사한다.

- 기본 적은 단순 메시 조합 + HP 기반 외형 변화 + 사망 파편으로 구현한다.
- 중장갑형은 6~12개 안팎의 외부 장갑 조각을 별도 시각 파츠로 배치하고, HP 임계값에 따라 일부를 숨기거나 떨어뜨린다. 이 수치는 시작 제안이다.
- 실제 이동/피격 콜라이더는 단순한 대표 형태로 유지한다. HP 기반 장갑 탈락은 초기에는 시각적 효과이며 별도 장갑 내구도를 강제하지 않는다.
- 파편은 GPUParticles3D, MultiMesh 또는 소수의 경량 메시로 처리한다. 수명과 동시 활성 개수에 상한을 둔다. 적마다 수십 개 RigidBody3D를 생성하지 않는다.
### 플레이어·적 모델 교체

1. Godot에서 `scenes/meltdown.tscn`을 열고 루트 **Meltdown**을 선택한다. 인스펙터의 해당 Visual 속성에 새 PackedScene을 넣고 저장한 뒤 F5로 실행한다. 실행 중 속성을 바꾸는 경우에는 다음 한 판 초기화 또는 연습장 전환 때 적용된다.
2. 플레이어·일반 적·보스의 기본 씬은 `resources/meltdown/characters/` 아래 각 개체 폴더에 있고, 연습 표적은 `objects/props/training_target/`에 있다. 예를 들어 사격형은 `characters/enemies/forge_gunner/forge_gunner.tscn`을 복제하고 모델을 바꿔 **Forge Gunner Visual**에 지정한다. 전용 애니메이션은 해당 캐릭터의 `animations/`에 둔다. 전체 경로는 [리소스 안내](resources/README.md)를 따른다.
3. 기본 규격은 Node3D 루트, 발밑 원점, +Y 위쪽, −Z 전방, 1단위당 1m다. 가져온 모델은 빈 Node3D 아래에 넣어 높이·크기·방향을 맞춘다. 몸체, 체력바, 바닥 전조를 보고 모양과 실제 공격 범위가 잘 맞는지 확인한다.

| 선택 노드 (외형 루트 기준) | 게임에서 적용하는 표현 |
|---|---|
| `FeedbackMesh` (MeshInstance3D) | 플레이어는 열·피격·회피 색을 이 메시에 입힌다. 원본 재질을 유지할 모델에는 작은 발광 부위만 이 이름으로 둔다. 생략하면 게임이 열 표시용 도형을 붙인다. 적은 전조·피격 때 이 메시를 잠깐 착색한 뒤 원래 재질로 복구한다. 생략하면 체력바가 해당 색을 표시한다. |
| `WeaponPivot/Weapon` (플레이어, Node3D) | 기본 회전이 0인 피벗이 조준 방향 기준으로 검을 휘두른다. 자식 Weapon의 원래 크기를 기준으로 오버드라이브 때 확대한다. 최종 무기의 모양·위치·회전 보정은 자식에서 편집한다. |
| `Armor0` ~ `Armor7` (중장갑형, Node3D) | 지정된 파츠가 체력 단계에 따라 숨겨진다. 총 HP·피해는 C++ 모델에서 결정한다. |

어떤 선택 노드도 없는 Node3D 씬을 연결할 수 있다. 빈 슬롯이나 Node3D가 아닌 루트에는 기본 상자를 표시한다. 체력바·바닥 전조·Q 충격파·E 코어와 타이머 링은 아레나가 소유한다. 외형 씬은 메시와 표현만 담는다. 콜라이더·입력·피해 처리를 추가하지 않는다. 애니메이션 클립이나 스켈레톤 본 매핑은 실제 리깅 자산을 도입할 때 정한다.

### 맵·웨이브 배치 편집 (후속 설계)

현재 `Simulation::create_dungeon()`이 바닥과 벽 3구간을 만들고 `create_environment()`가 기둥 4개의 위치와 붕괴 방향을 정한다. 배관/장갑벽은 기존 교체용 씬이다. `spawn_wave()`는 일반 웨이브 4×4 수량표와 플레이어 주변 8.5m 후보로 실전 적을 생성하며, 연습장에서는 `reset()`이 고정 표적 3개를 배치한다.

5웨이브는 같은 `Simulation`에서 24×24셀 바닥과 1×2×3셀 엄폐벽 네 곳으로 교체한다. 이전 드롭·붕괴 예약·낙하 블록을 정리하고 청크 메시와 환경 표시를 다시 만든다. 적 종류 5는 기존 플레이어 슬롯 5를 보존해 전용 외형 슬롯 6에 연결한다. `kiln_warden_visual`은 보스 외형, `resources/meltdown/maps/kiln_chamber/kiln_chamber.tscn`은 궁문·성화 장식이다. `scenes/kiln_boss.tscn`은 기본 씬을 상속하고 `start_at_boss`로 같은 전투를 바로 실행한다.

향후 맵 씬에는 1m 격자 기준 벽 시작점·길이·높이·방향, 함정 종류·위치·방향, 이름 있는 스폰 지점을 두는 안을 검토한다. 웨이브 리소스는 적 종류·수와 해당 지점을 참조한다. 예를 들어 2웨이브 사격형 2마리를 북쪽 입구에 연결한다. 재시작 시 배치 데이터를 읽어 C++ 시뮬레이션의 초기 지형과 스폰을 구성하는 것이 목표다.

## 7. 데이터/리소스

### 보스·일반 적 탄막 편집

패턴의 `pitch_offsets_degrees`는 조준각에 더할 상하 각도의 순환 배열(−60°~60°)이다. 탄 번호와 발사 회차를 더해 배열을 순회하며 빈 배열은 0°다. 리소스의 탄속은 3차원 속력이다. 플레이어 피격은 탄과 발의 상대 높이가 몸통 1.2m와 겹치는 시간 구간에서 수평 충돌을 검사한다.

보스 탄막의 재생 길이는 루트의 **Boss Barrage Duration Multiplier**로 조정한다. 기본값은 1이며 한 판을 시작할 때 읽는다. 2로 설정하면 첫 예고, 발사 간격과 탄의 최대 수명이 2배가 되고 탄속과 초당 회전각은 절반이 된다. 패턴 사이 회복 시간은 각 리소스 값을 사용한다.

단독 보스 씬은 배열에서 유효하게 로드된 처음 10개를 숫자 키에 연결하고 대괄호로 전체 배열을 탐색한다. 프리뷰와 자동 순환 모두 같은 발사 시작 함수를 사용한다. HUD 분모는 실제 로드된 패턴 수다.

`scenes/meltdown.tscn`의 Meltdown 루트에서 **Boss Patterns** 배열을 편집한다. `resources/meltdown/combat/barrages/`의 보스용 `.tres` 22종을 드래그해 추가·재정렬할 수 있다. 특정 패턴을 반복 연습하려면 `scenes/kiln_boss.tscn`의 루트에서 배열을 해당 리소스 하나로 지정하고 F6을 누른다. 24종 프리셋의 수치는 [탄막 JSON](resources/meltdown/combat/barrages/barrage_catalog.json)의 patterns에서 편집한다. 기존 .tres는 같은 경로를 유지하며 catalog_id로 해당 행을 선택한다. 새 패턴은 JSON 행과 .tres를 복제하고 양쪽 키를 맞춘 뒤 씬 슬롯에 배정한다. 파일을 저장하고 실행 중인 게임을 종료한 후 F6으로 다시 열면 변경값을 읽는다.

| JSON 필드 | 편집 단위와 효과 |
|---|---|
| speed_mps | 기본 탄속(m/s). 스탬프 탄은 각 씨앗의 속도 배율을 곱한다. |
| lane_offsets_degrees | 씨앗 한 개당 동시에 발사할 상대 수평각 목록. 예를 들어 [-6, 0, 6]은 한 갈래를 세 갈래로 펼친다. |
| volleys | 한 패턴의 발사 횟수(1~64). sequence는 stages를 순환한다. |
| windup_seconds / interval_seconds | 첫 발의 예고 시간과 스탬프의 발사 간격. sequence는 두 번째 발사부터 해당 단계의 delay_seconds를 쓴다. |
| pitch_offsets_degrees | 탄 번호와 회차에 따라 순환하는 상하 각도(°). |
| type_diameters_m | 파일 맨 위에서 sequence, rotating_stamp, mirrored_stamp의 기본 지름을 m 단위로 지정한다. |
| diameter_m | 해당 패턴의 기본 지름을 덮어쓴다. 생략하면 타입 기본값을 따른다. |
| shot_diameters_m | 한 번에 생성되는 탄 중 일부의 지름을 덮어쓴다. 키는 1부터 시작하는 탄 번호다. 같은 번호를 매 발사마다 적용하며, 해당 번호가 없는 짧은 단계에는 적용하지 않는다. |

지름은 0.08~1.6m다. 예를 들어 triple_tap의 {"4": 0.64}는 7갈래 중 네 번째만 지름 0.64m로 만들고 나머지는 sequence의 0.32m를 사용한다. 탄 몸체, 예고선 폭, 플레이어·지형 충돌은 같은 지름에서 계산하고 꼬리는 시각 효과로 그린다. 스탬프 번호는 원주 복사 순서 → 반사 방향 → stamp 항목 → lane_offsets_degrees 순이다. sequence 번호는 stages의 angles_degrees 순서 → lane_offsets_degrees 순이다.

sequence의 동시 탄 수는 현재 단계의 기준 각도 수 × 갈래 수다. 스탬프는 씨앗 수 × 갈래 수 × radial_copies이며, mirrored_stamp는 여기에 좌우 두 방향을 곱한다. 한 회에 64발까지 허용한다. 예를 들어 5번의 7개 갈래를 5개로 줄일 때 가운데 탄을 계속 크게 두려면 번호도 4에서 3으로 바꾼다.

| 타입 | 생성 규칙 |
|---|---|
| `sequence` | `stages`에 기록한 발사 순서와 각도를 사용한다. 타입을 생략한 이전 리소스도 이 방식이다. |
| `rotating_stamp` | `stamp`의 탄 묶음을 원 둘레에 등간격으로 복사하고 회차마다 각도를 더한다. |
| `mirrored_stamp` | 탄 묶음의 각도, 발사구 오프셋, 비행 중 회전 방향을 좌우로 반사한다. 원주 복사와 조합할 수 있다. |

`stamp` 한 항목의 X는 조준 방향 기준 각도(°), Y는 기본 탄속 배율(0.1~3), Z는 좌우 발사구 위치(−2~2m)다. `radial_copies`는 원주 복사 수, `volleys`는 발사 횟수, `rotation_per_volley`는 다음 회차의 발사각 변화(°)다. `turn_degrees_per_second`는 발사 후 초당 회전각이다. `windup_seconds`는 첫 예고, `interval_seconds`는 회차 간 간격이다. 예를 들어 `arrow_wheel.tres`의 화살촉 10발 × 4방향 × 12회는 480발이다. 스탬프 타입은 한 회차 64발, 패턴당 64회까지 읽는다. 전체 투사체 동시 상한은 256개다.

일반 적은 같은 루트의 **Blast Node Pattern**과 **Forge Gunner Pattern**을 사용한다. 방사형은 월드 +Z, 사격형과 보스는 예고 시작 때 플레이어가 있던 방향을 0°로 삼는다. 리소스의 회복 시간과 단계 타이머를 일반 적에게도 적용한다. 곡선탄은 수평면에서 일정한 각속도로 돌고 높이는 수직 속도에 따라 변한다. 공중 예고선은 같은 궤도를 최대 6° 단위의 선분으로 보여 준다.

`MeltdownArena::restart()`가 유효한 리소스를 순수 C++ 값으로 복사한다. 잘못된 슬롯은 경고와 함께 건너뛰고 유효한 항목이 없으면 기존 5발 부채꼴을 사용한다. Simulation이 패턴 순번과 단계 타이머를 소유한다. 공중 예고선과 탄은 같은 발사 위치와 3차원 속도를 사용한다. 전조는 탄 수명과 현재 벽·맵 경계까지 표시한다. 발사구 오프셋은 외형 기준 위치이며, 부위 파괴에 따른 발사 취소는 후속 작업이다. 패턴 구성의 참고 자료는 [BulletML Reference](https://www.asahi-net.or.jp/~cs8k-cyu/bulletml/bulletml_ref_e.html)와 [Godot Resources](https://docs.godotengine.org/en/stable/tutorials/scripting/resources.html)다.

- v0.3.0에서 드롭 목록, 장착한 종류·횟수, 포신/방패 숙련은 순수 C++ Simulation에 둔다. 사망 처리는 한 번만 드롭을 생성한다. 포신은 기존 투사체 벽/적 연속 충돌을 쓰며 같은 일제사격은 적중 기록을 공유한다. 방패는 적 탄이 지형보다 먼저 플레이어에 닿은 경우에만 방어 방향·횟수를 검사한다.
- 적 외형, 바닥 장비, 손에 든 장비는 `resources/meltdown/equipment/cannon.tres`와 `shield.tres` 메시를 공유한다. 아레나의 `Loadout`은 플레이어를 따라가며 HUD에 장비·숙련·남은 횟수 및 가장 가까운 교체 대상을 표시한다. 외형을 교체할 때 적의 포신/장갑에도 같은 메시를 사용하면 드롭을 알아보기 쉽다.

초기에는 간단한 C++ 설정 구조체 또는 Godot Resource를 사용한다. 기존 프로젝트가 이미 데이터 정의 방식을 가지고 있다면 그 방식에 맞춘다.

- `CombatConfig`: 기본 이동·대시·공격 파라미터, 열 단계와 상태 타이머.
- `EnemyConfig`: 유형, HP, 이동, 공격 간격, 탄막 수·속도, 전조 시간, 외형 리소스.
- `UpgradeDefinition`: ID, 이름, 설명, 효과 유형, 수치, 최대 중첩.
- `WaveConfig`: 적 종류·수량·생성 지연, 보상 여부.
- 공유 Resource는 정의로 사용하고 런 중 변경되는 HP·열·쿨다운은 각 인스턴스의 상태에 둔다.

## 8. 구현 순서와 검증

### 환경 오브젝트와 리소스 교체 — v0.2.0 기둥

- `EnvironmentObject`는 지지부 HP/전조/차단을, `FallingBlock`은 블록 ID/소유 기둥/층/XZ/높이/속도/착지 예상점/Y축 회전/낙하·착지/적중 ID를 관리한다. 규칙은 `meltdown_sim.*`의 순수 C++에 있다.
- `Simulation::reset()`이 `create_environment()`를 호출해 기둥 4개/블록 20개를 만든다. 모델에 에셋 경로를 넣지 않는다. 이전 배관/벽 모델·리소스는 보존하지만 기본 배치에서 제외한다.
- 지지부는 기존 `blocking()` 기반 사각 장애물/시선/모서리 우회를 재사용한다. `update_environment()`는 기둥의 부채꼴 피해를 생략하고 전조 종료 시 차단을 해제한다. `update_falling_blocks()`는 적/투사체 처리 뒤 낙하를 갱신한다.
- 낙하는 `y += vy·dt - g·dt²/2`, `vy -= g·dt`로 계산하며 착지 시간을 풀어 이동 시간을 자른다. 높이 구간과 상대 XZ 선분을 겹쳐 접촉을 검사한다. 블록당 대상 ID로 중복 방지하고 실제 피해에만 밀침을 적용한다.
- v0.2.0의 대표 충돌/외형은 중심 피벗의 1m 축 정렬 상자이며 낙하 중 Y축 회전은 없다. 고속 수직·수평 접촉, 머리 위 오피격, 회피, 10/60/120Hz 바닥 착지, 착지 후 무해화를 검사한다.
- 고정 복셀과의 충돌을 추가했고 블록 간 반발/쌓임, 임의 Godot 물리 노드와의 충돌은 없다. 잔해는 통행 가능하다. 기존 XZ 캐릭터 제어와 C++ 빌드를 유지한다.
- `MeltdownArena::present_blocks()`는 블록 ID별 시각 씬/현재 그림자/착지 예상 원을 관리한다. 외형 transform은 모델을 따른다. 원은 착지 예고용이며 피해 영역으로 사용하지 않는다. 착지 시 경량 파편/효과음을 재생한다.

리소스 교체 절차:

1. `scenes/meltdown.tscn` 루트의 **Pillar Block Visual** (`pillar_block_visual`)에 블록 한 조각의 PackedScene을 지정한다. 기본 `pillar_block.tscn`, 대체 `pillar_block_alternate.tscn`을 제공한다. C++ 재컴파일 없이 교체 가능하다.
2. 루트는 Node3D, 피벗은 **블록 중심**이다. 모델 높이는 중심 높이이며 1m 크기를 기준으로 한다. 외형 크기를 바꿔도 충돌은 자동 변경되지 않는다. 판정 형상 변경 시 C++ 수치·COMBAT_DESIGN·테스트를 함께 갱신한다.
3. 선택 메서드 `set_environment_state(state, health_ratio, remaining)`로 정상 0/손상 1/전조 2/낙하 3/잔해 4를 표시한다. `pillar_block_visual.gd`는 export된 body/cracks/재질만 바꾼다. 게임 상태/중력/피해를 GDScript·노드 이름에서 결정하지 않는다. 각 블록은 착지하면 개별 잔해 표현으로 바뀐다.
4. `environment_warning_sound`, `environment_burst_sound`의 AudioStream으로 경고/붕괴·착지음을 교체한다. 비우면 합성음, M으로 음소거한다. 현재 공용 플레이어라 동시 이벤트는 마지막 소리가 우선한다.
5. 씬 없음/잘못된 루트는 기본 상자로 대체한다. 표현 메서드가 없어도 모델 transform/접촉은 유지한다. 실행 중 교체는 시각 노드만 재생성하고 HP·낙하·적중 이력을 유지한다.
6. 이전 `pipe_visual`, `wall_visual`은 이전 실험용이다. 이들은 바닥 중심 피벗이므로 기둥 블록의 중심 피벗 계약과 혼동하지 않는다.

환경 테스트는 두 외형의 실제 입력 재생을 비교하며 HP/열/상태/블록 궤적·착지·회전, 착지 원 위치, 시각 transform, 실행 중 교체/일시정지/복원을 검사한다. GPU는 `-- capture`, 일반 속도 오디오 경로는 fixed-fps 없이 `-- sound`로 검사한다.

### 기존 전투 검증 순서

- 기존 프로젝트를 빌드 가능한 상태로 확인하고 변경 전 baseline 기록.
- 플레이어와 고정 표적, 기본 공격, 대시부터 실행 확인.
- HeatSystem의 경계 조건을 독립적으로 테스트한 후 HUD 및 시각 효과 연결.
- 탄막 적 1종과 고온 강공격 탄막 파괴를 구현해 핵심 루프 검증.
- 나머지 적/장갑 파괴, 웨이브, 재시작, 강화, 연출 순으로 추가.
- 기존 빌드 명령, Godot 프로젝트 실행 명령은 실제 저장소에서 확인한 후 문서에 기록한다. Windows용 DLL 또는 실행 파일을 빌드/실행하지 않았다면 완료라고 하지 않는다.

### 테스트 체크리스트

- COMBAT_DESIGN의 9개 수용 기준.
- 공격 방향과 마우스 조준, 카메라 기준 이동, 아레나 경계, 대시 충돌 및 무적 종료.
- 빠른 탄환/대시의 충돌 누락 여부.
- 웨이브 전환과 연속 재시작에서 적/투사체/타이머 정리, 잘못된 노드 참조 및 누수 검사.
- 강화 상한, 난수 시드가 필요한 경우 재현성 확인.
- 프레임률과 최대 활성 탄환/파편/적 수 기록. 목표 PC 60fps는 목표일 뿐 측정 결과가 아니다.
- 엔진 또는 테스트 환경 부족 시 실행하지 못한 항목과 재현 절차를 명시.

## 9. 변경 이력

- v0.14.0 / 2026-12-14 — 마법기사와 고룡의 동작, 보스 이름 설정 및 비교 씬을 문서화했다.

- v0.13.0 / 2026-12-14 — 플레이어와 보스 GLB의 관절, 재질, 전투 상태 연동과 대체 외형 처리 방식을 기록했다.

- v0.12.0 / 2026-12-09: 공용 JSON의 밀도·크기 규칙과 C++ 발사 데이터 변환을 문서화했다.

- v0.11.2 / 2026-12-09: 밀도 조정 뒤의 리소스 편집 예시를 갱신했다.

- v0.11.1 / 2026-12-09: 기본 리소스의 탄속과 발사 횟수 조정 기준을 반영했다.

- v0.11.0 / 2026-12-09: 패턴별 상하 각도, 3차원 탄도 예고와 상대 높이 피격 판정을 기록했다.

- v0.10.2 / 2026-12-09: 보스 탄막의 재생 길이 배율과 적용 범위를 기록했다.

- v0.10.0 / 2026-12-09: 공용 탄막 리소스의 생성 타입, 일반 적 슬롯과 곡선 궤도 계산 기준을 기록했다.

- v0.9.6 / 2026-12-09: 거리에 따른 깊이 임계값과 Forward+ 법선 경계, 낮 조명 시안을 기록했다.
- v0.9.5 / 2026-12-09: 궁문·석재 공용 셀 조명과 화면 해상도 윤곽, 재질 편집 위치를 기록했다.

- v0.9.3 / 2026-12-07: MELTDOWN 리소스를 용도별로 배치하고, 마당의 궁문 네 곳을 하나의 맵 씬에서 편집하도록 정리했다.

- v0.9.2 / 2026-12-07: 성벽 위 목표의 지상 추격 검사와 전투 예고 메시 재사용 방식을 기록했다.

- v0.9.1 / 2026-12-07: 프로젝트에 포함된 Tripo Bridge 버전과 외형 제작에서의 용도를 기록했다.

- v0.9.0 / 2026-12-07: 공중 앵커 셀, 견인 경로와 재배치, 붕괴 발판, 향로 상태 및 궁궐 리소스의 책임을 기록했다.
- v0.8.1 / 2026-12-07: 고정 조준점과 어깨 카메라 상하 회전을 반영했다.
- v0.8.0 / 2026-12-07: 3D 사격, 와이어 고정 셀 추적과 몸체 이동 검사, 조준점 표시를 추가했다.
- v0.7.0 / 2026-12-01: 방향별 캐릭터 그림의 교체 위치, 픽셀 격자·원경·화구 조명과 GPU 검사 방법을 기록했다.
- v0.6.1 / 2026-12-01: 보스 단독 씬의 숫자 키 패턴 선택과 HUD 순번 표시를 반영했다.
- v0.6.0 / 2026-12-01: 보스 탄막 10종과 데이터 편집·검증 기준을 반영했다.
- v0.5.1 / 2026-12-01: 보스의 탄막 목록, 발사 단계 데이터와 부위 파괴 시 전조 동기화 방안을 조사했다.
- v0.4.0 / 2026-11-29: 노심실 보스전의 진입·전투·재시작 기준을 반영했다.
- v0.3.2 / 2026-11-29: 마우스 좌우 회전과 카메라 전방을 따르는 이동·조준을 반영했다.
- v0.3.1 / 2026-11-29: Shift 대시·Space 점프 조작과 착지 기준을 반영했다.
- v0.3.0 / 2026-11-29: 장비 상태와 친화 투사체·방패 판정, 적·드롭·장착 메시 공유 계약을 기록했다.

### 재현 명령 (프로젝트 루트, PowerShell)

```powershell
powershell -ExecutionPolicy Bypass -File .\cpp\build.ps1
powershell -ExecutionPolicy Bypass -File .\cpp\build.ps1 -Configuration Release
powershell -ExecutionPolicy Bypass -File .\tests\run_meltdown_tests.ps1
$meltdownGodot = Join-Path $env:USERPROFILE 'Downloads\Godot_v4.7.2-stable_win64.exe\Godot_v4.7.2-stable_win64_console.exe'
& $meltdownGodot --path .
& $meltdownGodot --headless --path . --script tests/meltdown_scene_test.gd
& $meltdownGodot --headless --path . --fixed-fps 60 --script tests/meltdown_playthrough.gd
& $meltdownGodot --headless --path . --fixed-fps 60 --script tests/meltdown_actor_visual_test.gd
& $meltdownGodot --headless --path . --fixed-fps 60 --script tests/meltdown_feedback_test.gd
& $meltdownGodot --headless --path . --fixed-fps 60 --script tests/meltdown_environment_test.gd
& $meltdownGodot --path . --fixed-fps 60 --disable-vsync --script tests/meltdown_environment_test.gd -- capture
& $meltdownGodot --path . --fixed-fps 60 --disable-vsync --script tests/meltdown_feedback_test.gd -- capture
& $meltdownGodot --path . --fixed-fps 60 --disable-vsync --script tests/meltdown_visual.gd
& $meltdownGodot --path . --fixed-fps 60 --disable-vsync --script tests/meltdown_render_test.gd
& $meltdownGodot --headless --path . --script tests/framework_test.gd
& $meltdownGodot --headless --path . --script tests/voxel_terrain_test.gd
& $meltdownGodot --headless --path . --fixed-fps 60 --script tests/meltdown_dungeon_test.gd
& $meltdownGodot --path . --fixed-fps 60 --disable-vsync --script tests/meltdown_dungeon_test.gd -- capture
```

실행 중인 게임을 종료한 뒤 DLL을 다시 빌드한다. Godot F5는 C++를 자동 빌드하지 않는다. 이 PC의 실행 경로는 기존 `.vscode/launch.json`에서 확인했으며 다른 PC에서는 `$meltdownGodot`을 조정한다. 제한된 작업 환경의 테스트에서는 해당 프로세스의 `APPDATA`를 `cpp/.cache/appdata`로 지정해 로그/셰이더 캐시를 작업 폴더 안에 저장했다. 일반 실행에는 필요하지 않다.

빠른 fixed-fps 입력 재생은 실제 오디오 믹서 시간보다 빨라 자동 전투/화면 검증에서 음소거한다. 음소거하지 않은 빠른 재생에서는 AudioStreamPlaybackWAV 종료 경고를 관찰했다. 일반 속도의 표적/효과음 경로와 음소거 자동 재생에서는 최종 종료 경고가 없었다. 최종 사운드 품질/청취 평가는 미실시다.

`get_snapshot()`은 환경 목록을 포함한 읽기 전용 상태를 테스트에 제공한다. Godot 테스트는 실제 Input 액션과 viewport 로컬 마우스 이벤트를 재생하고, 전투의 HP/열을 외부에서 조작하지 않는다. 순수 C++ 테스트에서는 승리 경로/피해/충돌 경계를 독립 검사하기 위해 상태를 직접 설정한다. 자동 사망 3회는 사람의 플레이 평가나 자연스러운 완주 검증을 대체하지 않는다.

Release DLL은 빌드했고, 실행 검증에는 Godot 에디터 실행 파일이 선택하는 Debug DLL을 사용했다. 별도 Release 배포 EXE/PCK 생성 및 실행은 미실시다. 검증 수치와 후속 작업은 ROADMAP에 기록한다.

- v0.2.7 / 2026-11-29: 캐릭터·적의 외형 슬롯 6개와 기본 씬, 교체 규격과 전투 재생 검사를 기록했다.
- v0.2.6 / 2026-11-29: 전방 어깨 시점의 거리와 하향각을 미세 조정했다.
- v0.2.5 / 2026-11-29: 전방 카메라의 거리·높이·각도 조정과 검증을 반영했다.
- v0.2.4 / 2026-11-29: 원근 추적 시점과 조준/후방 적 안내를 반영하고 배치 편집 설계안을 기록.
- v0.2.3 / 2026-11-26: 교체 가능한 석재 팔레트/단계 명암/표면 무늬, 깊이 윤곽 패스와 GPU 비교 테스트 추가. 기존 빌드·모델 유지.
- v0.2.2 / 2026-11-26: 작은 복셀 샘플과 전용 속성 제거, 기본 1m 표현/두 외형 회귀 테스트 복원. 기존 빌드와 모델 유지.
- v0.2.1 / 2026-11-26: 0.125m 외형 생성/공유 메시, 첫 기둥 전용 교체 속성, 고정 바닥 샘플과 모델 동일성 검증을 기록. 전투 모델·카메라·빌드 설정 변경 없음.
- v0.2.0 / 2026-11-26: DungeonGrid와 순수 모델/표현 구현 파일 추가. 1m/8m 규격, 부분 재메싱, 셀 충돌/우회, 지지 연결 붕괴, 재질 교체 및 검증 범위를 기록. SCons/엔진은 유지하고 vcxproj 파일 목록과 모델 테스트 컴파일 입력만 추가.
- v0.1.6 / 2026-11-26: 화면 갱신 책임 분리, 환경 종류 열거형, 기둥 생성/상수 및 외형 생성 중복 정리. 기존 동작·리소스 계약·빌드 구조 유지.
- v0.1.5 / 2026-11-26: FallingBlock 탄도/상대 접촉, 중심 피벗 블록 씬, 그림자·착지 원·교체/일시정지 검증을 기록.
- v0.1.4 / 2026-11-25: C++ 환경 모델/벽 충돌·우회, PackedScene/AudioStream 교체 속성, 표현 계약과 실제 자산 교체/GPU 검증 절차를 기록.
- v0.1.3 / 2026-11-25: 환경 상태/판정과 교체 가능한 표현 리소스의 분리, 장애물 도입 시 변경 범위, 자산 교체 검증안을 문서화. 구현 변경 없음.
- v0.1.2 / 2026-11-25: 맵 크기 단일 기준, 고정 오프셋 추적 카메라, 근처 스폰, Q/E 표현 노드와 실제 입력 검증 명령을 반영.
- v0.1.1 / 2026-11-25: 실제 환경·파일·모델 구조·평면 충돌·재현 명령·검증 한계를 반영.
- v0.1.0 / 2026-11-25: 기존 GDExtension 프로젝트를 유지하며 최소 전투 구조, 상태 소유권, 충돌 순서, 단순 장갑/파편 및 테스트를 제안. 실제 저장소 미조사.


### v0.9.4 / 2026-12-07 — 대성당 GLB와 정적 충돌

- `scenes/cathedral_arena.tscn`은 `meltdown.tscn`을 상속한다. 기본 실행 씬과 기존 씬 파일은 수정하지 않았다. `resources/meltdown/maps/cathedral/assets/`에 GLB 8개와 원본 설명을 보관한다. ZIP의 GLB와 설치된 파일은 바이트 단위 일치를 확인했다.
- 모듈 22개(높은 기둥 6, 부서진 기둥 2, 아치 3, 교량/계단 각 2, 고리 6, 광장 1)를 배치했다. 일반 모듈 0.5배, 아치 0.65배, 고리 0.75배다. 광장은 XZ 0.45배/Y 0.5배의 바닥 장식이며 윗면·고리 장식 약 2.5cm는 별도 발판 판정이 아니다.
- `DungeonGrid::static_boxes`와 `GridHit::static_box`가 단순 AABB 지형을 기존 선분/sweep 검사에 추가한다. 플레이어 몸체, 와이어의 첫 접점, 사격 차폐, 점프 천장·착지가 같은 데이터로 판정된다. 기존 복셀 피해·지지 연결·낙하 규칙은 유지한다.
- `MeltdownArena::test_collision_boxes`는 low/high Vector3 쌍 배열이다. 씬 로딩 시 유한값과 양의 크기를 검증하고 재시작할 때 모델에 전달한다. 비어 있는 기본 씬은 기존 경로를 사용한다. 테스트 씬에서는 원래 파괴 벽/기둥·붕괴 바닥을 제거하고 연습 표적·장비를 유지한다. 공중 Rune 셀은 계속 렌더링한다.
- 충돌은 모델의 연결된 부품별 경계 상자 및 고리의 단순 잡기 상자 1,200개다. 같은 상자를 Godot StaticBody3D/BoxShape3D에도 배치했다. 아치 전체를 한 상자로 막지 않으며, 기존 C++ 플레이어는 Godot 물리 대신 모델의 상자를 사용한다. 원본 메시의 삼각형과 완전히 일치하는 충돌은 아니다. 장식 틈·곡면에는 보수적인 여유가 있다.
- `collision_manifest.json`과 씬의 `test_collision_boxes`, `Cathedral/Collision`은 같은 배치의 기록이다. 모델을 옮기거나 배율을 바꾸면 이 세 가지도 함께 갱신해야 한다. 임의 회전·애니메이션 지형이나 파괴 가능한 GLB는 지원하지 않는다.
- `tests/cathedral_collision_test.h`는 기존 C++ 테스트 실행기에 연결했다. `tests/cathedral_arena_test.gd`는 실제 입력으로 임포트·와이어·계단·사격·열·재시작·공중 앵커 표시·향로·아치 통과를 검사한다. `-- capture <출력 폴더>`는 GPU 캡처를 저장한다.
- 실행: Godot에서 `scenes/cathedral_arena.tscn`을 열고 F6. F5는 기존 MELTDOWN이다. Debug/Release DLL을 모두 빌드했으며 실행 검사는 Debug DLL/D3D12에서 수행했다. Release 패키지 내보내기는 하지 않았다.
