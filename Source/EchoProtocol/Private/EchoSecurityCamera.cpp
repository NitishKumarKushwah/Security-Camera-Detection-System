#include "EchoSecurityCamera.h"
#include "EchoDoorActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AEchoSecurityCamera::AEchoSecurityCamera()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatAsset(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// Fixed bracket attached to SceneRoot.
	MountMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MountMesh"));
	MountMesh->SetupAttachment(SceneRoot);
	if (CubeAsset.Succeeded())
	{
		MountMesh->SetStaticMesh(CubeAsset.Object);
	}
	MountMesh->SetRelativeScale3D(FVector(0.20f, 0.24f, 0.24f));
	MountMesh->SetCollisionProfileName(TEXT("BlockAll"));

	// Separate pivot so rotating the camera never rotates the wall mount.
	CameraPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CameraPivot"));
	CameraPivot->SetupAttachment(SceneRoot);
	CameraPivot->SetRelativeLocation(FVector(14.0f, 0.0f, 0.0f));

	CameraBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CameraBodyMesh"));
	CameraBodyMesh->SetupAttachment(CameraPivot);
	if (CubeAsset.Succeeded())
	{
		CameraBodyMesh->SetStaticMesh(CubeAsset.Object);
	}
	CameraBodyMesh->SetRelativeLocation(FVector(18.0f, 0.0f, 0.0f));
	CameraBodyMesh->SetRelativeScale3D(FVector(0.42f, 0.18f, 0.18f));
	CameraBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Small front status LED indicator on top of the camera housing.
	StatusLedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StatusLedMesh"));
	StatusLedMesh->SetupAttachment(CameraPivot);
	if (CubeAsset.Succeeded())
	{
		StatusLedMesh->SetStaticMesh(CubeAsset.Object);
	}
	if (BasicMatAsset.Succeeded())
	{
		StatusLedMesh->SetMaterial(0, BasicMatAsset.Object);
	}
	StatusLedMesh->SetRelativeLocation(FVector(38.0f, 0.0f, 8.0f));
	StatusLedMesh->SetRelativeScale3D(FVector(0.06f, 0.10f, 0.05f));
	StatusLedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Spotlight radiates out along CameraPivot's +X forward axis.
	VisionSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("VisionSpotLight"));
	VisionSpotLight->SetupAttachment(CameraPivot);
	VisionSpotLight->SetRelativeLocation(FVector(42.0f, 0.0f, 0.0f));
	VisionSpotLight->SetIntensity(DefaultSpotIntensity);
	VisionSpotLight->SetAttenuationRadius(SightRange);
	VisionSpotLight->SetOuterConeAngle(SightHalfAngle);
	VisionSpotLight->SetInnerConeAngle(SightHalfAngle * 0.6f);
	VisionSpotLight->SetLightColor(PatrollingColor);
	VisionSpotLight->SetCastShadows(true);
}

void AEchoSecurityCamera::BeginPlay()
{
	Super::BeginPlay();

	CurrentSweepYaw = 0.0f;
	SweepDirection = 1.0f;
	PauseTimer = 0.0f;
	AlertHoldTimer = 0.0f;
	DetectionProgress = 0.0f;
	CameraState = EEchoCameraState::Patrolling;

	if (StatusLedMesh)
	{
		StatusLedMID = StatusLedMesh->CreateAndSetMaterialInstanceDynamic(0);
	}

	if (CameraPivot)
	{
		CameraPivot->SetRelativeRotation(FRotator(CameraPitchAngle, CurrentSweepYaw, 0.0f));
	}

	if (VisionSpotLight)
	{
		DefaultSpotIntensity = VisionSpotLight->Intensity;
		VisionSpotLight->SetAttenuationRadius(SightRange);
		VisionSpotLight->SetOuterConeAngle(SightHalfAngle);
		VisionSpotLight->SetInnerConeAngle(SightHalfAngle * 0.6f);
	}

	UpdateVisuals();
}

void AEchoSecurityCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CameraState == EEchoCameraState::Disabled)
	{
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bSeesPlayer = CanSeeTarget(PlayerPawn);

	UpdateDetection(DeltaSeconds, PlayerPawn, bSeesPlayer);

	// Pivot tracks the player while seen, otherwise sweeps along the patrol arc.
	if (bSeesPlayer && bTrackSpottedTarget)
	{
		TrackTarget(PlayerPawn, DeltaSeconds);
	}
	else if (CameraState != EEchoCameraState::Alerted)
	{
		UpdateSweep(DeltaSeconds);
	}

	UpdateVisuals();

	if (bDrawDebugVisionCone && CameraPivot && GetWorld())
	{
		const FVector Origin = VisionSpotLight
			? VisionSpotLight->GetComponentLocation()
			: CameraPivot->GetComponentLocation();
		const FVector Forward = CameraPivot->GetForwardVector();
		const float HalfAngleRad = FMath::DegreesToRadians(SightHalfAngle);

		FColor ConeColor = FColor::Cyan;
		if (CameraState == EEchoCameraState::Alerted)
		{
			ConeColor = FColor::Red;
		}
		else if (CameraState == EEchoCameraState::Suspicious)
		{
			ConeColor = FColor::Yellow;
		}

		DrawDebugCone(
			GetWorld(),
			Origin,
			Forward,
			SightRange,
			HalfAngleRad,
			HalfAngleRad,
			12,
			ConeColor,
			false,
			-1.0f,
			0,
			1.5f
		);
	}
}

