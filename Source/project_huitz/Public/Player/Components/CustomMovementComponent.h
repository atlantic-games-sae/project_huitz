// © 2026 Atlantic Games. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Libraries/DelegateLibrary.h"
#include "CustomMovementComponent.generated.h"

UENUM(BlueprintType)
enum class EMovementState : uint8 {
	/** Standing on a surface with no velocity. */
	None,

	/** Walking on a surface. */
	Walking,

	/** Sliding along a surface. */
	Sliding,

	/** Falling under the effects of gravity, such as after walking off the edge of a surface, or after jumping. */
	Falling,

	/** Falling extra fast by holding the 'slide' input whilst in the air. */
	Slamming,

	/** Actively dashing in a horizontal direction. */
	Dashing
};

UCLASS(Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UCustomMovementComponent : public UCharacterMovementComponent {
	GENERATED_BODY()

	UCustomMovementComponent(const FObjectInitializer& ObjectInitializer);

public:
	virtual void BeginPlay() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecond"))
	float WalkingSpeed;
	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float WalkingAcceleration;

	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float AirControlAcceleration;

	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0));
	float DefaultGravityScale;
	
	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecond"));
	float MaxHorizontalVelocity;
	
	UPROPERTY(Category="Custom Movement|General", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="Seconds"));
	float CoyoteJumpTimeSeconds;
	
	UPROPERTY(Category="Custom Movement|Stamina", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0))
	int TotalStaminaPoints;
	UPROPERTY(Category="Custom Movement|Stamina", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0))
	float StaminaRegenPerSecond;
	UPROPERTY(Category="Custom Movement|Stamina", BlueprintReadOnly)
	float CurrentStamina;

	UPROPERTY(Category="Custom Movement|Sliding", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecond"))
	float SlideBoost;
	UPROPERTY(Category="Custom Movement|Sliding", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float SlidingDeceleration;
	UPROPERTY(Category="Custom Movement|Sliding", EditAnywhere, BlueprintReadOnly)
	bool bSlideBoostChangesDirection;

	UPROPERTY(Category="Custom Movement|Dashing", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, ClampMax=1, UIMax=1, Units="Seconds"))
	float DashDuration;
	UPROPERTY(Category="Custom Movement|Dashing", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecond"))
	float DashBoostVelocity;
	UPROPERTY(Category="Custom Movement|Dashing", EditAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<USoundBase>> DashSounds;

	UPROPERTY(Category="Custom Movement|Deceleration", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float BrakingDeceleration;
	UPROPERTY(Category="Custom Movement|Deceleration", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float MinAirDeceleration;
	UPROPERTY(Category="Custom Movement|Deceleration", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float MaxAirDeceleration;
	UPROPERTY(Category="Custom Movement|Deceleration", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float MinGroundDeceleration;
	UPROPERTY(Category="Custom Movement|Deceleration", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecondSquared"))
	float MaxGroundDeceleration;

	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="Centimeters"))
	float WallJumpAllowedRange;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="CentimetersPerSecond"))
	float WallJumpHorizontalKickStrength;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, ClampMax=1, UIMax=1))
	float WallJumpPercentageJumpHeight;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, ClampMax=1, UIMax=1))
	float WallJumpKeepPreviousVelocityPercentage;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0))
	float WallJumpHorizontalSpeedBoostMultiplier;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, Units="Seconds"))
	float WallJumpReducedAirControlTime;
	UPROPERTY(Category="Custom Movement|Wall Jumping", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=0, UIMin=0, ClampMax=1, UIMax=1))
	float WallJumpReducedAirControlPercentage;

	UPROPERTY(Category="Custom Movement|Ground Slam", EditAnywhere, BlueprintReadOnly, meta=(ClampMin=1, UIMin=1))
	float GroundSlamGravityMultiplier;

	UFUNCTION(BlueprintPure, Category="Custom Movement")
	EMovementState GetMovementState() const;

	UFUNCTION(BlueprintPure, Category="Custom Movement")
	FVector2D GetHorizontalVelocity() const;

	UFUNCTION(NetMulticast, Reliable)
	void SetMovementState(EMovementState NewState);

	virtual void SetDesiredSlideState(bool value);

	virtual bool TryWallJump(float CapsuleHalfHeight, float CapsuleRadius);

	virtual void Dash(FVector2D InputDirection);
	
	FOnFloatValueChangedSignature OnCurrentStaminaChangedDelegate;
	FOnIntValueChangedSignature OnMaxStaminaChangedDelegate;
	
	bool PerformCoyoteJump();

protected:
	virtual void PerformMovement(float DeltaTime) override;

	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Custom Movement|Deceleration")
	bool EnableAirDeceleration;

	UPROPERTY(Replicated)
	bool HasSlideBoosted;

	UPROPERTY(Replicated)
	EMovementState CustomMovementState;

	void PerformDash(FVector2D InputDirection);

	UFUNCTION(Server, Reliable)
	void SetVelocity_Server(FVector NewVelocity);

	void SetVelocity_Server_Implementation(FVector NewVelocity) {
		Velocity = NewVelocity;
	}

	UPROPERTY(Replicated)
	FVector2D ActiveDashDirection;

private:
	UFUNCTION(Server, Reliable)
	void PerformDash_Server(FVector2D InputDirection);

	void PerformDash_Server_Implementation(FVector2D InputDirection) {
		PerformDash(InputDirection);
	}

	UFUNCTION(Server, Reliable)
	void SetDesiredSlideState_Server(bool value);

	void SetDesiredSlideState_Server_Implementation(bool value) {
		SetDesiredSlideState(value);
	}

	UFUNCTION(Server, Reliable)
	void SetMovementState_Server(EMovementState NewState);

	void SetMovementState_Server_Implementation(EMovementState NewState) {
		SetMovementState(NewState);
	}

	void UpdateMaxWalkSpeed(float DeltaTime);

	void UpdateSlidingVelocity(float DeltaTime);

	UPROPERTY(ReplicatedUsing=OnRep_DesiredSlideState)
	bool DesiredSlideState;

	UFUNCTION()
	void OnRep_DesiredSlideState() {
		OnDesiredSlideStateChanged();
	}

	void OnDesiredSlideStateChanged();

	UPROPERTY(Replicated)
	float DesiredMaxWalkSpeed;

	UPROPERTY(Replicated)
	FVector2D SlideDirection;

	float SlideVelocity;

	float ActiveDashTimer;
	float ActiveWallJumpReducedAirControlTimer;
	
	float CoyoteJumpTimer;
};
