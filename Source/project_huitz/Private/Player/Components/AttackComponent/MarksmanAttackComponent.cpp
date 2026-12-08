// © 2026 Atlantic Games. All rights reserved.

#include "Player/Components/AttackComponent/MarksmanAttackComponent.h"

#include "Libraries/HelperFunctions.h"
#include "Enemies/BaseEnemy.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/PlayerCharacter.h"

UMarksmanAttackComponent::UMarksmanAttackComponent() {
	AimTransitionSpeed = 2.0f;
	AimFOVMultiplier = 0.75f;
}

void UMarksmanAttackComponent::BeginPlay() {
	Super::BeginPlay();
	
	PlayerCamera = GetOwner()->GetComponentByClass<UCameraComponent>();
	BaseFOV = PlayerCamera->FieldOfView;
}

void UMarksmanAttackComponent::GiveNewWeapon(TSubclassOf<URangedWeapon> RangedWeapon, bool bShouldEquipWeapon) {
	Super::GiveNewWeapon(RangedWeapon, bShouldEquipWeapon);
}

void UMarksmanAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) {
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (UGun* AsGun = Cast<UGun>(ActiveWeapon); ActiveCooldown <= 0.0f) {
		if (bIsReloading) {
			AsGun->AmmoRemainingInClip = AsGun->AmmoPerClip;
			OnCurrentAmmoChangedDelegate.Broadcast(AsGun->AmmoRemainingInClip);
			bIsReloading = false;
		}

		if (AsGun->bIsAutomatic && bIsPrimaryAttackInputHeld) BeginAttack();
	}
	
	if (bIsSecondaryAttackInputHeld && AimProgress < 1.0f) {
		AimProgress = UHelperFunctions::FloatMoveTowards(AimProgress, 1.0f, AimTransitionSpeed * DeltaTime);
	} else if (!bIsSecondaryAttackInputHeld && AimProgress > 0.0f) {
		AimProgress = UHelperFunctions::FloatMoveTowards(AimProgress, 0.0f, AimTransitionSpeed * DeltaTime);
	} else return;
	
	PlayerCamera->SetFieldOfView(FMath::Lerp(BaseFOV, BaseFOV * AimFOVMultiplier, AimProgress));
}

bool UMarksmanAttackComponent::BeginAttack() {
	if (!Super::BeginAttack()) return false;
	
	UGameplayStatics::PlaySoundAtLocation(
		this, ActiveWeapon->GetAttackSound(),
		GetOwner()->GetActorLocation(), FRotator::ZeroRotator);
	
	EDrawDebugTrace::Type DrawDebugTrace = bDebugAttackTraces ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;

	if (UGun* AsGun = Cast<UGun>(ActiveWeapon)) {
		UCameraComponent* Camera = GetOwner()->GetComponentByClass<UCameraComponent>();
		FVector TraceEnd = Camera->GetComponentLocation() + Camera->GetForwardVector() * ActiveWeapon->Range;
		FHitResult OutHit;
		bool bHit = UKismetSystemLibrary::SphereTraceSingle(
			this, Camera->GetComponentLocation(), TraceEnd, AsGun->ProjectileRadius,
			UEngineTypes::ConvertToTraceType(ECC_Pawn), false,
			{}, DrawDebugTrace, OutHit, true);

		AsGun->AmmoRemainingInClip--;
		OnCurrentAmmoChangedDelegate.Broadcast(AsGun->AmmoRemainingInClip);

		if (AsGun->AmmoRemainingInClip == 0) BeginReload();

		if (!bHit) return true;

		if (ABaseEnemy* HitEnemy = Cast<ABaseEnemy>(OutHit.GetActor())) {
			float DamageToDeal = ActiveWeapon->DamagePerHit;
			if (AsGun->bHasDamageFalloff) {
				if (OutHit.Distance > AsGun->DamageFalloffInitialThreshold) {
					if (OutHit.Distance >= AsGun->DamageFalloffCompleteThreshold) {
						DamageToDeal *= AsGun->DamageFalloffMultiplier;
					} else {
						float DamageFalloffAlpha = UHelperFunctions::GetAlphaInRange(OutHit.Distance, AsGun->DamageFalloffInitialThreshold, AsGun->DamageFalloffCompleteThreshold);
						float LerpedFalloffMultiplier = FMath::Lerp(1.0f, AsGun->DamageFalloffMultiplier, DamageFalloffAlpha);
						DamageToDeal *= LerpedFalloffMultiplier;
					}
				}
			}

			HitEnemy->TakeDamage(DamageToDeal);
		}
	}

	return true;
}
