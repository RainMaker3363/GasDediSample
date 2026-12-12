// Copyright Epic Games, Inc. All Rights Reserved.


#include "GasDediSamplePlayerController.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "GasDediSample.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "UI/GDSHUDWidget.h"
#include "UI/GDSPrimaryLayout.h"
#include "GameFramework/PlayerState.h"

void AGasDediSamplePlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 세션 4a: UI는 로컬 컨트롤러에만. 데디 서버에도 이 PC의 BeginPlay가 불리지만 로컬이 아니라 건너뛴다.
	if (IsLocalPlayerController())
	{
		CreateHUD();
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogGasDediSample, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AGasDediSamplePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

void AGasDediSamplePlayerController::CreateHUD()
{
	if (PrimaryLayoutClass == nullptr || HUDWidgetClass == nullptr)
	{
		UE_LOG(LogGasDediSample, Warning, TEXT("[%s] CreateHUD skipped: PrimaryLayoutClass or HUDWidgetClass not set"), *GetDebugStringForWorld(GetWorld()));
		return;
	}

	PrimaryLayout = CreateWidget<UGDSPrimaryLayout>(this, PrimaryLayoutClass);
	if (PrimaryLayout == nullptr)
	{
		return;
	}
	PrimaryLayout->AddToPlayerScreen();

	HUDWidget = Cast<UGDSHUDWidget>(PrimaryLayout->PushWidgetToLayer(EGDSUILayer::Game, HUDWidgetClass));
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] CreateHUD %s Pawn=%s PlayerState=%s"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(), *GetNameSafe(HUDWidget), *GetNameSafe(GetPawn()), *GetNameSafe(PlayerState));

	// 순서 A: 내 캐릭터의 ASC 준비(InitAbilityActorInfo)가 HUD보다 먼저 끝난 경우 여기서 연결한다.
	// "준비됨" = ASC의 Avatar가 내 Pawn. PIE 데디 확인(12/13)에서는 이 시점에 PlayerState가 아직 없어 순서 B로 연결됐다.
	if (HUDWidget == nullptr)
	{
		return;
	}
	
	if (GetPawn() == nullptr)
	{
		return;
	}
	
	UAbilitySystemComponent* ASC = nullptr;
	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(GetPawn()))
	{
		ASC = ASI->GetAbilitySystemComponent();
	}
	
	if (ASC && ASC->GetAvatarActor() == GetPawn())
	{
		HUDWidget->InitWithAbilitySystem(ASC);
	}
}

bool AGasDediSamplePlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