void AEchoSecurityCamera::SetCameraEnabled(bool bNewEnabled)
{
	if (!bNewEnabled)
	{
		if (CameraState == EEchoCameraState::Disabled)
		{
			return;
		}

		DetectionProgress = 0.0f;
		AlertHoldTimer = 0.0f;
		SetCameraState(EEchoCameraState::Disabled);
		OnCameraDetectionChanged.Broadcast(DetectionProgress, CameraState);
		UpdateVisuals();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				104,
				3.0f,
				FColor::Cyan,
				FString::Printf(TEXT("[SECURITY] %s Offline (Disabled)"), *GetName())
			);
		}
	}
	else if (CameraState == EEchoCameraState::Disabled)
	{
		DetectionProgress = 0.0f;
		AlertHoldTimer = 0.0f;
		SetCameraState(EEchoCameraState::Patrolling);
		OnCameraDetectionChanged.Broadcast(DetectionProgress, CameraState);
		UpdateVisuals();
	}
}

void AEchoSecurityCamera::UpdateSweep(float DeltaSeconds)
{
	if (!CameraPivot || SweepHalfAngle <= KINDA_SMALL_NUMBER || SweepSpeed <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (PauseTimer > 0.0f)
	{
		PauseTimer -= DeltaSeconds;
		return;
	}

	CurrentSweepYaw += SweepDirection * SweepSpeed * DeltaSeconds;

	if (CurrentSweepYaw >= SweepHalfAngle)
	{
		CurrentSweepYaw = SweepHalfAngle;
		SweepDirection = -1.0f;
		PauseTimer = EndpointPauseDuration;
	}
	else if (CurrentSweepYaw <= -SweepHalfAngle)
	{
		CurrentSweepYaw = -SweepHalfAngle;
		SweepDirection = 1.0f;
		PauseTimer = EndpointPauseDuration;
	}

	CameraPivot->SetRelativeRotation(FRotator(CameraPitchAngle, CurrentSweepYaw, 0.0f));
}

void AEchoSecurityCamera::TrackTarget(AActor* TargetActor, float DeltaSeconds)
{
	if (!TargetActor || !CameraPivot)
	{
		return;
	}

	const FVector PivotWorldLoc = CameraPivot->GetComponentLocation();
	const FVector ToTargetWorld = TargetActor->GetActorLocation() - PivotWorldLoc;
	const FVector ToTargetLocal = GetActorTransform().InverseTransformVectorNoScale(ToTargetWorld);

	const float DesiredYaw = FMath::RadiansToDegrees(FMath::Atan2(ToTargetLocal.Y, ToTargetLocal.X));
	const float ClampedYaw = FMath::Clamp(DesiredYaw, -SweepHalfAngle, SweepHalfAngle);

	CurrentSweepYaw = FMath::FInterpTo(CurrentSweepYaw, ClampedYaw, DeltaSeconds, 4.0f);
	CameraPivot->SetRelativeRotation(FRotator(CameraPitchAngle, CurrentSweepYaw, 0.0f));
}

void AEchoSecurityCamera::UpdateDetection(float DeltaSeconds, AActor* TargetActor, bool bSeesTarget)
{
	const float PreviousProgress = DetectionProgress;

	if (bSeesTarget)
	{
		const float FillRate = 1.0f / FMath::Max(0.1f, DetectionFillTime);
		DetectionProgress = FMath::Clamp(DetectionProgress + FillRate * DeltaSeconds, 0.0f, 1.0f);

		if (DetectionProgress >= 1.0f)
		{
			AlertHoldTimer = AlertHoldDuration;
			SetCameraState(EEchoCameraState::Alerted, TargetActor);
		}
		else if (DetectionProgress > 0.0f)
		{
			SetCameraState(EEchoCameraState::Suspicious, TargetActor);
		}
	}
	else
	{
		if (CameraState == EEchoCameraState::Alerted && AlertHoldTimer > 0.0f)
		{
			AlertHoldTimer = FMath::Max(0.0f, AlertHoldTimer - DeltaSeconds);
		}
		else
		{
			const float DecayRate = 1.0f / FMath::Max(0.2f, DetectionDecayTime);
			DetectionProgress = FMath::Clamp(DetectionProgress - DecayRate * DeltaSeconds, 0.0f, 1.0f);

			if (DetectionProgress <= KINDA_SMALL_NUMBER)
			{
				DetectionProgress = 0.0f;
				SetCameraState(EEchoCameraState::Patrolling);
			}
			else if (CameraState == EEchoCameraState::Alerted && DetectionProgress < 0.85f)
			{
				SetCameraState(EEchoCameraState::Suspicious);
			}
		}
	}

	if (!FMath::IsNearlyEqual(PreviousProgress, DetectionProgress))
	{
		OnCameraDetectionChanged.Broadcast(DetectionProgress, CameraState);
	}
}

void AEchoSecurityCamera::SetCameraState(EEchoCameraState NewState, AActor* InstigatingActor)
{
	if (CameraState == NewState)
	{
		return;
	}

	CameraState = NewState;
	OnCameraStateChanged.Broadcast(CameraState);

	if (CameraState == EEchoCameraState::Alerted)
	{
		TriggerAlertLockdown(InstigatingActor);
	}
}

void AEchoSecurityCamera::TriggerAlertLockdown(AActor* DetectedActor)
{
	for (AEchoDoorActor* Door : LinkedDoors)
	{
		if (IsValid(Door))
		{
			Door->LockDoor(true);
		}
	}

	OnCameraAlerted.Broadcast(DetectedActor);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			104,
			3.5f,
			FColor::Red,
			FString::Printf(TEXT("[ALARM] %s detected intruder — linked doors locked!"), *GetName())
		);
	}

	UE_LOG(LogTemp, Warning, TEXT("EchoSecurityCamera '%s': Intruder detected! Locking %d linked door(s)."),
		*GetName(), LinkedDoors.Num());
}

