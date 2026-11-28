// © 2026 Atlantic Games. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Libraries/DelegateLibrary.h"
#include "Player/Weapons.h"
#include "BaseAttackComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActiveWeaponChangedSignature, bool, bNewShouldDisplayAmmo);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class PROJECT_HUITZ_API UBaseAttackComponent : public UActorComponent {
	GENERATED_BODY()

public:
	UBaseAttackComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Attack Component")
	void EquipWeapon(int WeaponIndex);

	void OnPrimaryAttackInputDown();
	void OnPrimaryAttackInputReleased();
	
	void OnSecondaryAttackInputDown();
	void OnSecondaryAttackInputUp();

	void OnReloadInputDown();

	FOnIntValueChangedSignature OnCurrentAmmoChangedDelegate;
	FOnIntValueChangedSignature OnMaxAmmoChangedDelegate;
	FOnActiveWeaponChangedSignature OnActiveWeaponChangedDelegate;
	FOnFloatValueChangedSignature OnAttackCooldownUpdatedDelegate;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UWeapon* GetActiveWeapon() const { return ActiveWeapon; }
	
	TArray<TSubclassOf<UWeapon>> GetOwnedWeapons() const { return OwnedWeapons; }
	
	UFUNCTION(BlueprintCallable, Category="Attack Component")
	void GiveNewWeapon(TSubclassOf<UWeapon> NewWeapon, bool bShouldEquipWeapon);

protected:
	UPROPERTY(BlueprintReadOnly, Category="Attack Component")
	TObjectPtr<UWeapon> ActiveWeapon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Attack Component")
	TArray<TSubclassOf<UWeapon>> OwnedWeapons;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Attack Component")
	bool bDebugAttackTraces;

	UFUNCTION(BlueprintImplementableEvent, DisplayName="OnPrimaryAttackInputDown")
	void OnPrimaryAttackInputDown_Event();

	UFUNCTION(BlueprintImplementableEvent, DisplayName="OnPrimaryAttackInputReleased")
	void OnPrimaryAttackInputReleased_Event();

	virtual bool BeginAttack();

	virtual void BeginReload();

	UFUNCTION(BlueprintImplementableEvent)
	void OnBeginAttack();

	bool bIsPrimaryAttackInputHeld;
	bool bIsSecondaryAttackInputHeld;

	float ActiveCooldown = 0.0f;
	float bIsReloading = false;
};
