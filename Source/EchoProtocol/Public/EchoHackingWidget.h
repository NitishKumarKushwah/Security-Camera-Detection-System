#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EchoHackingWidget.generated.h"

class UTextBlock;
class UProgressBar;
class UButton;
class UBorder;

UENUM(BlueprintType)
enum class EEchoHackResult : uint8
{
	Success UMETA(DisplayName = "Success"),
	Failed UMETA(DisplayName = "Failed"),
	Aborted UMETA(DisplayName = "Aborted")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHackFinishedSignature, EEchoHackResult, Result);

/**
 * Interactive signal-calibration hacking widget for security terminals.
 * Press Space/Enter (or click Inject) while the oscillating signal is inside the target zone.
 */
UCLASS(Abstract)
class ECHOPROTOCOL_API UEchoHackingWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UEchoHackingWidget(const FObjectInitializer& ObjectInitializer);

	/** Configures and starts a new hacking session. */
	UFUNCTION(BlueprintCallable, Category = "Hacking")
	void InitializeHack(const FText& InTerminalTitle, int32 InRequiredStages, float InSweepSpeed, float InTargetZoneWidth, int32 InMaxAttempts);

	/** Evaluates whether the current signal position lies inside the target window. */
	UFUNCTION(BlueprintCallable, Category = "Hacking")
	void AttemptInject();

	/** Cancels the hacking session without triggering a lockout penalty. */
	UFUNCTION(BlueprintCallable, Category = "Hacking")
	void AbortHacking();

	UPROPERTY(BlueprintAssignable, Category = "Hacking")
	FOnHackFinishedSignature OnHackFinished;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> StageText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> AttemptsText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> SignalBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> InjectButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> AbortButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> TargetZoneMarker;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> SignalCursorMarker;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> StageProgressBar;

private:
	void RollNextTargetZone();
	void RefreshStaticLabels();
	void UpdateGaugeVisuals();
	void FinishSession(EEchoHackResult Result);

	UFUNCTION()
	void HandleInjectClicked();

	UFUNCTION()
	void HandleAbortClicked();

	FText TerminalTitle;
	int32 RequiredStages = 3;
	int32 CurrentStage = 1;
	int32 RemainingAttempts = 3;
	int32 MaxAttempts = 3;

	float SweepSpeed = 1.25f;
	float TargetZoneWidth = 0.24f;
	float TargetMin = 0.35f;
	float TargetMax = 0.59f;

	float SignalPosition = 0.0f;
	float SweepDirection = 1.0f;
	float FeedbackFlashTimer = 0.0f;
	bool bLastFlashWasError = false;
	bool bSessionActive = false;
};
