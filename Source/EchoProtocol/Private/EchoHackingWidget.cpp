#include "EchoHackingWidget.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelWidget.h"
#include "InputCoreTypes.h"

UEchoHackingWidget::UEchoHackingWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UEchoHackingWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (InjectButton)
	{
		InjectButton->OnClicked.RemoveDynamic(this, &UEchoHackingWidget::HandleInjectClicked);
		InjectButton->OnClicked.AddDynamic(this, &UEchoHackingWidget::HandleInjectClicked);
	}

	if (AbortButton)
	{
		AbortButton->OnClicked.RemoveDynamic(this, &UEchoHackingWidget::HandleAbortClicked);
		AbortButton->OnClicked.AddDynamic(this, &UEchoHackingWidget::HandleAbortClicked);
	}

	RefreshStaticLabels();
	UpdateGaugeVisuals();
}

void UEchoHackingWidget::NativeDestruct()
{
	bSessionActive = false;
	Super::NativeDestruct();
}

void UEchoHackingWidget::InitializeHack(
	const FText& InTerminalTitle,
	int32 InRequiredStages,
	float InSweepSpeed,
	float InTargetZoneWidth,
	int32 InMaxAttempts)
{
	TerminalTitle = InTerminalTitle.IsEmpty()
		? NSLOCTEXT("EchoProtocol", "HackDefaultTitle", "ECHO // SECURITY TERMINAL")
		: InTerminalTitle;
	RequiredStages = FMath::Max(1, InRequiredStages);
	SweepSpeed = FMath::Clamp(InSweepSpeed, 0.2f, 5.0f);
	TargetZoneWidth = FMath::Clamp(InTargetZoneWidth, 0.08f, 0.5f);
	MaxAttempts = FMath::Max(1, InMaxAttempts);

	CurrentStage = 1;
	RemainingAttempts = MaxAttempts;
	SignalPosition = 0.0f;
	SweepDirection = 1.0f;
	FeedbackFlashTimer = 0.0f;
	bSessionActive = true;

	RollNextTargetZone();
	RefreshStaticLabels();
	UpdateGaugeVisuals();
}

void UEchoHackingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bSessionActive)
	{
		return;
	}

	if (FeedbackFlashTimer > 0.0f)
	{
		FeedbackFlashTimer = FMath::Max(0.0f, FeedbackFlashTimer - InDeltaTime);
	}

	// Slightly accelerate sweep speed with each bypassed security layer.
	const float StageSpeedMultiplier = 1.0f + 0.15f * static_cast<float>(CurrentStage - 1);
	SignalPosition += SweepDirection * SweepSpeed * StageSpeedMultiplier * InDeltaTime;

	if (SignalPosition >= 1.0f)
	{
		SignalPosition = 1.0f - (SignalPosition - 1.0f);
		SweepDirection = -1.0f;
	}
	else if (SignalPosition <= 0.0f)
	{
		SignalPosition = -SignalPosition;
		SweepDirection = 1.0f;
	}

	UpdateGaugeVisuals();
}

FReply UEchoHackingWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!bSessionActive)
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::SpaceBar || Key == EKeys::Enter || Key == EKeys::E)
	{
		AttemptInject();
		return FReply::Handled();
	}

	if (Key == EKeys::Escape || Key == EKeys::Tab || Key == EKeys::Q)
	{
		AbortHacking();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UEchoHackingWidget::AttemptInject()
{
	if (!bSessionActive)
	{
		return;
	}

	const bool bInTargetZone = (SignalPosition >= TargetMin && SignalPosition <= TargetMax);
	if (bInTargetZone)
	{
		if (CurrentStage >= RequiredStages)
		{
			if (StatusText)
			{
				StatusText->SetText(NSLOCTEXT("EchoProtocol", "HackSuccess", "ACCESS GRANTED // OVERRIDE COMPLETE"));
				StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.15f, 1.0f, 0.45f, 1.0f)));
			}
			FinishSession(EEchoHackResult::Success);
			return;
		}

		CurrentStage++;
		FeedbackFlashTimer = 0.25f;
		bLastFlashWasError = false;
		RollNextTargetZone();

		if (StatusText)
		{
			StatusText->SetText(NSLOCTEXT("EchoProtocol", "HackNodeCleared", "LAYER BYPASSED — ALIGN NEXT FREQUENCY"));
			StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.2f, 0.95f, 0.8f, 1.0f)));
		}
	}
	else
	{
		RemainingAttempts--;
		FeedbackFlashTimer = 0.35f;
		bLastFlashWasError = true;

		if (RemainingAttempts <= 0)
		{
			if (StatusText)
			{
				StatusText->SetText(NSLOCTEXT("EchoProtocol", "HackFailed", "INTRUSION DETECTED // TERMINAL LOCKED OUT"));
				StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f, 1.0f)));
			}
			FinishSession(EEchoHackResult::Failed);
			return;
		}

		if (StatusText)
		{
			StatusText->SetText(NSLOCTEXT("EchoProtocol", "HackMiss", "SIGNAL DESYNC — RETRY INJECTION"));
			StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.25f, 1.0f)));
		}
	}

	RefreshStaticLabels();
	UpdateGaugeVisuals();
}

void UEchoHackingWidget::AbortHacking()
{
	if (!bSessionActive)
	{
		return;
	}

	FinishSession(EEchoHackResult::Aborted);
}

