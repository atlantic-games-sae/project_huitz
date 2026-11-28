// © 2026 Atlantic Games. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "BaseAttackComponent.h"
#include "BrawlerAttackComponent.generated.h"

class ABaseEnemy;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJECT_HUITZ_API UBrawlerAttackComponent : public UBaseAttackComponent {
	GENERATED_BODY()

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	void GiveNewWeapon(TSubclassOf<UMeleeWeapon> MeleeWeapon, bool bShouldEquipWeapon);

protected:
	virtual bool BeginAttack() override;
	
private:
	TArray<TObjectPtr<ABaseEnemy>> EnemiesAlreadyHitThisAttack;
	
	float AttackDurationTimer;
};