bool AEchoSecurityCamera::CanSeeTarget(AActor* TargetActor) const
{
	if (!TargetActor || !CameraPivot || !GetWorld() || CameraState == EEchoCameraState::Disabled)
	{
		return false;
	}

	const FVector EyeLocation = VisionSpotLight
		? VisionSpotLight->GetComponentLocation()
		: CameraPivot->GetComponentLocation();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	const FVector ToTarget = TargetLocation - EyeLocation;
	const float DistanceSq = ToTarget.SizeSquared();

	// 1. Distance check (crouched operatives are harder to spot at range).
	float EffectiveRange = SightRange;
	if (const ACharacter* TargetChar = Cast<ACharacter>(TargetActor))
	{
		if (TargetChar->bIsCrouched)
		{
			EffectiveRange *= CrouchSightMultiplier;
		}
	}

	if (DistanceSq > FMath::Square(EffectiveRange) || DistanceSq < KINDA_SMALL_NUMBER)
	{
		return false;
	}

	// 2. Cone angle check using Dot Product: dot(A, B) = cos(theta).
	const FVector DirToTarget = ToTarget.GetSafeNormal();
	const FVector CameraForward = CameraPivot->GetForwardVector();
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(SightHalfAngle));
	if (FVector::DotProduct(CameraForward, DirToTarget) < CosHalfAngle)
	{
		return false;
	}

	// 3. Line-of-sight occlusion trace: ignore both camera and target.
	// If the trace hits nothing along the segment, no wall or cover blocks the view.
	FHitResult Hit;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.AddIgnoredActor(TargetActor);

	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
		Hit,
		EyeLocation,
		TargetLocation,
		ECC_Visibility,
		QueryParams
	);

	return !bBlocked;
}

void AEchoSecurityCamera::UpdateVisuals() const
{
	FLinearColor ActiveColor = PatrollingColor;
	bool bLightOn = true;

	switch (CameraState)
	{
	case EEchoCameraState::Patrolling:
		ActiveColor = FMath::Lerp(PatrollingColor, SuspiciousColor, FMath::Clamp(DetectionProgress * 2.0f, 0.0f, 1.0f));
		break;

	case EEchoCameraState::Suspicious:
		ActiveColor = FMath::Lerp(PatrollingColor, SuspiciousColor, FMath::Clamp(DetectionProgress, 0.25f, 1.0f));
		break;

	case EEchoCameraState::Alerted:
		ActiveColor = AlertedColor;
		break;

	case EEchoCameraState::Disabled:
		ActiveColor = DisabledColor;
		bLightOn = false;
		break;
	}

	if (VisionSpotLight)
	{
		VisionSpotLight->SetLightColor(ActiveColor);
		VisionSpotLight->SetIntensity(bLightOn ? DefaultSpotIntensity : 0.0f);
	}

	if (StatusLedMID)
	{
		StatusLedMID->SetVectorParameterValue(StatusColorParamName, ActiveColor);
	}
}
