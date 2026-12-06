#include "Player/GDSPlayerState.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/GDSAttributeSet.h"

AGDSPlayerState::AGDSPlayerState()
{
	// 생성자: 서버 · 클라 모두 실행 (CDO 포함). 여기서는 구성만 하고 게임플레이 상태는 바꾸지 않는다.
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	// Mixed: 소유 클라(내 PS)에는 GE 전체, 다른 클라에는 최소 정보(태그 · Cue)만 복제한다 (AbilitySystemComponent.h:81-89).
	// 플레이어 ASC가 PlayerState에 있을 때의 표준 선택. Minimal은 Owned ASC에서 동작하지 않는다는 엔진 주석이 있다.
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Outer가 PS인 서브오브젝트이므로 ASC가 InitializeComponent에서 GetObjectsWithOuter(Owner)로 찾아 SpawnedAttributes에 등록한다
	// (AbilitySystemComponent_Abilities.cpp:95-104).
	AttributeSet = CreateDefaultSubobject<UGDSAttributeSet>(TEXT("AttributeSet"));

	// PlayerState 기본값은 1Hz (PlayerState.cpp:28). ASC 상태가 PS를 타고 복제되므로 그대로면 체력 반영이 늦다.
	SetNetUpdateFrequency(100.f);
}

UAbilitySystemComponent* AGDSPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}
