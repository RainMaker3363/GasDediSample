#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "GDSInputConfig.generated.h"

class UInputAction;

/** 입력 액션 하나와 그 액션이 뜻하는 InputTag */
USTRUCT(BlueprintType)
struct FGDSInputAction
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<const UInputAction> InputAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (Categories = "InputTag"))
	FGameplayTag InputTag;
};

/**
 * 어빌리티 입력 목록 데이터 에셋 (참고: Lyra ULyraInputConfig의 AbilityInputActions만 남긴 단순화 버전).
 * 키 → 입력 액션은 IMC가, 입력 액션 → InputTag는 이 에셋이, InputTag → 어빌리티는 AbilitySet이 정한다.
 * 그래서 캐릭터 코드는 특정 어빌리티를 몰라도 된다.
 */
UCLASS(BlueprintType, Const)
class UGDSInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (TitleProperty = "InputAction"))
	TArray<FGDSInputAction> AbilityInputActions;
};
