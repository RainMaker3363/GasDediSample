#pragma once

#include "NativeGameplayTags.h"

/**
 * 프로젝트 네이티브 GameplayTag.
 * C++에서 쓰는 태그는 문자열 대신 여기 선언한 변수로 참조한다 (오타가 컴파일 에러가 되도록).
 * 계층: Ability.* / State.* / Cooldown.* / InputTag.* (CLAUDE.md GAS 규칙)
 */
namespace GDSGameplayTags
{
	/** 기본 공격 어빌리티의 AssetTag. TryActivateAbilitiesByTag · 콘솔 AbilitySystem.Ability.Activate로 찾는 이름 */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Basic);
}
