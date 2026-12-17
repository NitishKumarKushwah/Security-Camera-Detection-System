#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EchoInteractable.generated.h"

UINTERFACE(BlueprintType)
class ECHOPROTOCOL_API UEchoInteractable : public UInterface
{
    GENERATED_BODY()
};

class ECHOPROTOCOL_API IEchoInteractable
{
    GENERATED_BODY()

public:

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Interaction")
    void Interact(AActor* InteractingActor);

    /** Returns the context-sensitive prompt text displayed when looking at this interactable. */
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Interaction")
    FText GetInteractionPromptText() const;
};