// © 2026 Atlantic Games. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseAttackComponent.h"
#include "Camera/CameraComponent.h"
#include "MarksmanAttackComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJECT_HUITZ_API UMarksmanAttackComponent : public UBaseAttackComponent {
	GENERATED_BODY()

public:
	UMarksmanAttackComponent();
	
	virtual void BeginPlay() override;
	
	void GiveNewWeapon(TSubclassOf<URangedWeapon> RangedWeapon, bool bShouldEquipWeapon);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
protected:
	virtual bool BeginAttack() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack Component|Aiming")
	float AimTransitionSpeed;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack Component|Aiming", DisplayName="Aim FOV Multiplier")
	float AimFOVMultiplier;
	
	float AimProgress;
	
	UPROPERTY()
	TObjectPtr<UCameraComponent> PlayerCamera;
	
private:
	float BaseFOV;
};
