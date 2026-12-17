#include "EchoDoorActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"
#include "UObject/ConstructorHelpers.h"

AEchoDoorActor::AEchoDoorActor()
{
    PrimaryActorTick.bCanEverTick = true;

    // Create the hinge pivot.
    SceneRoot = CreateDefaultSubobject<USceneComponent>(
        TEXT("SceneRoot"));

    RootComponent = SceneRoot;

    // Create the visible door panel.
    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("DoorMesh"));

    DoorMesh->SetupAttachment(SceneRoot);

    // Use Unreal's built-in cube as the door panel.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(
        TEXT("/Engine/BasicShapes/Cube.Cube"));

    if (CubeAsset.Succeeded())
    {
        DoorMesh->SetStaticMesh(CubeAsset.Object);
    }

    // Make the panel thin, wide and tall.
    DoorMesh->SetRelativeScale3D(
        FVector(0.1f, 1.0f, 2.0f));

    // Move the panel so its edge aligns with the pivot.
    DoorMesh->SetRelativeLocation(
        FVector(0.0f, 50.0f, 100.0f));

    DoorMesh->SetCollisionProfileName(TEXT("BlockAll"));

    // Create a security status strip mounted near the door handle/edge.
    StatusIndicatorMesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("StatusIndicatorMesh"));
    StatusIndicatorMesh->SetupAttachment(DoorMesh);
    if (CubeAsset.Succeeded())
    {
        StatusIndicatorMesh->SetStaticMesh(CubeAsset.Object);
    }
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatAsset(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (BasicMatAsset.Succeeded())
    {
        StatusIndicatorMesh->SetMaterial(0, BasicMatAsset.Object);
    }
    StatusIndicatorMesh->SetRelativeLocation(FVector(0.0f, 38.0f, 10.0f));
    StatusIndicatorMesh->SetRelativeScale3D(FVector(1.3f, 0.08f, 0.18f));
    StatusIndicatorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Subtle status light for clear visual feedback in dark stealth corridors.
    StatusLight = CreateDefaultSubobject<UPointLightComponent>(
        TEXT("StatusLight"));
    StatusLight->SetupAttachment(StatusIndicatorMesh);
    StatusLight->SetIntensity(450.0f);
    StatusLight->SetAttenuationRadius(140.0f);
    StatusLight->SetCastShadows(false);

    LockedPromptText = NSLOCTEXT("EchoProtocol", "DoorLockedPrompt", "LOCKED — HACK TERMINAL TO UNLOCK");
    OpenPromptText = NSLOCTEXT("EchoProtocol", "DoorOpenPrompt", "E — OPEN DOOR");
    ClosePromptText = NSLOCTEXT("EchoProtocol", "DoorClosePrompt", "E — CLOSE DOOR");
}

void AEchoDoorActor::BeginPlay()
{
    Super::BeginPlay();

    // Remember the door's starting orientation.
    ClosedRotation = GetActorRotation();
    TargetRotation = ClosedRotation;

    if (StatusIndicatorMesh)
    {
        StatusIndicatorMID = StatusIndicatorMesh->CreateAndSetMaterialInstanceDynamic(0);
    }

    UpdateSecurityVisuals();
}

void AEchoDoorActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Smoothly rotate toward the desired orientation.
    const FRotator NewRotation = FMath::RInterpTo(
        GetActorRotation(),
        TargetRotation,
        DeltaSeconds,
        RotationSpeed);

    SetActorRotation(NewRotation);
}

void AEchoDoorActor::Interact_Implementation(
    AActor* InteractingActor)
{
    if (bIsLocked)
    {
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(
                102,
                2.5f,
                FColor::Red,
                TEXT("[SECURITY] Access Denied — Door Locked. Hack linked terminal to unlock.")
            );
        }
        return;
    }

    SetDoorOpen(!bIsOpen);
}

FText AEchoDoorActor::GetInteractionPromptText_Implementation() const
{
    if (bIsLocked)
    {
        return LockedPromptText;
    }

    return bIsOpen ? ClosePromptText : OpenPromptText;
}

void AEchoDoorActor::UnlockDoor(bool bOpenImmediately)
{
    const bool bWasLocked = bIsLocked;
    bIsLocked = false;
    UpdateSecurityVisuals();

    if (bWasLocked)
    {
        OnDoorLockStateChanged.Broadcast(false);
    }

    if (bOpenImmediately && bAutoOpenOnUnlock)
    {
        SetDoorOpen(true);
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            102,
            2.5f,
            FColor::Green,
            FString::Printf(TEXT("[SECURITY] %s Unlocked!"), *GetName())
        );
    }
}

void AEchoDoorActor::LockDoor(bool bCloseImmediately)
{
    const bool bWasLocked = bIsLocked;
    bIsLocked = true;

    if (bCloseImmediately && bIsOpen)
    {
        bIsOpen = false;
        UpdateTargetRotation();
    }

    UpdateSecurityVisuals();

    if (!bWasLocked)
    {
        OnDoorLockStateChanged.Broadcast(true);
    }
}

void AEchoDoorActor::SetDoorOpen(bool bNewOpen)
{
    if (bIsLocked && bNewOpen)
    {
        return;
    }

    bIsOpen = bNewOpen;
    UpdateTargetRotation();
}

void AEchoDoorActor::UpdateTargetRotation()
{
    TargetRotation = bIsOpen
        ? ClosedRotation + FRotator(0.0f, OpenAngle, 0.0f)
        : ClosedRotation;
}

void AEchoDoorActor::UpdateSecurityVisuals()
{
    const FLinearColor ActiveColor = bIsLocked ? LockedIndicatorColor : UnlockedIndicatorColor;

    if (StatusIndicatorMID)
    {
        StatusIndicatorMID->SetVectorParameterValue(StatusColorParamName, ActiveColor);
    }

    if (StatusLight)
    {
        StatusLight->SetLightColor(ActiveColor);
    }
}