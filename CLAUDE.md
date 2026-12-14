# CLAUDE.md (미니 프로젝트 GasDediSample용)

> 이 파일은 GasDediSample 레포 루트에 `CLAUDE.md`라는 이름으로 넣는다. (0단계 3주차~)
> 공통 규칙(`<GameDev 루트>/CLAUDE.md`: 나에 대해, 환경, 답변 · 커밋 규칙, 세션 로그 형식)과 함께 읽힌다. 여기에는 이 프로젝트에만 해당하는 것만 둔다.
> AI 실패 노트에서 나온 교훈은 "실패에서 추가된 규칙" 섹션에 계속 추가한다.

## 현재 진행

- 현재: **0단계 4주차** (주차가 바뀌면 이 줄만 수정)
- 작업 범위 추가 경로(로드맵 레포, Lyra, 엔진 GAS 소스)는 `.claude/settings.local.json`의 `additionalDirectories`에 등록한다 (공개 레포라 `settings.json`에 절대 경로를 넣지 않는다)

## 프로젝트

- 목적: Lyra의 GAS · 데디케이티드 서버 패턴을 학습하고 작은 스킬 시스템으로 재구현하는 포트폴리오 프로젝트 (공개 레포)
- 참고 코드: Lyra (`<GameDev 루트>/Reference/LyraStarterGame`). 참고만 하고 코드를 그대로 복사하지 않는다.
- 네트워크 모델: 데디케이티드 서버, 서버 권한(Server Authoritative)

## 작업 방식

- 나는 학습 중이다. 코드를 작성할 때 **왜 그렇게 하는지** 짧게 설명한다.
- 엔진 API는 설치된 5.8 소스에서 시그니처를 확인한 뒤 쓴다.

## C++ 규칙

- Epic C++ 코딩 표준을 따른다 (접두사 U/A/F/E/I, PascalCase).
- UObject를 가리키는 멤버 포인터는 반드시 `UPROPERTY()` 또는 `TObjectPtr` + `UPROPERTY()`로 선언한다.
- 새 모듈 의존성이 필요하면 `.Build.cs` 수정 사항을 함께 알려준다.
- 헤더에는 가능한 전방 선언을 쓰고 include는 cpp로 옮긴다.
- `*.Target.cs`의 `DefaultBuildSettings` · `IncludeOrderVersion`은 내가 요청하지 않는 한 바꾸지 않는다 (엔진 업그레이드 때 문제가 되는 지점).

## 네트워크 규칙

- 게임플레이 상태 변경은 서버에서만 한다. 변경 지점마다 `HasAuthority()` 확인 여부를 명시한다.
- Server RPC는 Owner가 있는 액터에서만 동작한다는 점을 고려한다. 입력 검증이 필요한 RPC는 검증 로직을 함께 작성한다.
- 리플리케이션 프로퍼티는 `GetLifetimeReplicatedProps`에 등록하고, 필요하면 복제 조건(COND_*)을 제안한다.
- 클라이언트 전용 처리(UI, 이펙트)는 `IsLocallyControlled()` 또는 NetMode로 구분한다.

## GAS 규칙

- ASC는 PlayerState에 둔다 (Owner = PlayerState, Avatar = Character). 이유는 리스폰 시 상태 유지.
- 어빌리티 · 이펙트 · 어트리뷰트 부여는 데이터 에셋(AbilitySet 패턴)으로 한다.
- 어빌리티의 NetExecutionPolicy와 예측 여부를 항상 명시한다.
- 수치 변경은 GameplayEffect를 거친다. 어트리뷰트를 직접 Set하는 코드는 이유가 있을 때만 쓴다.
- GameplayTag는 `Ability.*`, `State.*`, `Cooldown.*`, `InputTag.*` 계층으로 관리한다.

## UI 규칙

- UI는 CommonUI 기반. 화면은 Activatable Widget을 상속하고 레이어(Game / Menu / Modal)에 푸시한다.
- 게임패드 포커스와 입력 모드 전환을 고려한다.
- 어트리뷰트 표시는 어트리뷰트 변경 델리게이트에 바인딩한다 (Tick 폴링 금지).

## 빌드

```
"<엔진 루트>/Engine/Build/BatchFiles/Build.bat" GasDediSampleEditor Win64 Development -Project="<프로젝트 루트>/GasDediSample.uproject" -WaitMutex
```

- `<엔진 루트>` · `<GameDev 루트>`의 실제 경로는 공통 `CLAUDE.md`의 환경 표에 있다 (공개 레포라 절대 경로를 두지 않는다)

## 기록

- 세션 로그는 공통 규칙의 형식으로 로드맵 레포 `devlog/`에 남긴다 (프로젝트 이름: `GasDediSample`, 커밋 해시 포함).

## 실패에서 추가된 규칙

<!-- AI 실패 노트의 교훈을 여기에 한 줄씩 추가한다. 예: -->
<!-- - (2주차) GameplayEffect 스택 설정을 제안할 때 StackingType과 StackLimitCount를 함께 명시한다. -->

<!-- 아래 4줄은 0단계 1~2주차 Lyra CLAUDE.md에서 옮겨 왔다 (3주차) -->
- 엔진 코드 브레이크포인트는 함수 선언 줄이 아니라 본문의 첫 실행 줄을 제안한다 (런처 엔진은 최적화 빌드라 선언 줄에 안 걸림)
- 디버거 watch는 함수 호출보다 멤버 변수를 제안한다. 생성자에서는 GetWorld() 같은 런타임 정보가 없다. PIE 서버/클라 구분은 Outer 체인 끝의 패키지 이름(UEDPIE_0_ = 서버)으로 한다. UWorld 이름에는 PIE 접두어가 붙지 않는다 (World.cpp:4422). 로그에서는 GetDebugStringForWorld(GetWorld())를 쓴다
- `GetRemoteRole()` 값만 보고 "이 액터가 실제로 복제되고 있다"고 판단하지 않는다. `bReplicates`면 어디서 스폰되든 RemoteRole은 SimulatedProxy다 (`AActor::PostInitProperties`). 복제 여부는 NetMode · 스폰 위치(서버인지)와 함께 본다
- 엔진 API의 결과를 예측할 때는 엔진의 표준 호출 흐름(예: `APawn::PossessedBy`의 SetOwner → SetAutonomousProxy 순서)을 먼저 확인하고, 실험 순서가 그와 다르면 그 차이를 먼저 짚는다
