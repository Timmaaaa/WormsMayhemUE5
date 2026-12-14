#include "Misc/AutomationTest.h"
#include "Weapons/WormPayloadEffect.h"
#include "Progression/WormPerkAsset.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsBalancingWeaponStats,
	"Worms.Balancing.WeaponStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsBalancingWeaponStats::RunTest(const FString& Parameters)
{
	// Test default payload values are within reasonable bounds.
	FWormKnockbackPayload KnockbackPayload;
	TestTrue("KnockbackForce >= 0", KnockbackPayload.KnockbackForce >= 0.0f);
	TestTrue("KnockbackForce <= 2000 (not absurdly high)", KnockbackPayload.KnockbackForce <= 2000.0f);
	TestTrue("Damage >= 0", KnockbackPayload.Damage >= 0.0f);
	TestTrue("Damage <= 100 (not one-shot)", KnockbackPayload.Damage <= 100.0f);
	TestTrue("Radius >= 0", KnockbackPayload.Radius >= 0.0f);
	TestTrue("Radius <= 2000 (reasonable explosion size)", KnockbackPayload.Radius <= 2000.0f);

	FWormCraterPayload CraterPayload;
	TestTrue("CraterRadius >= 0", CraterPayload.CraterRadius >= 0.0f);
	TestTrue("CraterRadius <= 1000 (not world-sized)", CraterPayload.CraterRadius <= 1000.0f);
	TestTrue("FalloffSharpness >= 0", CraterPayload.FalloffSharpness >= 0.0f);
	TestTrue("FalloffSharpness <= 10 (reasonable falloff)", CraterPayload.FalloffSharpness <= 10.0f);

	FWormClusterPayload ClusterPayload;
	TestTrue("ClusterCount >= 0", ClusterPayload.ClusterCount >= 0);
	TestTrue("ClusterCount <= 50 (not excessive)", ClusterPayload.ClusterCount <= 50);

	FWormStatusPayload StatusPayload;
	TestTrue("Duration >= 0", StatusPayload.Duration >= 0.0f);
	TestTrue("Duration <= 30 (not permanent)", StatusPayload.Duration <= 30.0f);
	TestTrue("TickDamage >= 0", StatusPayload.TickDamage >= 0.0f);
	TestTrue("TickDamage <= 50 (not instant death DoT)", StatusPayload.TickDamage <= 50.0f);
	TestTrue("Radius >= 0", StatusPayload.Radius >= 0.0f);
	TestTrue("Radius <= 2000 (reasonable status radius)", StatusPayload.Radius <= 2000.0f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsBalancingPerkStats,
	"Worms.Balancing.PerkStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsBalancingPerkStats::RunTest(const FString& Parameters)
{
	UWormPerkAsset* Perk = NewObject<UWormPerkAsset>();

	// Test perk cost bounds.
	TestTrue("UnlockCost >= 0", Perk->UnlockCost >= 0);
	TestTrue("UnlockCost <= 10000 (reasonable max)", Perk->UnlockCost <= 10000);
	TestTrue("RequiredRank >= 1", Perk->RequiredRank >= 1);
	TestTrue("RequiredRank <= 100 (reasonable max)", Perk->RequiredRank <= 100);

	// Test perk effect bounds (all should be 0.0-1.0 for multipliers).
	TestTrue("FallDamageReduction >= 0", Perk->FallDamageReduction >= 0.0f);
	TestTrue("FallDamageReduction <= 1.0", Perk->FallDamageReduction <= 1.0f);
	TestTrue("FireExplosionDamageBonus >= 0", Perk->FireExplosionDamageBonus >= 0.0f);
	TestTrue("FireExplosionDamageBonus <= 1.0", Perk->FireExplosionDamageBonus <= 1.0f);
	TestTrue("RopeRangeBonus >= 0", Perk->RopeRangeBonus >= 0.0f);
	TestTrue("RopeRangeBonus <= 1.0", Perk->RopeRangeBonus <= 1.0f);
	TestTrue("KnockbackReduction >= 0", Perk->KnockbackReduction >= 0.0f);
	TestTrue("KnockbackReduction <= 1.0", Perk->KnockbackReduction <= 1.0f);

	TestTrue("MaxHPBonus >= 0", Perk->MaxHPBonus >= 0);
	TestTrue("MaxHPBonus <= 500 (reasonable max)", Perk->MaxHPBonus <= 500);
	TestTrue("TrajectoryPreviewExtension >= 0", Perk->TrajectoryPreviewExtension >= 0.0f);
	TestTrue("TrajectoryPreviewExtension <= 1.0", Perk->TrajectoryPreviewExtension <= 1.0f);

	return true;
}

#endif // !UE_BUILD_SHIPPING