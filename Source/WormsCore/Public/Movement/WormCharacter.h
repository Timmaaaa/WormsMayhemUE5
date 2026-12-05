#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WormCharacter.generated.h"

class UWormMovementComponent;
class UWormRopeComponent;

UCLASS()
class WORMSCORE_API AWormCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AWormCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team")
	int32 TeamIndex = 0;

	void EquipWeapon(AActor* WeaponActor);

protected:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UWormRopeComponent> RopeComponent;

private:
	float FallDamageMultiplier = 1.0f;
	float LastFallZ = 0.0f;
};