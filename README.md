# GasDediSample

Lyra에서 읽은 GAS · 데디케이티드 서버 패턴(PlayerState의 ASC, AbilitySet, 예측 실행)을 작은 스킬 시스템으로 직접 다시 만든 학습용 프로젝트입니다.

*A small skill system rebuilt from Lyra's GAS and dedicated-server patterns (ASC on PlayerState, AbilitySet, local prediction) — UE 5.8, server-authoritative.*

- 엔진: Unreal Engine 5.8 · C++ · Gameplay Ability System · CommonUI
- 네트워크: 데디케이티드 서버, 서버 권한 (PIE 데디 서버 + 클라이언트 2명으로 검증)
- 기간: 2026-12-07 ~ 12-13, 7세션 (세션 기록은 [관련 기록](#관련-기록))
- Lyra 코드는 복사하지 않았습니다. 구조와 패턴만 참고해 새로 작성했습니다.

## 데모

<!-- TODO: 두 클라이언트 화면 GIF (강타 → 상대 머리 위 바 감소, 쿨다운 표시) -->

완성 장면 4개를 PIE 데디(서버 1 + 클라 2)에서 확인했습니다.

| # | 장면 | 확인한 방법 |
| --- | --- | --- |
| 1 | A가 강타로 B를 때리면 두 화면 모두에서 B의 체력 바가 줄어든다 | 두 클라 화면 · 시각 로그 (서버 적용 → 두 클라 반영 2~3ms) |
| 2 | A의 HUD에 강타 쿨다운이 표시되고, 쿨다운 중에는 재사용할 수 없다 | 클라에서 쿨다운 태그로 차단 (RPC 없음), HUD 텍스트 |
| 3 | 전투 함성을 쓰면 5초 동안 강타 데미지가 오른다 (최대 2스택) | -30 → -50 → -70, 만료 시 복귀 |
| 4 | 지연 200ms에서도 내 화면의 강타는 즉시 실행되고, 결과는 서버 기준이다 | 클라 실행 +0ms · 서버 실행 약 +210ms, 서버 거절 시 쿨다운 롤백 |

## 구조

```mermaid
flowchart TB
    subgraph PS["AGDSPlayerState (복제, NetUpdateFrequency 100)"]
        ASC["UAbilitySystemComponent<br/>Mixed 모드"]
        AS["UGDSAttributeSet<br/>Health · MaxHealth · Mana · MaxMana<br/>AttackPower (OwnerOnly)"]
        ASC --- AS
    end

    subgraph CH["AGasDediSampleCharacter (Avatar)"]
        IN["입력 → InputTag"]
        OH["머리 위 체력 바<br/>UWidgetComponent"]
    end

    subgraph PC["AGasDediSamplePlayerController (로컬만)"]
        LAYOUT["UGDSPrimaryLayout<br/>Game · Menu · Modal 스택"]
        HUD["UGDSHUDWidget<br/>체력 바 · 강타 쿨다운"]
        LAYOUT --> HUD
    end

    SET["UGDSAbilitySet<br/>(데이터 에셋)"] -- "서버: PossessedBy에서 부여" --> ASC
    ICFG["UGDSInputConfig<br/>InputAction ↔ InputTag"] --> IN
    IN -- "TryActivateAbility" --> ASC
    CH -- "InitAbilityActorInfo(PS, Character)" --> ASC
    AS -. "어트리뷰트 변경 델리게이트" .-> HUD
    AS -. "어트리뷰트 변경 델리게이트" .-> OH
```

### 핵심 클래스

| 클래스 | 역할 | 포인트 |
| --- | --- | --- |
| [`AGDSPlayerState`](Source/GasDediSample/Player/GDSPlayerState.h) | ASC · AttributeSet의 Owner | 리스폰해도 상태가 남도록 캐릭터가 아니라 PS에 둡니다. 복제 모드 Mixed, PS 갱신 주기 100 |
| [`AGasDediSampleCharacter`](Source/GasDediSample/GasDediSampleCharacter.h) | ASC의 Avatar, 입력, 머리 위 바 | ASC 연결: 서버는 `PossessedBy`, 클라는 `OnRep_PlayerState`. 입력은 InputTag로 어빌리티를 찾아 발동 |
| [`UGDSAttributeSet`](Source/GasDediSample/AbilitySystem/GDSAttributeSet.h) | 수치 | 전부 `REPNOTIFY_Always`. `AttackPower`만 `COND_OwnerOnly` (내 버프 수치는 나만 알면 됨) |
| [`UGDSAbilitySet`](Source/GasDediSample/AbilitySystem/GDSAbilitySet.h) | 어빌리티 · 이펙트 부여 묶음 (데이터 에셋) | 서버에서만 부여 · 회수. 어빌리티마다 InputTag를 동적 소스 태그로 붙임 |
| [`UGDSHUDWidget`](Source/GasDediSample/UI/GDSHUDWidget.h) · [`UGDSOverheadHealthWidget`](Source/GasDediSample/UI/GDSOverheadHealthWidget.h) | HUD · 머리 위 바 | Tick 없이 어트리뷰트 변경 델리게이트와 쿨다운 태그 이벤트로 갱신 |

### 스킬

| 스킬 | 입력 | 실행 정책 | 내용 |
| --- | --- | --- | --- |
| 기본 공격 | LMB | ServerOnly | 앞쪽 구 오버랩 → 데미지 GE (Health -10) |
| 강타 | Q | **LocalPredicted** | 데미지 `-(AttackPower + 30)` (AttributeBased), 쿨다운 GE 3초 (`Cooldown.Attack.Slam`) |
| 전투 함성 | E | ServerOnly | Duration GE 5초, AttackPower +20, 스택 한계 2 |

같은 어빌리티 C++ 클래스(`UGDSGameplayAbility_BasicAttack`)를 쓰고, 강타 블루프린트만 실행 정책을 LocalPredicted로 바꿔 한 실행 안에서 ServerOnly와 비교했습니다.

### 어디서 실행되나

| 처리 | 데디 서버 | 소유 클라 | 다른 클라 (시뮬레이티드 프록시) |
| --- | --- | --- | --- |
| ASC ↔ 캐릭터 연결 | `PossessedBy` | `OnRep_PlayerState` | `OnRep_PlayerState` |
| AbilitySet 부여 · 회수 | O | - | - |
| 입력 → 어빌리티 발동 요청 | - | O | - |
| 기본 공격 · 전투 함성 실행 | O | - | - |
| 강타 실행 | O (확정) | O (예측) | - |
| 데미지 · 버프 GE 적용 | O | - | - |
| 쿨다운 GE | O (확정) | O (예측, 거절 시 롤백) | - |
| Health 복제 → UI 갱신 | - | O | O |
| AttackPower 복제 | - | O | - (`COND_OwnerOnly`) |
| HUD | - | O (로컬 컨트롤러만) | - |
| 머리 위 체력 바 | - (`NM_DedicatedServer`면 연결 안 함) | O | O |

## 실행 방법

- 엔진: **Unreal Engine 5.8** (런처 버전), Visual Studio 2026 + MSVC 14.50
- 빌드: `GasDediSample.uproject` 우클릭 → Generate Visual Studio project files → `GasDediSampleEditor` · `Development Editor` · `Win64`
- 데디 실행 (에디터 PIE): Play 옵션에서 **Net Mode = Play As Client**, **Number of Players = 2** → 데디 서버 1 + 클라 2가 한 프로세스에서 뜹니다
  - 런처 엔진이라 서버 타깃 패키징은 하지 않았습니다. 검증은 모두 PIE 데디입니다.
- 조작: 이동 WASD · 시점 마우스 · 점프 Space, **LMB** 기본 공격, **Q** 강타, **E** 전투 함성

### 확인용 콘솔 명령

| 명령 | 용도 | 주의 |
| --- | --- | --- |
| `NetEmulation.PktLag 200` | 지연 환경에서 예측 실행 비교 | 프로세스 전역에 남아 이후 생성되는 서버 · 클라 넷 드라이버 모두에 적용됩니다 |
| `AbilitySystem.DenyClientActivations 1` | 서버가 클라 예측 발동을 거절 → 롤백 확인 | 끝나면 0으로 되돌립니다 |
| `showdebug abilitysystem` | 어트리뷰트 · 태그 · 활성 GE 확인 | |

로그는 `LogGasDediSample` 카테고리에 `[데디케이티드 서버]` / `[클라이언트 N]` 접두어와 `t=` 시각을 붙여 찍습니다. PIE는 한 프로세스라 서버와 클라 로그의 시각을 그대로 비교할 수 있습니다.

## AI 활용 방식

Claude Code(CLI 에이전트)와 함께 작업했습니다. 규칙은 레포의 [`CLAUDE.md`](CLAUDE.md)에 있습니다.

### 맡긴 작업 / 직접 한 작업

| Claude Code에 맡긴 것 | 직접 한 것 |
| --- | --- |
| 뼈대: AttributeSet 매크로 · AbilitySet · InputConfig · HUD 레이아웃 · 위젯 클래스 · WidgetComponent | GAS 핵심 흐름: ASC 연결 호출 지점, `ActivateAbility` 본문(Commit → 타겟 → GE 적용 → End), 입력 → 어빌리티 핸들러, HUD · 머리 위 바 바인딩 |
| 확인용 로그(월드 접두어 · 시각), 엔진 소스에서 근거(`파일:줄`) 찾기 | 에셋: GE · GA · InputAction · IMC · 데이터 에셋 · WBP |
| 코드 리뷰, 커밋 전 정리(주석 · 이름 · 중복 제거) | PIE 데디 실행, 브레이크포인트 · watch, 화면 확인, 결과 판정 |

GAS와 언리얼 리플리케이션은 이 프로젝트에서 처음 다뤘기 때문에, "회사에서 바로 마주칠 핵심"(ASC 초기화 · 예측)은 직접 쓰거나 한 줄씩 설명을 받았습니다.

### 검증 방법

- 코드를 고칠 때마다 빌드하고, 빌드가 통과한 상태로만 커밋했습니다.
- 동작은 PIE 데디(클라 2)의 로그로 확인했습니다. 서버 · 클라 구분은 `GetDebugStringForWorld`, 순서와 지연은 `FPlatformTime::Seconds()` 시각으로 봤습니다.
- AI가 엔진 동작을 설명하면 설치된 5.8 소스의 `파일:줄`을 함께 받고, 브레이크포인트나 로그로 다시 확인했습니다.
- 로그만으로 판정할 수 없는 것(바가 실제로 줄었는지 등)은 화면으로 확인했습니다. 에셋은 저장 상태를 파일로 대조한 뒤 커밋했습니다.

### AI가 틀렸던 대표 사례

| 요청 | AI의 답 | 실제 | 알아챈 방법 → 대응 |
| --- | --- | --- | --- |
| 로그로 서버/클라 구분 | PIE 월드 이름(`UEDPIE_0`)으로 구분된다 | 접두어는 패키지 이름에만 붙고 월드 이름은 맵 이름 (`World.cpp:4422`) | 로그 6줄이 모두 같은 이름 → `GetDebugStringForWorld`로 교체, `CLAUDE.md` 규칙 추가 |
| 클라 콘솔로 어빌리티 발동 | `AbilitySystem.Ability.Activate`로 발동된다 | 명령이 CheatManager를 거치는데 클라 PC에는 CheatManager가 없음 | 브레이크포인트가 하나도 안 걸림 → 엔진 소스 추적, `EnableCheats` 후 동작 |
| `NetEmulation.PktLag` 적용 범위 | 명령을 입력한 클라의 송신에만 걸린다 (추측) | 프로세스 전역 설정으로 남아 이후 생성되는 모든 넷 드라이버에 적용 | 명령을 안 입력한 클라도 200ms 늦음 → 엔진 소스 확인 |

### 수치

| 항목 | 값 |
| --- | --- |
| 세션 | 7회 (2026-12-07 ~ 12-13) |
| 커밋 | 11개, 전부 본문에 `AI-assisted: Claude Code` 표기 |
| 기록한 AI 실패 | 11건 (실패 없던 세션 1회) |
| 실패에서 `CLAUDE.md`에 추가한 규칙 | 4개 (브레이크포인트 위치, PIE 서버/클라 구분, RemoteRole 해석, 엔진 표준 호출 순서 먼저 확인) |

실패 11건은 모두 세션 로그에 "요청 / AI의 답 / 실제 / 알아챈 방법" 형식으로 남겼습니다.

## 배운 점

- **ASC 연결은 "준비 순서가 보장되지 않는 두 객체"를 잇는 문제였습니다.** 캐릭터와 PlayerState는 따로 복제되므로 클라에서는 어느 쪽이 먼저 올지 모릅니다. 그래서 HUD와 머리 위 바 모두 양쪽 시점에서 "상대가 준비됐으면 연결"을 시도했고, 실제로는 매번 `OnRep_PlayerState` 쪽에서 연결됐습니다. 별도 서버 구조라면 엔티티 생성 패킷에 HP가 같이 실려 왔을 것입니다.
- **예측은 "무엇을 예측하느냐"를 직접 고르는 것이었습니다.** 강타를 LocalPredicted로 바꾸자 실행과 쿨다운은 즉시 반응했지만, 데미지 GE에 예측 키를 넘기지 않았기 때문에 체력은 왕복 후에 반영됐습니다. 서버가 거절하면 예측한 쿨다운이 롤백되는 것도 확인했습니다.
- **같은 바이너리가 서버와 클라를 모두 돌립니다.** 별도 서버 구조에서는 서버 실행 파일에 UI 코드가 아예 없었겠지만, 언리얼에서는 코드 안에서 NetMode · Role · `IsLocallyControlled`로 갈라야 합니다. PIE는 한 프로세스라 `IsRunningDedicatedServer()`가 false이므로 월드 단위인 `GetNetMode()`로 판단해야 했습니다.
- **로그는 출력 조건을 먼저 확인하고 읽어야 합니다.** 액터 이름은 월드마다 다르고(서버의 `C_1`이 클라에서는 `C_0`), 갱신이 실패해도 찍히는 로그도 있었습니다. AI의 설명도 같은 방식으로 근거 줄을 확인한 뒤 받아들였습니다.

## 관련 기록

- 세션 로그: [AI-GameDev-RoadMap `devlog/W03.md`](https://github.com/RainMaker3363/AI-GameDev-RoadMap/blob/main/devlog/W03.md) (세션별 한 것 · 검증 · AI 실패)
- 로드맵: [AI-GameDev-RoadMap](https://github.com/RainMaker3363/AI-GameDev-RoadMap)
- 캐릭터 · 레벨 에셋은 Unreal Engine Third Person 템플릿을 사용했습니다.
