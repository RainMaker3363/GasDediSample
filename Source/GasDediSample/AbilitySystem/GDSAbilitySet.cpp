#include "AbilitySystem/GDSAbilitySet.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "GasDediSample.h"

void FGDSAbilitySet_GrantedHandles::AddAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle)
{
	if (Handle.IsValid())
	{
		AbilitySpecHandles.Add(Handle);
	}
}

void FGDSAbilitySet_GrantedHandles::AddEffectHandle(const FActiveGameplayEffectHandle& Handle)
{
	if (Handle.IsValid())
	{
		EffectHandles.Add(Handle);
	}
}

void FGDSAbilitySet_GrantedHandles::TakeFromAbilitySystem(UAbilitySystemComponent* ASC)
{
	check(ASC);

	// 회수도 부여와 마찬가지로 서버 권한. ClearAbility는 서버에서만 의미가 있다 (결과가 복제로 클라에 반영)
	if (!ASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	for (const FGameplayAbilitySpecHandle& Handle : AbilitySpecHandles)
	{
		ASC->ClearAbility(Handle);
	}

	for (const FActiveGameplayEffectHandle& Handle : EffectHandles)
	{
		ASC->RemoveActiveGameplayEffect(Handle);
	}

	AbilitySpecHandles.Reset();
	EffectHandles.Reset();
}

void UGDSAbilitySet::GiveToAbilitySystem(UAbilitySystemComponent* ASC, FGDSAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject) const
{
	check(ASC);

	// 서버만 부여한다. 클라가 GiveAbility를 부르면 엔진이 거부하고, 부여 목록은 서버 → 소유 클라로 복제된다
	if (!ASC->IsOwnerActorAuthoritative())
	{
		return;
	}

	for (int32 Index = 0; Index < GrantedAbilities.Num(); ++Index)
	{
		const FGDSAbilitySet_Ability& Entry = GrantedAbilities[Index];
		if (!IsValid(Entry.Ability))
		{
			UE_LOG(LogGasDediSample, Error, TEXT("%s: GrantedAbilities[%d] is empty"), *GetNameSafe(this), Index);
			continue;
		}

		// Spec = "이 ASC가 이 어빌리티를 이 레벨로 가지고 있다"는 기록. 인스턴스는 정책에 따라 나중에 만들어진다
		FGameplayAbilitySpec Spec(Entry.Ability, Entry.AbilityLevel, INDEX_NONE, SourceObject);

		// InputTag를 스펙의 동적 태그에 넣는다. 이 태그는 스펙과 함께 소유 클라로 복제되므로(GameplayAbilitySpec.h:247)
		// 클라의 입력 처리가 "이 태그를 가진 스펙"을 찾아 발동할 수 있다 (참고: Lyra LyraAbilitySet.cpp:118)
		if (Entry.InputTag.IsValid())
		{
			Spec.GetDynamicSpecSourceTags().AddTag(Entry.InputTag);
		}

		const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(Spec);

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddAbilitySpecHandle(Handle);
		}
	}

	for (int32 Index = 0; Index < GrantedEffects.Num(); ++Index)
	{
		const FGDSAbilitySet_Effect& Entry = GrantedEffects[Index];
		if (!IsValid(Entry.Effect))
		{
			UE_LOG(LogGasDediSample, Error, TEXT("%s: GrantedEffects[%d] is empty"), *GetNameSafe(this), Index);
			continue;
		}

		const UGameplayEffect* EffectCDO = Entry.Effect->GetDefaultObject<UGameplayEffect>();
		const FActiveGameplayEffectHandle Handle = ASC->ApplyGameplayEffectToSelf(EffectCDO, Entry.EffectLevel, ASC->MakeEffectContext());

		if (OutGrantedHandles)
		{
			OutGrantedHandles->AddEffectHandle(Handle);
		}
	}
}
