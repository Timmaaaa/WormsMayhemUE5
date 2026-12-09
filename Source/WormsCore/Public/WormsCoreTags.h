#pragma once

#include "NativeGameplayTags.h"

// Turn phase tags (statically initialized before CDO construction)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Turn_TurnStart)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Turn_Aim)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Turn_Retreat)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Turn_PostActionResolve)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Turn_TurnEnd)

// Status effect tags
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Status_Poison)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(Worms_Status_Fire)