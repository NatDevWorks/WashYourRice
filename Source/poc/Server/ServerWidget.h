// ServerWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ServerWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UButton;
class UTextBlock;

/** Simple server rack UI: one Connect button. Used for USB plug-in puzzle. */
UCLASS()
class POC_API UServerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UServerWidget(const FObjectInitializer& ObjectInitializer);
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION(BlueprintCallable)
	void CloseServer();

	DECLARE_MULTICAST_DELEGATE(FOnServerClosed);
	FOnServerClosed OnServerClosed;

	/** Broadcast when the user clicks Connect (for puzzle logic). */
	DECLARE_MULTICAST_DELEGATE(FOnConnectClicked);
	FOnConnectClicked OnConnectClicked;

	static FLinearColor Hex(const FString& HexStr);

private:
	// Color palette: 727272, B19B37, 6D0202, 3D1717
	FLinearColor ColorBg;      // 3D1717 dark red/brown
	FLinearColor ColorPanel;    // 727272 gray
	FLinearColor ColorAccent;   // B19B37 gold
	FLinearColor ColorButton;  // 6D0202 red

	UPROPERTY() UCanvasPanel* RootCanvas = nullptr;
	UPROPERTY() UBorder* PanelBorder = nullptr;
	UPROPERTY() UButton* ConnectButton = nullptr;
	UPROPERTY() UTextBlock* ConnectButtonLabel = nullptr;

	UFUNCTION() void OnConnectClickedHandler();
};
