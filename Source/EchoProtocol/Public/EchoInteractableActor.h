#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EchoInteractable.h"
#include "EchoInteractableActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class ECHOPROTOCOL_API AEchoInteractableActor
    : public AActor, public IEchoInteractable
{
    GENERATED_BODY()

public:
    AEchoInteractableActor();

    virtual void Interact_Implementation(
        AActor* InteractingActor) override;

    virtual FText GetInteractionPromptText_Implementation() const override;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
        Category = "Components",
        meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UStaticMeshComponent> Mesh;
};