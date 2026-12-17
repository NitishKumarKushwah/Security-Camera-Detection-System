#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EchoInteractable.h"
#include "EchoDoorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDoorLockStateChanged, bool, bNewLocked);

UCLASS()
class ECHOPROTOCOL_API AEchoDoorActor
    : public AActor, public IEchoInteractable
{
    GENERATED_BODY()

public:
    AEchoDoorActor();

    virtual void Interact_Implementation(
        AActor* InteractingActor) override;

    virtual FText GetInteractionPromptText_Implementation() const override;

    /** Unlocks the door and optionally opens it immediately. */
    UFUNCTION(BlueprintCallable, Category = "Door|Security")
    void UnlockDoor(bool bOpenImmediately = true);

    /** Locks the door and optionally closes it immediately. */
    UFUNCTION(BlueprintCallable, Category = "Door|Security")
    void LockDoor(bool bCloseImmediately = true);

    /** Sets the open/closed state directly (ignored while locked unless unlocked first). */
    UFUNCTION(BlueprintCallable, Category = "Door")
    void SetDoorOpen(bool bNewOpen);

    UFUNCTION(BlueprintPure, Category = "Door|Security")
    bool IsLocked() const { return bIsLocked; }

    UFUNCTION(BlueprintPure, Category = "Door")
    bool IsOpen() const { return bIsOpen; }

    /** Broadcast whenever the door transitions between locked and unlocked. */
    UPROPERTY(BlueprintAssignable, Category = "Door|Security")
    FOnDoorLockStateChanged OnDoorLockStateChanged;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void UpdateTargetRotation();
    void UpdateSecurityVisuals();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Security")
    TObjectPtr<UStaticMeshComponent> StatusIndicatorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door|Security")
    TObjectPtr<UPointLightComponent> StatusLight;

    /** Whether this door requires a terminal hack (or UnlockDoor call) before opening. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Security")
    bool bIsLocked = false;

    /** Whether unlocking this door automatically swings it open. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door|Security")
    bool bAutoOpenOnUnlock = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Security")
    FLinearColor LockedIndicatorColor = FLinearColor(1.0f, 0.08f, 0.08f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Security")
    FLinearColor UnlockedIndicatorColor = FLinearColor(0.08f, 1.0f, 0.35f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Security")
    FName StatusColorParamName = TEXT("Color");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Prompts")
    FText LockedPromptText;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Prompts")
    FText OpenPromptText;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door|Prompts")
    FText ClosePromptText;

private:
    FRotator ClosedRotation;
    FRotator TargetRotation;

    bool bIsOpen = false;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> StatusIndicatorMID;

    UPROPERTY(EditAnywhere, Category = "Door")
    float OpenAngle = 90.0f;

    UPROPERTY(EditAnywhere, Category = "Door")
    float RotationSpeed = 3.0f;
};