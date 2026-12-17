#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EchoStealthHudWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UBorder;
class AEchoSecurityCamera;

/**
 * Operative stealth HUD showing player stance (Standing/Crouched/Sprinting)
 * and the highest active security-camera detection meter.
 */
UCLASS(Abstract)
class ECHOPROTOCOL_API UEchoStealthHudWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> StanceText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> DetectionStatusText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> DetectionBar;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UBorder> DetectionPanel;

private:
	void RefreshCameraCache();
	void UpdateStanceDisplay();
	void UpdateDetectionDisplay();

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AEchoSecurityCamera>> CachedCameras;
};
