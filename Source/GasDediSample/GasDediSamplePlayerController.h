// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GasDediSamplePlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class UGDSPrimaryLayout;
class UGDSHUDWidget;

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings
 */
UCLASS(abstract)
class AGasDediSamplePlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	// --- 세션 4a: CommonUI HUD ---
public:
	/** 로컬 컨트롤러에만 있다. 데디 서버 · 남의 컨트롤러에서는 nullptr. */
	UGDSHUDWidget* GetHUDWidget() const { return HUDWidget; }

protected:
	/** 레이아웃을 만들고 Game 레이어에 HUD를 푸시한다. 실행 위치: 로컬 컨트롤러(소유 클라)만. */
	void CreateHUD();

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGDSPrimaryLayout> PrimaryLayoutClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGDSHUDWidget> HUDWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UGDSPrimaryLayout> PrimaryLayout;

	UPROPERTY(Transient)
	TObjectPtr<UGDSHUDWidget> HUDWidget;

};
