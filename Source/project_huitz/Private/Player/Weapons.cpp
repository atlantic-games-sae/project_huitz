// © 2026 Atlantic Games. All rights reserved.

#include "Player/Weapons.h"

UWeapon::UWeapon() {
	PrettyName = "Placeholder Weapon Name";
	DamagePerHit = 25.0f;
	Range = 25000.0f; // 250m
	AttackCooldown = 1.0f; // 1 second
}

USoundBase* UWeapon::GetAttackSound() {
	if (AttackSounds.Num() == 0) return nullptr;
	
	if (AttackSounds.Num() == 1) return AttackSounds[0];
	
	int SoundIndex = FMath::RandRange(0, AttackSounds.Num() - 1);
	return AttackSounds[SoundIndex];
}

UMeleeWeapon::UMeleeWeapon() {
	AttackConeHalfAngle = 30.0f; // 30 degrees
	AttackHitDuration = 0.05f; // 50ms
}

URangedWeapon::URangedWeapon() {
	bHasDamageFalloff = true;
	DamageFalloffInitialThreshold = 5000.0f; // 50m
	DamageFalloffCompleteThreshold = 15000.0f; // 150m
	DamageFalloffMultiplier = 0.5f;
	ProjectileRadius = 2.5f; // 2.5cm
}

UGun::UGun() {
	AmmoPerClip = 12;
	bIsAutomatic = false;
	TimeTakenToReload = 1.0f;
}