void UEchoHackingWidget::HandleInjectClicked()
{
	AttemptInject();
}

void UEchoHackingWidget::HandleAbortClicked()
{
	AbortHacking();
}

void UEchoHackingWidget::RollNextTargetZone()
{
	// Shrink target window slightly on deeper security layers while keeping it fair.
	const float EffectiveWidth = FMath::Max(0.10f, TargetZoneWidth - 0.02f * static_cast<float>(CurrentStage - 1));
	const float MaxStart = FMath::Max(0.08f, 0.92f - EffectiveWidth);
	TargetMin = FMath::FRandRange(0.08f, MaxStart);
	TargetMax = TargetMin + EffectiveWidth;
}

void UEchoHackingWidget::RefreshStaticLabels()
{
	if (TitleText)
	{
		TitleText->SetText(TerminalTitle);
	}

	if (StageText)
	{
		StageText->SetText(FText::Format(
			NSLOCTEXT("EchoProtocol", "HackStageFmt", "NODE {0} / {1}"),
			FText::AsNumber(CurrentStage),
			FText::AsNumber(RequiredStages)));
	}

	if (AttemptsText)
	{
		AttemptsText->SetText(FText::Format(
			NSLOCTEXT("EchoProtocol", "HackAttemptsFmt", "ATTEMPTS: {0} / {1}"),
			FText::AsNumber(RemainingAttempts),
			FText::AsNumber(MaxAttempts)));
	}

	if (StageProgressBar)
	{
		const float CompletedRatio = RequiredStages > 0
			? static_cast<float>(CurrentStage - 1) / static_cast<float>(RequiredStages)
			: 0.0f;
		StageProgressBar->SetPercent(CompletedRatio);
	}

	if (StatusText && FeedbackFlashTimer <= 0.0f)
	{
		StatusText->SetText(NSLOCTEXT("EchoProtocol", "HackReadyPrompt", "PRESS [SPACE] OR CLICK INJECT INSIDE TARGET WINDOW"));
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.92f, 1.0f, 1.0f)));
	}
}

void UEchoHackingWidget::UpdateGaugeVisuals()
{
	const bool bInsideZone = (SignalPosition >= TargetMin && SignalPosition <= TargetMax);

	if (SignalBar)
	{
		SignalBar->SetPercent(SignalPosition);

		FLinearColor BarColor = bInsideZone
			? FLinearColor(0.10f, 0.95f, 0.60f, 1.0f)
			: FLinearColor(0.12f, 0.58f, 0.92f, 1.0f);

		if (FeedbackFlashTimer > 0.0f)
		{
			BarColor = bLastFlashWasError
				? FLinearColor(1.0f, 0.18f, 0.18f, 1.0f)
				: FLinearColor(0.25f, 1.0f, 0.45f, 1.0f);
		}

		SignalBar->SetFillColorAndOpacity(BarColor);
	}

	// Position optional canvas-based target zone and cursor markers for crisp visual alignment.
	auto GetTrackWidth = [](UWidget* Marker, float DefaultWidth) -> float
	{
		if (Marker && Marker->GetParent())
		{
			const float MeasuredWidth = Marker->GetParent()->GetCachedGeometry().GetLocalSize().X;
			if (MeasuredWidth > 10.0f)
			{
				return MeasuredWidth;
			}
		}
		return DefaultWidth;
	};

	if (TargetZoneMarker)
	{
		if (UCanvasPanelSlot* ZoneSlot = Cast<UCanvasPanelSlot>(TargetZoneMarker->Slot))
		{
			const float TrackWidth = GetTrackWidth(TargetZoneMarker, 460.0f);
			const float ZoneX = TargetMin * TrackWidth;
			const float ZoneW = FMath::Max(8.0f, (TargetMax - TargetMin) * TrackWidth);
			const float ZoneH = ZoneSlot->GetSize().Y > 0.0f ? ZoneSlot->GetSize().Y : 24.0f;
			ZoneSlot->SetPosition(FVector2D(ZoneX, ZoneSlot->GetPosition().Y));
			ZoneSlot->SetSize(FVector2D(ZoneW, ZoneH));
		}
	}

	if (SignalCursorMarker)
	{
		if (UCanvasPanelSlot* CursorSlot = Cast<UCanvasPanelSlot>(SignalCursorMarker->Slot))
		{
			const float TrackWidth = GetTrackWidth(SignalCursorMarker, 460.0f);
			const float CursorW = CursorSlot->GetSize().X > 0.0f ? CursorSlot->GetSize().X : 6.0f;
			const float CursorH = CursorSlot->GetSize().Y > 0.0f ? CursorSlot->GetSize().Y : 28.0f;
			const float CursorX = FMath::Clamp(SignalPosition * TrackWidth - CursorW * 0.5f, 0.0f, TrackWidth - CursorW);
			CursorSlot->SetPosition(FVector2D(CursorX, CursorSlot->GetPosition().Y));
			CursorSlot->SetSize(FVector2D(CursorW, CursorH));
		}

		SignalCursorMarker->SetBrushColor(bInsideZone
			? FLinearColor(0.25f, 1.0f, 0.55f, 1.0f)
			: FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
	}
}

void UEchoHackingWidget::FinishSession(EEchoHackResult Result)
{
	if (!bSessionActive)
	{
		return;
	}

	bSessionActive = false;
	OnHackFinished.Broadcast(Result);
}
