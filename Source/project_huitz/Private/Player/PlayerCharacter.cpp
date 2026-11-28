// © 2026 Atlantic Games. All rights reserved.

#include "Player/PlayerCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/Components/CustomMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Libraries/HelperFunctions.h"
#include "Player/Components/AttackComponent/BaseAttackComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Player/CustomPlayerController.h"
#include "Player/Components/PauseMenuComponent.h"

APlayerCharacter::APlayerCharacter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer.SetDefaultSubobjectClass<UCustomMovementComponent>(ACharacter::CharacterMovementComponentName)) {
	CharacterHeight = 190.0f;
	CapsuleRadiusProportionalToHeight = 0.15f;

	SlidingHeightPercentage = 0.35f;
	HeightTransitionSpeed = 750.0f;

	MaxHealth = 100.0f;

	CurrentMovementInput = FVector2D().ZeroVector;

	GetCapsuleComponent()->SetCapsuleHalfHeight(CharacterHeight / 2.0f);
	GetCapsuleComponent()->SetCapsuleRadius(CharacterHeight * CapsuleRadiusProportionalToHeight);

	MovementComponent = static_cast<UCustomMovementComponent*>(GetCharacterMovement());

	Camera = CreateDefaultSubobject<UCameraComponent>(FName(TEXT("Camera")));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() / 2.0));
	Camera->bUsePawnControlRotation = true;

	MyInteractionComponent = ObjectInitializer.CreateDefaultSubobject<UPlayerInteractionComponent>(this, FName(TEXT("InteractionComponent")));

	MyAttackComponent = ObjectInitializer.CreateDefaultSubobject<UBaseAttackComponent>(this, FName(TEXT("MyAttackComponent")));
	
	PlayerHUDWidgetClass = UPlayerHUD::StaticClass();
}

void APlayerCharacter::BeginPlay() {
	GetCapsuleComponent()->SetCapsuleHalfHeight(CharacterHeight / 2.0f);
	GetCapsuleComponent()->SetCapsuleRadius(CharacterHeight * CapsuleRadiusProportionalToHeight);

	Super::BeginPlay();

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), StaticClass(), FoundActors);
	FoundActors.Remove(this);
	for (int i = 0; i < FoundActors.Num(); i++) {
		APlayerCharacter* TargetActor = Cast<APlayerCharacter>(FoundActors[i]);
		TargetActor->GetCapsuleComponent()->MoveIgnoreActors.AddUnique(this);
	}
	GetCapsuleComponent()->MoveIgnoreActors = FoundActors;
	
	OnPlayerDiedDelegate.AddUniqueDynamic(UHelperFunctions::GetCustomGameInstance(this), &UCustomGameInstance::PlayerDiedInCombat);
	
	LastCheckpointLocation = GetActorLocation();
	LastCheckpointYaw = GetActorRotation().Yaw;
}

