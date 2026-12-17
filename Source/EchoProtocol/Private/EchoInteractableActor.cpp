#include "EchoInteractableActor.h"
#include "Engine/Engine.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AEchoInteractableActor::AEchoInteractableActor()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("Mesh"));

    RootComponent = Mesh;

    static ConstructorHelpers::FObjectFinder<UStaticMesh>
        CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));

    if (CubeAsset.Succeeded())
    {
        Mesh->SetStaticMesh(CubeAsset.Object);
    }

    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void AEchoInteractableActor::BeginPlay()
{
    Super::BeginPlay();
}

void AEchoInteractableActor::Interact_Implementation(
    AActor* InteractingActor)
{
    if (GEngine)
    {
        const FString ActorName = InteractingActor
            ? InteractingActor->GetName()
            : TEXT("Unknown actor");

        GEngine->AddOnScreenDebugMessage(
            -1,
            3.0f,
            FColor::Green,
            FString::Printf(
                TEXT("EchoProtocol: %s interacted with %s"),
                *ActorName,
                *GetName()
            )
        );
    }
}

FText AEchoInteractableActor::GetInteractionPromptText_Implementation() const
{
    return NSLOCTEXT("EchoProtocol", "DefaultInteractPrompt", "E — INTERACT");
}