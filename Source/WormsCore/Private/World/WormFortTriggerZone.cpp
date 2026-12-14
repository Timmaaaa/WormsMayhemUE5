#include "World/WormFortTriggerZone.h"
#include "World/WormFort.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameMode/WormOpenWorldGameMode.h"

AWormFortTriggerZone::AWormFortTriggerZone()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	
	TriggerBox->SetBoxExtent(FVector(500.0f, 500.0f, 200.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AWormFortTriggerZone::OnOverlapBegin);
}

void AWormFortTriggerZone::BeginPlay()
{
	Super::BeginPlay();
}

void AWormFortTriggerZone::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Nur auf Character-Overlap reagieren.
	if (OtherActor && OtherActor->IsA<ACharacter>())
	{
		// Prüfen ob zugehöriges Fort noch nicht erobert ist.
		if (AssociatedFort && !AssociatedFort->bIsCaptured)
		{
			UE_LOG(LogTemp, Log, TEXT("AWormFortTriggerZone: Spieler betritt Zone von Fort '%s'"), *(AssociatedFort->FortName));
			ShowMissionOverlay();
		}
	}
}

void AWormFortTriggerZone::ShowMissionOverlay()
{
	// TODO: Missions-Overlay-Widget spawnen (Fraktion, Gefahrenstufe, Belohnungen).
	UE_LOG(LogTemp, Log, TEXT("AWormFortTriggerZone: Missions-Overlay angezeigt."));
}

void AWormFortTriggerZone::StartSiegeBattle()
{
	// TODO: Nahtlosen Level-Wechsel ins taktische Kampf-Level.
	UE_LOG(LogTemp, Log, TEXT("AWormFortTriggerZone: Starte Belagerungs-Schlacht."));
}