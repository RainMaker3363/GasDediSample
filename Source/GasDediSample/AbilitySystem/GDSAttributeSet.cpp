#include "AbilitySystem/GDSAttributeSet.h"

#include "Net/UnrealNetwork.h"

UGDSAttributeSet::UGDSAttributeSet()
{
	// 초기값. 게임플레이 중 변경이 아니라 생성 시점 기본값이라 Init으로 직접 넣는다 (서버 · 클라 모두 같은 CDO 값).
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitMana(50.f);
	InitMaxMana(50.f);
}

void UGDSAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// COND_None: 체력 바는 남의 캐릭터에도 보여야 하므로 모든 연결에 복제.
	// REPNOTIFY_Always: Lyra와 동일 (LyraHealthSet.cpp:34). 엔진 문서에 근거 주석은 없다.
	// 이유(추측): 클라가 예측으로 로컬 값을 바꾼 뒤 서버 값이 직전 복제 값과 같으면 기본(OnChanged)으로는 OnRep이 안 와서 되돌리지 못한다. 세션 3 예측 실습에서 확인.
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
}

// OnRep: 클라이언트 전용 (서버에서는 불리지 않는다).
// 복제된 값을 ASC의 Base 값으로 반영하고, 어트리뷰트 변경 델리게이트를 발생시킨다.
void UGDSAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, Health, OldValue);
}

void UGDSAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, MaxHealth, OldValue);
}

void UGDSAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, Mana, OldValue);
}

void UGDSAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, MaxMana, OldValue);
}
