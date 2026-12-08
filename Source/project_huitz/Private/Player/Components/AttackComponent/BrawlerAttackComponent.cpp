// © 2026 Atlantic Games. All rights reserved.

#include "Player/Components/AttackComponent/BrawlerAttackComponent.h"

#include "Camera/CameraComponent.h"
#include "Enemies/BaseEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Libraries/CollisionLibrary.h"

void UBrawlerAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) {
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (AttackDurationTimer <= 0.0f) return;
	
	AttackDurationTimer -= DeltaTime;
	
	if (UMeleeWeapon* AsMeleeWeapon = Cast<UMeleeWeapon>(ActiveWeapon)) {
		EDrawDebugTrace::Type DrawDebugTrace = bDebugAttackTraces ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None;
		
		UCameraComponent* Camera = GetOwner()->GetComponentByClass<UCameraComponent>();
		TArray<FHitResult> OutHits;
		bool bHit = UCollisionLibrary::ConeTraceMulti(
			this, Camera->GetComponentLocation(), Camera->GetComponentRotation(),
			AsMeleeWeapon->Range, AsMeleeWeapon->AttackConeHalfAngle,
			UEngineTypes::ConvertToTraceType(ECC_Pawn), false,
			{GetOwner()}, DrawDebugTrace, OutHits);

		if (!bHit) return;
		
		bool bShouldPlaySoundEffect = false;

		for (FHitResult& OutHit : OutHits) {
			if (ABaseEnemy* AsEnemy = Cast<ABaseEnemy>(OutHit.GetActor())) {
				if (EnemiesAlreadyHitThisAttack.Contains(AsEnemy)) continue;
				
				bShouldPlaySoundEffect = true;
				
				AsEnemy->TakeDamage(AsMeleeWeapon->DamagePerHit);
				EnemiesAlreadyHitThisAttack.AddUnique(AsEnemy);
			}
		}
		
		if (!bShouldPlaySoundEffect) return;
		
		UGameplayStatics::PlaySoundAtLocation(
			this, ActiveWeapon->GetAttackSound(),
			GetOwner()->GetActorLocation(), FRotator::ZeroRotator);
	}
}

void UBrawlerAttackComponent::GiveNewWeapon(TSubclassOf<UMeleeWeapon> MeleeWeapon, bool bShouldEquipWeapon) {
	Super::GiveNewWeapon(MeleeWeapon, bShouldEquipWeapon);
}

bool UBrawlerAttackComponent::BeginAttack() {
	if (!Super::BeginAttack()) return false;
	
	EnemiesAlreadyHitThisAttack.Reset();
	
	if (UMeleeWeapon* AsMeleeWeapon = Cast<UMeleeWeapon>(ActiveWeapon)) {
		AttackDurationTimer = AsMeleeWeapon->AttackHitDuration;
	}

	return true;
}
