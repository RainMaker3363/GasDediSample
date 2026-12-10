#pragma once

#include "NativeGameplayTags.h"

/**
 * 프로젝트 네이티브 GameplayTag.
 * C++에서 쓰는 태그는 문자열 대신 여기 선언한 변수로 참조한다 (오타가 컴파일 에러가 되도록).
 * 계층: Ability.* / State.* / Cooldown.* / InputTag.* (CLAUDE.md GAS 규칙)
 */
namespace GDSGameplayTags
{
	// Ability.*: 어빌리티의 AssetTag. TryActivateAbilitiesByTag · 콘솔 AbilitySystem.Ability.Activate로 찾는 이름
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Basic);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Attack_Slam);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Buff_BattleCry);

	// State.*: 지속 상태. Duration GE가 붙였다가 끝나면 뗀다 (HUD 버프 아이콘 · 조건 판정용)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Buff_BattleCry);

	// Cooldown.*: 쿨다운 GE가 ASC에 붙이는 태그. 이 태그가 ASC에 있는 동안 CheckCooldown이 실패한다
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Attack_Slam);

	// InputTag.*: InputConfig(입력 액션 ↔ 태그)와 AbilitySet(태그 ↔ 어빌리티)을 잇는 열쇠
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Attack_Basic);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Attack_Slam);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(InputTag_Buff_BattleCry);
}
