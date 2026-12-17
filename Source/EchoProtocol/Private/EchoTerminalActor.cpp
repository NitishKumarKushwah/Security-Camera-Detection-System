#include "EchoTerminalActor.h"
#include "EchoDoorActor.h"
#include "EchoSecurityCamera.h"
#include "EchoProtocolCharacter.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AEchoTerminalActor::AEchoTerminalActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));

	ConsoleBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConsoleBaseMesh"));
	ConsoleBaseMesh->SetupAttachment(SceneRoot);
	if (CubeAsset.Succeeded())
	{
		ConsoleBaseMesh->SetStaticMesh(CubeAsset.Object);
	}
	ConsoleBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	ConsoleBaseMesh->SetRelativeScale3D(FVector(0.55f, 0.8f, 1.1f));
	ConsoleBaseMesh->SetCollisionProfileName(TEXT("BlockAll"));

	ScreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScreenMesh"));
	ScreenMesh->SetupAttachment(SceneRoot);
	if (CubeAsset.Succeeded())
	{
		ScreenMesh->SetStaticMesh(CubeAsset.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatAsset(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatAsset.Succeeded())
	{
		ScreenMesh->SetMaterial(0, BasicMatAsset.Object);
	}
	ScreenMesh->SetRelativeLocation(FVector(12.0f, 0.0f, 118.0f));
	ScreenMesh->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
	ScreenMesh->SetRelativeScale3D(FVector(0.08f, 0.72f, 0.45f));
	ScreenMesh->SetCollisionProfileName(TEXT("BlockAll"));

	ScreenLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ScreenLight"));
	ScreenLight->SetupAttachment(ScreenMesh);
	ScreenLight->SetRelativeLocation(FVector(25.0f, 0.0f, 0.0f));
	ScreenLight->SetIntensity(600.0f);
	ScreenLight->SetAttenuationRadius(180.0f);
	ScreenLight->SetCastShadows(false);

	TerminalTitle = NSLOCTEXT("EchoProtocol", "DefaultTerminalTitle", "SECURITY TERMINAL // DOOR CONTROL");
}

void AEchoTerminalActor::BeginPlay()
{
	Super::BeginPlay();

	if (ScreenMesh)
	{
		ScreenMID = ScreenMesh->CreateAndSetMaterialInstanceDynamic(0);
	}

	UpdateTerminalVisuals();
}

void AEchoTerminalActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CooldownTimerHandle);
	}

	CleanupHackingSession();
	Super::EndPlay(EndPlayReason);
}

void AEchoTerminalActor::Interact_Implementation(AActor* InteractingActor)
{
	switch (TerminalState)
	{
	case EEchoTerminalState::Ready:
		BeginHackingSession(InteractingActor);
		break;

	case EEchoTerminalState::Hacking:
		break;

	case EEchoTerminalState::Hacked:
		// Allow re-interacting after hack to toggle unlocked doors.
		for (AEchoDoorActor* Door : LinkedDoors)
		{
			if (IsValid(Door))
			{
				Door->SetDoorOpen(!Door->IsOpen());
			}
		}
		break;

	case EEchoTerminalState::Cooldown:
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				103,
				2.0f,
				FColor::Red,
				TEXT("[TERMINAL] Security Lockout Active — Rebooting...")
			);
		}
		break;
	}
}

FText AEchoTerminalActor::GetInteractionPromptText_Implementation() const
{
	switch (TerminalState)
	{
	case EEchoTerminalState::Ready:
		return NSLOCTEXT("EchoProtocol", "TerminalHackPrompt", "E — HACK TERMINAL");
	case EEchoTerminalState::Hacking:
		return FText::GetEmpty();
	case EEchoTerminalState::Hacked:
		return NSLOCTEXT("EchoProtocol", "TerminalHackedPrompt", "E — TOGGLE LINKED DOORS");
	case EEchoTerminalState::Cooldown:
		return NSLOCTEXT("EchoProtocol", "TerminalCooldownPrompt", "LOCKED OUT — REBOOTING");
	default:
		return FText::GetEmpty();
	}
}

