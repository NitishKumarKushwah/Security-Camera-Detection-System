#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EchoSecurityCamera.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;
class AEchoDoorActor;

UENUM(BlueprintType)
enum class EEchoCameraState : uint8
{
	Patrolling UMETA(DisplayName = "Patrolling"),
	Suspicious UMETA(DisplayName = "Suspicious"),
	Alerted UMETA(DisplayName = "Alerted"),
	Disabled UMETA(DisplayName = "Disabled")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCameraStateChangedSignature, EEchoCameraState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCameraDetectionChangedSignature, float, DetectionProgress, EEchoCameraState, CurrentState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCameraAlertedSignature, AActor*, DetectedActor);

/**
 * Security camera actor with sweeping yaw rotation, stealth sight cone,
 * progressive detection meter (0..1), alert states, and linked door lockdown.
 */
UCLASS()
class ECHOPROTOCOL_API AEchoSecurityCamera : public AActor
{
	GENERATED_BODY()

public:
	AEchoSecurityCamera();

	/** Returns true if the target actor is currently inside the camera's unobstructed vision cone. */
	UFUNCTION(BlueprintPure, Category = "Security|Sight")
	bool CanSeeTarget(AActor* TargetActor) const;

	UFUNCTION(BlueprintPure, Category = "Security|Detection")
	float GetDetectionProgress() const { return DetectionProgress; }

	UFUNCTION(BlueprintPure, Category = "Security|Detection")
	EEchoCameraState GetCameraState() const { return CameraState; }

	UFUNCTION(BlueprintPure, Category = "Security|Control")
	bool IsCameraEnabled() const { return CameraState != EEchoCameraState::Disabled; }

	/** Enables or disables this camera (resets detection and turns spotlight off when disabled). */
	UFUNCTION(BlueprintCallable, Category = "Security|Control")
	void SetCameraEnabled(bool bNewEnabled);

	UPROPERTY(BlueprintAssignable, Category = "Security|Events")
	FOnCameraStateChangedSignature OnCameraStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Security|Events")
	FOnCameraDetectionChangedSignature OnCameraDetectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Security|Events")
	FOnCameraAlertedSignature OnCameraAlerted;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Root anchor (stays fixed to the wall/ceiling). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** Static wall/ceiling mount bracket. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MountMesh;

	/** Rotating pivot that sweeps the camera body and spotlight smoothly left/right. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> CameraPivot;

	/** Visible camera housing attached to CameraPivot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CameraBodyMesh;

	/** Small emissive status LED on the camera housing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StatusLedMesh;

	/** Spotlight acting as both a diegetic warning beam and visual cone cue. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpotLightComponent> VisionSpotLight;

	/** Doors that automatically lock and close when this camera reaches Alerted state. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Security|Links")
	TArray<TObjectPtr<AEchoDoorActor>> LinkedDoors;

	/** Maximum sweep angle (+/- degrees) around the pivot's starting yaw. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sweep", meta = (ClampMin = "0.0", ClampMax = "170.0"))
	float SweepHalfAngle = 45.0f;

	/** Sweep speed in degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SweepSpeed = 30.0f;

	/** Seconds the camera pauses at each end of its sweep before turning back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sweep", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float EndpointPauseDuration = 1.0f;

	/** Downward tilt pitch (negative = looking downward from wall/ceiling). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sweep", meta = (ClampMin = "-80.0", ClampMax = "30.0"))
	float CameraPitchAngle = -22.0f;

	/** If true, the camera pivots toward the spotted player while Suspicious or Alerted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sweep")
	bool bTrackSpottedTarget = true;

	/** Maximum detection distance when the player is standing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sight", meta = (ClampMin = "100.0", ClampMax = "5000.0"))
	float SightRange = 1000.0f;

	/** Sight range multiplier when the player is crouched (stealth reward). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sight", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float CrouchSightMultiplier = 0.65f;

	/** Half-angle of the vision cone in degrees (e.g. 28 = 56 degree total FOV). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Sight", meta = (ClampMin = "5.0", ClampMax = "85.0"))
	float SightHalfAngle = 28.0f;

	/** Seconds of continuous sight required to fill detection from 0.0 to 1.0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Detection", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float DetectionFillTime = 1.4f;

	/** Seconds required for detection to decay from 1.0 back to 0.0 once out of sight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Detection", meta = (ClampMin = "0.2", ClampMax = "20.0"))
	float DetectionDecayTime = 3.0f;

	/** Seconds the camera remains Alerted after losing line of sight before cooling down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Detection", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float AlertHoldDuration = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security|Visuals")
	FLinearColor PatrollingColor = FLinearColor(0.10f, 0.85f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security|Visuals")
	FLinearColor SuspiciousColor = FLinearColor(1.0f, 0.72f, 0.10f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security|Visuals")
	FLinearColor AlertedColor = FLinearColor(1.0f, 0.08f, 0.08f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security|Visuals")
	FLinearColor DisabledColor = FLinearColor(0.08f, 0.08f, 0.08f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Security|Visuals")
	FName StatusColorParamName = TEXT("Color");

	/** Draws a debug cone in PIE so you can visualize and tune the exact sight bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security|Debug")
	bool bDrawDebugVisionCone = true;

private:
	void UpdateSweep(float DeltaSeconds);
	void TrackTarget(AActor* TargetActor, float DeltaSeconds);
	void UpdateDetection(float DeltaSeconds, AActor* TargetActor, bool bSeesTarget);
	void SetCameraState(EEchoCameraState NewState, AActor* InstigatingActor = nullptr);
	void TriggerAlertLockdown(AActor* DetectedActor);
	void UpdateVisuals() const;

	UPROPERTY(VisibleInstanceOnly, Category = "Security|Detection")
	EEchoCameraState CameraState = EEchoCameraState::Patrolling;

	UPROPERTY(VisibleInstanceOnly, Category = "Security|Detection")
	float DetectionProgress = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StatusLedMID;

	float CurrentSweepYaw = 0.0f;
	float SweepDirection = 1.0f;
	float PauseTimer = 0.0f;
	float AlertHoldTimer = 0.0f;
	float DefaultSpotIntensity = 3500.0f;
};
