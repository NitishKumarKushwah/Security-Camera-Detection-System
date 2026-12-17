#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EchoInteractable.h"
#include "EchoHackingWidget.h"
#include "EchoTerminalActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class AEchoDoorActor;
class AEchoSecurityCamera;
class APlayerController;

UENUM(BlueprintType)
enum class EEchoTerminalState : uint8
{
	Ready UMETA(DisplayName = "Ready"),
	Hacking UMETA(DisplayName = "Hacking"),
	Hacked UMETA(DisplayName = "Hacked"),
	Cooldown UMETA(DisplayName = "Cooldown")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTerminalHackedSignature, AActor*, Hacker);

/**
 * Security terminal actor that launches a hacking mini-game and unlocks linked doors/targets.
 */
UCLASS()
class ECHOPROTOCOL_API AEchoTerminalActor
	: public AActor, public IEchoInteractable
{
	GENERATED_BODY()

public:
	AEchoTerminalActor();

	virtual void Interact_Implementation(AActor* InteractingActor) override;
	virtual FText GetInteractionPromptText_Implementation() const override;

	UFUNCTION(BlueprintPure, Category = "Terminal")
	EEchoTerminalState GetTerminalState() const { return TerminalState; }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	bool IsHacked() const { return TerminalState == EEchoTerminalState::Hacked; }

	/** Programmatically bypasses the terminal and unlocks all linked targets. */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void ForceUnlockTargets(AActor* InstigatorActor = nullptr);

	UPROPERTY(BlueprintAssignable, Category = "Terminal")
	FOnTerminalHackedSignature OnTerminalHacked;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ConsoleBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ScreenMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> ScreenLight;

	/** Doors unlocked when this terminal is successfully hacked. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Terminal|Links")
	TArray<TObjectPtr<AEchoDoorActor>> LinkedDoors;

	/** Security cameras disabled when this terminal is successfully hacked. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Terminal|Links")
	TArray<TObjectPtr<AEchoSecurityCamera>> LinkedCameras;

	/** Optional additional IEchoInteractable actors triggered upon hack completion. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Terminal|Links")
	TArray<TObjectPtr<AActor>> AdditionalLinkedTargets;

	/** UMG widget subclass (inheriting from UEchoHackingWidget) shown when hacking starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking")
	TSubclassOf<UEchoHackingWidget> HackingWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking")
	FText TerminalTitle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking", meta = (ClampMin = "1", ClampMax = "6"))
	int32 RequiredStages = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking", meta = (ClampMin = "0.2", ClampMax = "5.0"))
	float SweepSpeed = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking", meta = (ClampMin = "0.08", ClampMax = "0.5"))
	float TargetZoneWidth = 0.24f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking", meta = (ClampMin = "1", ClampMax = "10"))
	int32 MaxAttempts = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Hacking", meta = (ClampMin = "0.5", ClampMax = "30.0"))
	float LockoutDuration = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Visuals")
	FLinearColor ReadyColor = FLinearColor(0.08f, 0.78f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Visuals")
	FLinearColor HackingColor = FLinearColor(1.0f, 0.78f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Visuals")
	FLinearColor HackedColor = FLinearColor(0.10f, 1.0f, 0.40f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Visuals")
	FLinearColor CooldownColor = FLinearColor(1.0f, 0.12f, 0.12f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Visuals")
	FName ScreenColorParamName = TEXT("Color");

private:
	void BeginHackingSession(AActor* InteractingActor);
	void CleanupHackingSession();
	void ResetFromCooldown();
	void UpdateTerminalVisuals();

	UFUNCTION()
	void HandleHackFinished(EEchoHackResult Result);

	UPROPERTY(VisibleInstanceOnly, Category = "Terminal")
	EEchoTerminalState TerminalState = EEchoTerminalState::Ready;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ScreenMID;

	UPROPERTY(Transient)
	TObjectPtr<UEchoHackingWidget> ActiveHackingWidget;

	TWeakObjectPtr<AActor> ActiveHacker;
	TWeakObjectPtr<APlayerController> ActivePlayerController;
	FTimerHandle CooldownTimerHandle;
};
