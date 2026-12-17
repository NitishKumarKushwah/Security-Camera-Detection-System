// Copyright Epic Games, Inc. All Rights Reserved.

#include "EchoProtocolCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "EchoProtocol.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "EchoInteractable.h"
#include "EchoStealthHudWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"



AEchoProtocolCharacter::AEchoProtocolCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 250.f;
	GetCharacterMovement()->bCanWalkOffLedgesWhenCrouching = true;
	
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)

	
}
void AEchoProtocolCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Set up Enhanced Input.
	APlayerController* PC =
		Cast<APlayerController>(GetController());

	if (PC)
	{
		ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();

		if (LocalPlayer)
		{
			UEnhancedInputLocalPlayerSubsystem* Subsystem =
				LocalPlayer->GetSubsystem<
				UEnhancedInputLocalPlayerSubsystem>();

			if (Subsystem && DefaultMappingContext)
			{
				Subsystem->AddMappingContext(
					DefaultMappingContext, 0);

				UE_LOG(
					LogTemp,
					Warning,
					TEXT("EchoProtocol: Default mapping context added.")
				);
			}
		}
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("ECHO PROTOCOL: Player initialized!")
	);

	// Create the interaction prompt.
	APlayerController* PromptPC =
		GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

	if (PromptPC && InteractionPromptClass)
	{
		InteractionPrompt = CreateWidget<UUserWidget>(
			PromptPC,
			InteractionPromptClass
		);

		if (InteractionPrompt)
		{
			InteractionPrompt->AddToViewport();

			InteractionPrompt->SetVisibility(
				ESlateVisibility::Hidden
			);

			if (InteractionPrompt->WidgetTree)
			{
				InteractionPromptText = InteractionPrompt->WidgetTree->FindWidget<UTextBlock>(TEXT("InteractionText"));
			}
		}
	}

	if (PromptPC && StealthHudClass)
	{
		StealthHud = CreateWidget<UEchoStealthHudWidget>(PromptPC, StealthHudClass);
		if (StealthHud)
		{
			StealthHud->AddToViewport(0);
		}
	}
}

void AEchoProtocolCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AEchoProtocolCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AEchoProtocolCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AEchoProtocolCharacter::Look);

		//Sprint: start when Shift is pressed.
		EnhancedInputComponent->BindAction(
			SprintAction,
			ETriggerEvent::Started,
			this,
			&AEchoProtocolCharacter::StartSprinting
		);

		//Sprint: stop when Shift is released.
		EnhancedInputComponent->BindAction(
			SprintAction,
			ETriggerEvent::Completed,
			this,
			&AEchoProtocolCharacter::StopSprinting
		);

		//Sprint: also stop if the input is canceled.
		EnhancedInputComponent->BindAction(
			SprintAction,
			ETriggerEvent::Canceled,
			this,
			&AEchoProtocolCharacter::StopSprinting
		);

		//Crouch: toggle on a fresh key press.
		EnhancedInputComponent->BindAction(
			CrouchAction,
			ETriggerEvent::Started,
			this,
			&AEchoProtocolCharacter::ToggleCrouch
		);
		EnhancedInputComponent->BindAction(
			InteractAction,
			ETriggerEvent::Started,
			this,
			&AEchoProtocolCharacter::Interact
		);
	}
	else
	{
		UE_LOG(LogEchoProtocol, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AEchoProtocolCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();


	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AEchoProtocolCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}
void AEchoProtocolCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateInteractionPrompt();
}

void AEchoProtocolCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AEchoProtocolCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AEchoProtocolCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AEchoProtocolCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AEchoProtocolCharacter::StartSprinting()
{
	if (GetCharacterMovement() && !bIsCrouched)
	{
		bIsSprinting = true;
		GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	}
}

void AEchoProtocolCharacter::StopSprinting()
{
	bIsSprinting = false;
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}
}


void AEchoProtocolCharacter::ToggleCrouch()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();

	if (!Movement)
	{
		return;
	}

	if (bIsCrouched || Movement->bWantsToCrouch)
	{
		UnCrouch();
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(101, 2.0f, FColor::Cyan, TEXT("[CROUCH] STAND UP (Off)"));
		}
		UE_LOG(LogTemp, Warning, TEXT("EchoProtocol: UnCrouched! CapsuleHalfHeight=%.1f"),
			GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 0.f);
	}
	else
	{
		StopSprinting();
		Crouch();
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(101, 2.0f, FColor::Yellow, TEXT("[CROUCH] CROUCHING (On)"));
		}
		UE_LOG(LogTemp, Warning, TEXT("EchoProtocol: Crouched! CapsuleHalfHeight=%.1f"),
			GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 0.f);
	}
}

void AEchoProtocolCharacter::SetIsHacking(bool bNewIsHacking)
{
	bIsHacking = bNewIsHacking;
	if (bIsHacking && InteractionPrompt)
	{
		InteractionPrompt->SetVisibility(ESlateVisibility::Hidden);
	}
	if (StealthHud)
	{
		StealthHud->SetVisibility(bIsHacking ? ESlateVisibility::Hidden : ESlateVisibility::SelfHitTestInvisible);
	}
}

AActor* AEchoProtocolCharacter::FindInteractableActorInSight() const
{
	if (!FollowCamera || !GetWorld())
	{
		return nullptr;
	}

	const FVector Start = FollowCamera->GetComponentLocation();
	const FVector End = Start + FollowCamera->GetForwardVector() * InteractionTraceDistance;

	FHitResult Hit;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		QueryParams
	);

	AActor* HitActor = bHit ? Hit.GetActor() : nullptr;
	if (HitActor && HitActor->GetClass()->ImplementsInterface(UEchoInteractable::StaticClass()))
	{
		return HitActor;
	}

	return nullptr;
}

void AEchoProtocolCharacter::Interact()
{
	if (bIsHacking)
	{
		return;
	}

	if (AActor* Interactable = FindInteractableActorInSight())
	{
		IEchoInteractable::Execute_Interact(Interactable, this);
	}
}

void AEchoProtocolCharacter::UpdateInteractionPrompt()
{
	if (!InteractionPrompt)
	{
		return;
	}

	if (bIsHacking)
	{
		InteractionPrompt->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	AActor* Interactable = FindInteractableActorInSight();
	if (Interactable)
	{
		if (InteractionPromptText)
		{
			FText PromptText = IEchoInteractable::Execute_GetInteractionPromptText(Interactable);
			if (PromptText.IsEmpty())
			{
				PromptText = NSLOCTEXT("EchoProtocol", "FallbackInteractPrompt", "E — INTERACT");
			}
			InteractionPromptText->SetText(PromptText);
		}
		InteractionPrompt->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		InteractionPrompt->SetVisibility(ESlateVisibility::Hidden);
	}
}
