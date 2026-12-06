#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "GDSPlayerState.generated.h"

class UAbilitySystemComponent;
class UGDSAttributeSet;

/**
 * ASC를 소유하는 PlayerState (Owner = PlayerState, Avatar = Character).
 * 폰이 죽거나 교체돼도 PlayerState는 남으므로 어빌리티 · 어트리뷰트 · GE 상태가 유지된다.
 */
UCLASS()
class AGDSPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AGDSPlayerState();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~ End IAbilitySystemInterface

	UGDSAttributeSet* GetAttributeSet() const { return AttributeSet; }

private:
	UPROPERTY(VisibleAnywhere, Category = "GDS|AbilitySystem")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UGDSAttributeSet> AttributeSet;
};
