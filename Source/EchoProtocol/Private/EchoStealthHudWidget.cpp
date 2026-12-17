#include "EchoStealthHudWidget.h"
#include "EchoSecurityCamera.h"
#include "EchoProtocolCharacter.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

void UEchoStealthHudWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshCameraCache();
	UpdateStanceDisplay();
	UpdateDetectionDisplay();
}

void UEchoStealthHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateStanceDisplay();
	UpdateDetectionDisplay();
}

void UEchoStealthHudWidget::RefreshCameraCache()
{
	CachedCameras.Reset();
	if (!GetWorld())
	{
		return;
	}

	TArray<AActor*> FoundCameras;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEchoSecurityCamera::StaticClass(), FoundCameras);

	for (AActor* Actor : FoundCameras)
	{
		if (AEchoSecurityCamera* Cam = Cast<AEchoSecurityCamera>(Actor))
		{
			CachedCameras.Add(Cam);
		}
	}
}

void UEchoStealthHudWidget::UpdateStanceDisplay()
{
	if (!StanceText)
	{
		return;
	}

	const AEchoProtocolCharacter* EchoChar = Cast<AEchoProtocolCharacter>(GetOwningPlayerPawn());
	if (!EchoChar)
	{
		return;
	}

	if (EchoChar->bIsCrouched)
	{
		StanceText->SetText(NSLOCTEXT("EchoProtocol", "StanceCrouched", "STANCE: CROUCHED [STEALTH]"));
		StanceText->SetColorAndOpacity(FSlateColor(FLinearColor(0.20f, 0.95f, 0.68f, 1.0f)));
	}
	else if (EchoChar->IsSprinting())
	{
		StanceText->SetText(NSLOCTEXT("EchoProtocol", "StanceSprinting", "STANCE: SPRINTING [EXPOSED]"));
		StanceText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.72f, 0.18f, 1.0f)));
	}
	else
	{
		StanceText->SetText(NSLOCTEXT("EchoProtocol", "StanceStanding", "STANCE: STANDING"));
		StanceText->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.90f, 0.96f, 1.0f)));
	}
}

void UEchoStealthHudWidget::UpdateDetectionDisplay()
{
	float MaxDetection = 0.0f;
	EEchoCameraState HighestState = EEchoCameraState::Patrolling;

	for (int32 Index = CachedCameras.Num() - 1; Index >= 0; --Index)
	{
		AEchoSecurityCamera* Cam = CachedCameras[Index].Get();
		if (!Cam)
		{
			CachedCameras.RemoveAtSwap(Index);
			continue;
		}

		if (!Cam->IsCameraEnabled())
		{
			continue;
		}

		const float Progress = Cam->GetDetectionProgress();
		const EEchoCameraState State = Cam->GetCameraState();

		if (State == EEchoCameraState::Alerted)
		{
			HighestState = EEchoCameraState::Alerted;
			MaxDetection = FMath::Max(MaxDetection, Progress);
		}
		else if (Progress >= MaxDetection)
		{
			MaxDetection = Progress;
			if (HighestState != EEchoCameraState::Alerted)
			{
				HighestState = State;
			}
		}
	}

	if (DetectionBar)
	{
		DetectionBar->SetPercent(MaxDetection);

		FLinearColor BarColor(0.15f, 0.85f, 1.0f, 1.0f);
		if (HighestState == EEchoCameraState::Alerted)
		{
			BarColor = FLinearColor(1.0f, 0.12f, 0.12f, 1.0f);
		}
		else if (MaxDetection > 0.01f)
		{
			BarColor = FMath::Lerp(
				FLinearColor(0.15f, 0.85f, 1.0f, 1.0f),
				FLinearColor(1.0f, 0.72f, 0.10f, 1.0f),
				MaxDetection
			);
		}
		DetectionBar->SetFillColorAndOpacity(BarColor);
	}

	if (DetectionStatusText)
	{
		if (HighestState == EEchoCameraState::Alerted)
		{
			DetectionStatusText->SetText(NSLOCTEXT("EchoProtocol", "HudAlerted", "ALERTED // SECTOR LOCKDOWN"));
			DetectionStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.18f, 0.18f, 1.0f)));
		}
		else if (MaxDetection > 0.01f)
		{
			const int32 PercentInt = FMath::RoundToInt(MaxDetection * 100.0f);
			DetectionStatusText->SetText(FText::Format(
				NSLOCTEXT("EchoProtocol", "HudSuspiciousFmt", "SUSPICIOUS // {0}%"),
				FText::AsNumber(PercentInt)));
			DetectionStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.78f, 0.20f, 1.0f)));
		}
		else
		{
			DetectionStatusText->SetText(NSLOCTEXT("EchoProtocol", "HudClear", "CLEAR // UNDETECTED"));
			DetectionStatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.88f, 1.0f, 1.0f)));
		}
	}
}