void APlayerCharacter::PossessedBy(AController* NewController) {
	Super::PossessedBy(NewController);

	APlayerController* PlayerController = Cast<APlayerController>(NewController);
	if (!IsValid(PlayerController)) return;
	
	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer)) {
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}
	
	ACustomPlayerController* CustomPlayerController = Cast<ACustomPlayerController>(PlayerController);
	if (!IsValid(CustomPlayerController)) return;
	
	CustomPlayerController->ClearDeathMessageWidget();
	
	UPlayerHUD* InstancedHUDWidget = CustomPlayerController->CreatePlayerHUDWidget(PlayerHUDWidgetClass);
	if (!IsValid(InstancedHUDWidget)) return;

	InstancedHUDWidget->OnCurrentHealthChanged(CurrentHealth);
	InstancedHUDWidget->OnMaxHealthChanged(MaxHealth);

	OnMaxHealthChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnMaxHealthChanged);
	OnCurrentHealthChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnCurrentHealthChanged);

	if (UCustomMovementComponent* CustomMovementComponent = Cast<UCustomMovementComponent>(GetMovementComponent())) {
		InstancedHUDWidget->OnCurrentStaminaChanged(CustomMovementComponent->CurrentStamina);
		InstancedHUDWidget->OnMaxStaminaChanged(CustomMovementComponent->TotalStaminaPoints);
	
		CustomMovementComponent->OnCurrentStaminaChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnCurrentStaminaChanged);
		CustomMovementComponent->OnMaxStaminaChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnMaxStaminaChanged);
	}

	if (UGun* AsGun = Cast<UGun>(MyAttackComponent->GetActiveWeapon())) {
		InstancedHUDWidget->OnMaxAmmoChanged(AsGun->AmmoPerClip);
		InstancedHUDWidget->OnCurrentAmmoChanged(AsGun->AmmoRemainingInClip);
		InstancedHUDWidget->OnActiveWeaponChanged(AsGun->AmmoPerClip > 1);
	} else {
		InstancedHUDWidget->OnActiveWeaponChanged(false);
	}

	MyAttackComponent->OnMaxAmmoChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnMaxAmmoChanged);
	MyAttackComponent->OnCurrentAmmoChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnCurrentAmmoChanged);
	MyAttackComponent->OnActiveWeaponChangedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnActiveWeaponChanged);
	MyAttackComponent->OnAttackCooldownUpdatedDelegate.AddUniqueDynamic(InstancedHUDWidget, &UPlayerHUD::OnAttackCooldownUpdated);
}

void APlayerCharacter::Move(const FInputActionValue& Value) {
	CurrentMovementInput = Value.Get<FVector2D>();

	if (!IsValid(Controller)) return;

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation(0, Rotation.Yaw, 0);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);\

	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, CurrentMovementInput.Y, false);
	AddMovementInput(RightDirection, CurrentMovementInput.X, false);
}

void APlayerCharacter::Look(const FInputActionValue& Value) {
	FVector2D LookVector = Value.Get<FVector2D>();

	AddControllerYawInput(LookVector.X);
	AddControllerPitchInput(LookVector.Y);
}

void APlayerCharacter::Jump() {
	EMovementState AllowedStates[] = {EMovementState::None, EMovementState::Walking, EMovementState::Sliding, EMovementState::Dashing};
	bool bCanJump = false;

	EMovementState MovementState = MovementComponent->GetMovementState();

	for (int i = 0; i < sizeof(AllowedStates); i++) {
		if (MovementState == AllowedStates[i]) bCanJump = true;
	}

	if (bCanJump) {
		Super::Jump();
		MovementComponent->SetMovementState(EMovementState::Falling);
	} else if (MovementState == EMovementState::Falling) {
		if (!MovementComponent->TryWallJump(GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), GetCapsuleComponent()->GetScaledCapsuleRadius()) && JumpCurrentCount < JumpMaxCount) {
			Super::Jump();
			MovementComponent->SetMovementState(EMovementState::Falling);
		}
	}
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) {
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &APlayerCharacter::ClearMovementInput);

		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);

		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::StopJumping);

		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &APlayerCharacter::Dash);

		EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Started, this, &APlayerCharacter::priv_Crouch);
		EnhancedInputComponent->BindAction(SlideAction, ETriggerEvent::Completed, this, &APlayerCharacter::priv_UnCrouch);

		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, MyInteractionComponent, &UPlayerInteractionComponent::OnInteractInputDown);

		EnhancedInputComponent->BindAction(PrimaryAttackAction, ETriggerEvent::Started, MyAttackComponent, &UBaseAttackComponent::OnPrimaryAttackInputDown);
		EnhancedInputComponent->BindAction(PrimaryAttackAction, ETriggerEvent::Completed, MyAttackComponent, &UBaseAttackComponent::OnPrimaryAttackInputReleased);

		EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, MyAttackComponent, &UBaseAttackComponent::OnReloadInputDown);

		EnhancedInputComponent->BindAction(PauseGameAction, ETriggerEvent::Started, GetCustomPlayerController()->PauseMenuComponent, &UPauseMenuComponent::PauseGame);
		
		EnhancedInputComponent->BindAction(SecondaryAttackAction, ETriggerEvent::Started, MyAttackComponent, &UBaseAttackComponent::OnSecondaryAttackInputDown);
		EnhancedInputComponent->BindAction(SecondaryAttackAction, ETriggerEvent::Completed, MyAttackComponent, &UBaseAttackComponent::OnSecondaryAttackInputUp);
	}
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime) {
	AdjustHeight(DeltaTime);

	Super::Tick(DeltaTime);
}

