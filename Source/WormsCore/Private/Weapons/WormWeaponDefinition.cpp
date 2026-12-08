#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadRegistry.h"

void UWormWeaponDefinition::EnsureDefaultPayload(UWormPayloadRegistry& Registry)
{
	if (DefaultPayloadName.IsEmpty() || !OnDetonatePayloads.IsEmpty())
	{
		return;
	}

	FInstancedStruct Payload;
	if (Registry.BuildPayload(DefaultPayloadName, Payload))
	{
		OnDetonatePayloads.Add(Payload);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Waffendefinition '%s': Unbekannter Payload-Builder '%s' - uebersprungen"),
			*GetPathName(), *DefaultPayloadName);
	}
}