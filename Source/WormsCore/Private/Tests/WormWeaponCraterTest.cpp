#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "StructUtils/InstancedStruct.h"
#include "Movement/WormCharacter.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormPayloadRegistry.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormWeaponDefinition.h"

#if !UE_BUILD_SHIPPING

namespace
{
	/** Vollfeste Platte: konstante Dichte -0.5; ein Krater kann sie lokal ueber 0 heben. */
	void InitializeSolidSlab(AWormVoxelWorld* VoxelWorld)
	{
		VoxelWorld->ChunkGridDimensions = FIntVector(2, 2, 1);
		VoxelWorld->InitializeWorld([](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
		{
			Chunk.InitializeFromDensityFunction([](const FVector& /*WorldPos*/)
			{
				return -0.5f;
			});
		});
	}

	FInstancedStruct MakeCraterPayload(float Radius)
	{
		FWormCraterPayload Crater;
		Crater.CraterRadius = Radius;
		Crater.FalloffSharpness = 1.0f;
		return FInstancedStruct::Make(Crater);
	}

	bool SampleDensity(AWormVoxelWorld* VoxelWorld, const FVector& WorldPos, float& OutDensity)
	{
		UWormVoxelChunkComponent* Chunk = VoxelWorld->GetChunkAtWorldPos(WorldPos);
		if (!Chunk)
		{
			return false;
		}

		int32 LX = 0, LY = 0, LZ = 0;
		if (!Chunk->WorldToLocalVoxel(WorldPos, LX, LY, LZ))
		{
			return false;
		}

		int32 MaterialId = 0;
		return Chunk->GetVoxelDensity(LX, LY, LZ, OutDensity, MaterialId);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormCraterPayloadTest,
	"Worms.Weapons.CraterPayload.Executes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormCraterPayloadTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}
	InitializeSolidSlab(VoxelWorld);

	AWormProjectileBase* Projectile = TestWorld->SpawnActor<AWormProjectileBase>();

	const FVector Impact(0.0f, 0.0f, 200.0f);
	FWormCraterPayload Crater;
	Crater.CraterRadius = 150.0f;
	Crater.FalloffSharpness = 1.0f;
	Crater.Execute(Impact, Projectile);

	float Density = 0.0f;
	TestTrue(TEXT("Dichte am Kraterzentrum samplebar"), SampleDensity(VoxelWorld, Impact, Density));
	TestTrue(TEXT("Kraterzentrum: leer (Dichte > 0)"), Density > 0.0f);

	const FVector Far(350.0f, 350.0f, 200.0f);
	TestTrue(TEXT("Dichte ausserhalb samplebar"), SampleDensity(VoxelWorld, Far, Density));
	TestTrue(TEXT("Ausserhalb des Kraters: weiterhin fest"), Density < 0.0f);

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProjectileDetonationTest,
	"Worms.Weapons.Projectile.Detonates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProjectileDetonationTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}
	InitializeSolidSlab(VoxelWorld);

	UWormWeaponDefinition* Definition = NewObject<UWormWeaponDefinition>(GetTransientPackage());
	if (!TestTrue(TEXT("Waffendefinition erzeugt"), Definition != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}
	UWormPayloadRegistry* Registry = NewObject<UWormPayloadRegistry>(GetTransientPackage());
	Registry->Initialize();
	FInstancedStruct CraterPayload;
	if (!TestTrue(TEXT("Payload-Registry baut Crater-Payload"), Registry->BuildPayload(TEXT("Crater"), CraterPayload)))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}
	Definition->OnDetonatePayloads.Add(CraterPayload);

	AWormProjectileBase* Projectile = TestWorld->SpawnActor<AWormProjectileBase>();
	Projectile->WeaponDefinition = Definition;
	Projectile->Detonate(FVector(0.0f, 0.0f, 200.0f));

	float Density = 0.0f;
	TestTrue(TEXT("Dichte am Detonationspunkt samplebar"),
		SampleDensity(VoxelWorld, FVector(0.0f, 0.0f, 200.0f), Density));
	TestTrue(TEXT("Payload der Waffendefinition hat Krater erzeugt"), Density > 0.0f);

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormCraterSplashDamageTest,
	"Worms.Weapons.CraterPayload.SplashDamageAndKnockback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormCraterSplashDamageTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}
	InitializeSolidSlab(VoxelWorld);

	const FVector Impact(0.0f, 0.0f, 200.0f);

	// Wurm nahe am Einschlag (100 cm < Splash-Radius 450): muss Schaden + Knockback erhalten.
	FActorSpawnParameters NearParams;
	NearParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWormCharacter* NearWorm = TestWorld->SpawnActor<AWormCharacter>(
		AWormCharacter::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(100.0f, 0.0f, 200.0f)),
		NearParams);
	if (!TestTrue(TEXT("Wurm nahe am Einschlag gespawnt"), NearWorm != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Wurm weit weg (1500 cm > Radius 450): darf unberuehrt bleiben.
	FActorSpawnParameters FarParams;
	FarParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWormCharacter* FarWorm = TestWorld->SpawnActor<AWormCharacter>(
		AWormCharacter::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(1500.0f, 0.0f, 200.0f)),
		FarParams);
	if (!TestTrue(TEXT("Wurm ausserhalb gespawnt"), FarWorm != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	AWormProjectileBase* Projectile = TestWorld->SpawnActor<AWormProjectileBase>();

	FWormCraterPayload Crater;
	Crater.CraterRadius = 150.0f;
	Crater.FalloffSharpness = 1.0f;
	Crater.Damage = 30.0f;
	Crater.Radius = 450.0f;
	Crater.KnockbackForce = 900.0f;
	Crater.Execute(Impact, Projectile);

	// Erwartung: Payload-Falloff (1 - 100/450) * Knockback-Falloff (1 - 100/2000) * 30
	// => ~22 Schaden; Health muss deutlich unter 100, aber deutlich ueber 0 liegen.
	TestTrue(TEXT("Wurm im Splash-Radius erleidet Schaden"), NearWorm->Health < 100.0f);
	TestTrue(TEXT("Schadenshohe plausibel (Falloff, kein Instant-Kill)"), NearWorm->Health > 50.0f);

	const FVector KnockbackVelocity = NearWorm->GetVelocity();
	TestTrue(TEXT("Wurm zurueckgestossen (Velocity gesetzt)"), KnockbackVelocity.SizeSquared() > KINDA_SMALL_NUMBER);
	TestTrue(TEXT("Knockback mit Aufwaertskomponente"), KnockbackVelocity.Z > 0.0f);

	TestEqual(TEXT("Wurm ausserhalb des Radius: Health unveraendert"), FarWorm->Health, 100.0f);
	TestTrue(TEXT("Wurm ausserhalb des Radius: keine Velocity"), FarWorm->GetVelocity().IsNearlyZero());

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING