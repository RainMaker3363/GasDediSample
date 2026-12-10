#include "AbilitySystem/GDSGameplayTags.h"

namespace GDSGameplayTags
{
	// 네이티브 태그는 모듈 로드 시 GameplayTagsManager에 등록된다. 에디터 Project Settings > GameplayTags에도 보인다.
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Basic, "Ability.Attack.Basic", "Basic melee attack");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Slam, "Ability.Attack.Slam", "Heavy melee attack with cooldown");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Buff_BattleCry, "Ability.Buff.BattleCry", "Self buff: raises AttackPower for a duration");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Buff_BattleCry, "State.Buff.BattleCry", "Granted while the Battle Cry buff is active");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Attack_Slam, "Cooldown.Attack.Slam", "Granted by the Slam cooldown GE");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Attack_Basic, "InputTag.Attack.Basic", "Input for basic attack");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Attack_Slam, "InputTag.Attack.Slam", "Input for slam");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Buff_BattleCry, "InputTag.Buff.BattleCry", "Input for battle cry");
}
