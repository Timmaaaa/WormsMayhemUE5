#include "Weapons/WormWeaponToolBase.h"

AWormWeaponToolBase::AWormWeaponToolBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool AWormWeaponToolBase::IsSimulationSettled_Implementation() const
{
	return true; // Weapon tool itself doesn't block simulation
}