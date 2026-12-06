// Copyright Epic Games, Inc. All Rights Reserved.

#include "GasDediSampleGameMode.h"

#include "Player/GDSPlayerState.h"

AGasDediSampleGameMode::AGasDediSampleGameMode()
{
	// GameMode는 서버에만 존재한다. 서버가 이 클래스로 PS를 스폰하면 클라에는 복제로 같은 클래스가 생긴다.
	// BP_ThirdPersonGameMode의 부모(TP_ThirdPersonGameMode)는 DefaultEngine.ini:79 리다이렉트로 이 클래스를 가리킨다.
	PlayerStateClass = AGDSPlayerState::StaticClass();
}