void AEchoTerminalActor::BeginHackingSession(AActor* InteractingActor)
{
	if (!HackingWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("EchoTerminalActor '%s': HackingWidgetClass is not set; bypassing directly."), *GetName());
		ForceUnlockTargets(InteractingActor);
		return;
	}

	APawn* InteractingPawn = Cast<APawn>(InteractingActor);
	APlayerController* PC = InteractingPawn
		? Cast<APlayerController>(InteractingPawn->GetController())
		: (GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);

	if (!PC)
	{
		return;
	}

	ActiveHackingWidget = CreateWidget<UEchoHackingWidget>(PC, HackingWidgetClass);
	if (!ActiveHackingWidget)
	{
		return;
	}

	TerminalState = EEchoTerminalState::Hacking;
	ActiveHacker = InteractingActor;
	ActivePlayerController = PC;
	UpdateTerminalVisuals();

	if (AEchoProtocolCharacter* EchoChar = Cast<AEchoProtocolCharacter>(InteractingActor))
	{
		EchoChar->SetIsHacking(true);
	}

	ActiveHackingWidget->OnHackFinished.AddUniqueDynamic(this, &AEchoTerminalActor::HandleHackFinished);
	ActiveHackingWidget->InitializeHack(TerminalTitle, RequiredStages, SweepSpeed, TargetZoneWidth, MaxAttempts);
	ActiveHackingWidget->AddToViewport(10);

	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	PC->bShowMouseCursor = true;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(ActiveHackingWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(InputMode);
	ActiveHackingWidget->SetKeyboardFocus();
}

void AEchoTerminalActor::HandleHackFinished(EEchoHackResult Result)
{
	AActor* Hacker = ActiveHacker.Get();
	CleanupHackingSession();

	switch (Result)
	{
	case EEchoHackResult::Success:
		ForceUnlockTargets(Hacker);
		break;

	case EEchoHackResult::Aborted:
		TerminalState = EEchoTerminalState::Ready;
		UpdateTerminalVisuals();
		break;

	case EEchoHackResult::Failed:
		TerminalState = EEchoTerminalState::Cooldown;
		UpdateTerminalVisuals();
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimer(
				CooldownTimerHandle,
				this,
				&AEchoTerminalActor::ResetFromCooldown,
				LockoutDuration,
				false
			);
		}
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				103,
				LockoutDuration,
				FColor::Red,
				TEXT("[TERMINAL] Intrusion Alert! Terminal rebooting...")
			);
		}
		break;
	}
}

void AEchoTerminalActor::CleanupHackingSession()
{
	if (ActiveHackingWidget)
	{
		ActiveHackingWidget->OnHackFinished.RemoveDynamic(this, &AEchoTerminalActor::HandleHackFinished);
		ActiveHackingWidget->RemoveFromParent();
		ActiveHackingWidget = nullptr;
	}

	if (APlayerController* PC = ActivePlayerController.Get())
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
		PC->bShowMouseCursor = false;

		FInputModeGameOnly GameInputMode;
		PC->SetInputMode(GameInputMode);
	}

	if (AEchoProtocolCharacter* EchoChar = Cast<AEchoProtocolCharacter>(ActiveHacker.Get()))
	{
		EchoChar->SetIsHacking(false);
	}

	ActiveHacker.Reset();
	ActivePlayerController.Reset();
}

void AEchoTerminalActor::ForceUnlockTargets(AActor* InstigatorActor)
{
	TerminalState = EEchoTerminalState::Hacked;
	UpdateTerminalVisuals();

	for (AEchoDoorActor* Door : LinkedDoors)
	{
		if (IsValid(Door))
		{
			Door->UnlockDoor(true);
		}
	}

	for (AEchoSecurityCamera* Camera : LinkedCameras)
	{
		if (IsValid(Camera))
		{
			Camera->SetCameraEnabled(false);
		}
	}

	for (AActor* Target : AdditionalLinkedTargets)
	{
		if (IsValid(Target) && Target->GetClass()->ImplementsInterface(UEchoInteractable::StaticClass()))
		{
			IEchoInteractable::Execute_Interact(Target, InstigatorActor ? InstigatorActor : this);
		}
	}

	OnTerminalHacked.Broadcast(InstigatorActor);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			103,
			3.0f,
			FColor::Green,
			FString::Printf(TEXT("[TERMINAL] %s Hacked — Linked security systems unlocked!"), *GetName())
		);
	}
}

void AEchoTerminalActor::ResetFromCooldown()
{
	if (TerminalState == EEchoTerminalState::Cooldown)
	{
		TerminalState = EEchoTerminalState::Ready;
		UpdateTerminalVisuals();
	}
}

void AEchoTerminalActor::UpdateTerminalVisuals()
{
	FLinearColor ActiveColor = ReadyColor;
	switch (TerminalState)
	{
	case EEchoTerminalState::Ready:
		ActiveColor = ReadyColor;
		break;
	case EEchoTerminalState::Hacking:
		ActiveColor = HackingColor;
		break;
	case EEchoTerminalState::Hacked:
		ActiveColor = HackedColor;
		break;
	case EEchoTerminalState::Cooldown:
		ActiveColor = CooldownColor;
		break;
	}

	if (ScreenMID)
	{
		ScreenMID->SetVectorParameterValue(ScreenColorParamName, ActiveColor);
	}

	if (ScreenLight)
	{
		ScreenLight->SetLightColor(ActiveColor);
	}
}