void APlayerCharacter::AdjustHeight(float DeltaTime) {
	EMovementState MovementState = MovementComponent->GetMovementState();
	if (MovementState != EMovementState::Sliding && !HasRoomToStand(HeightTransitionSpeed * DeltaTime)) return;
	float TargetHeight = CharacterHeight;
	if (MovementState == EMovementState::Sliding) TargetHeight *= SlidingHeightPercentage;
	GetCapsuleComponent()->SetCapsuleHalfHeight(UHelperFunctions::FloatMoveTowards(GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), TargetHeight / 2.0f, (HeightTransitionSpeed / 2.0f) * DeltaTime));
}

bool APlayerCharacter::HasRoomToStand(float IntendedHeightDelta) const {
	FVector Start = GetActorLocation() + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FVector End = Start + FVector(0, 0, IntendedHeightDelta);
	FHitResult OutHit;
	bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		this, Start, End, GetCapsuleComponent()->GetScaledCapsuleRadius(),
		UEngineTypes::ConvertToTraceType(ECC_Visibility),
		false, {}, EDrawDebugTrace::None, OutHit, true);
	return !bHit;
}

ACustomPlayerController* APlayerCharacter::GetCustomPlayerController() const {
	return static_cast<ACustomPlayerController*>(GetLocalViewingPlayerController());
}

void APlayerCharacter::Crouch(bool bClientSimulation) {
	MovementComponent->SetDesiredSlideState(true);
}

void APlayerCharacter::UnCrouch(bool bClientSimulation) {
	MovementComponent->SetDesiredSlideState(false);
}

void APlayerCharacter::Dash() {
	MovementComponent->Dash(CurrentMovementInput);
}

void APlayerCharacter::OnDeath() {
	if (UHelperFunctions::GetCustomGameplayGameMode(this)->bIsInCombat) {
		bIsDead = true;
		GetCustomPlayerController()->CreateDeathMessageWidget(DeathMessageWidgetClass);
		OnPlayerDiedDelegate.Broadcast();
		Destroy();
	} else {
		RespawnAtLastCheckpoint();
	}
}

void APlayerCharacter::RespawnAtLastCheckpoint() {
	GetCustomPlayerController()->ClearDeathMessageWidget();
	
	CurrentHealth = MaxHealth;
	OnCurrentHealthChangedDelegate.Broadcast(CurrentHealth);
	bIsDead = false;
	
	GetMovementComponent()->Velocity = FVector(0,0,0);
	SetActorLocation(LastCheckpointLocation);
	GetCustomPlayerController()->SetControlRotation(FRotator(0, LastCheckpointYaw, 0));
}

void APlayerCharacter::RegisterCheckpoint(const FVector& CheckpointLocation, const float CheckpointYaw) {
	LastCheckpointLocation = CheckpointLocation + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	LastCheckpointYaw = CheckpointYaw;
	
	UHelperFunctions::GetCustomGameInstance(this)->SaveGameToActiveSlot();
}

void APlayerCharacter::LoadPlayerSaveData(const FCharacterSaveData& SaveData) {
	CurrentHealth = SaveData.CurrentHealth;
	SetActorTransform(SaveData.Transform);
	LastCheckpointLocation = SaveData.Transform.GetLocation();
	LastCheckpointYaw = FRotator(SaveData.Transform.GetRotation()).Yaw;
	
	for (TSubclassOf Weapon : SaveData.UnlockedWeapons) {
		MyAttackComponent->GiveNewWeapon(Weapon, false);
	}
}
