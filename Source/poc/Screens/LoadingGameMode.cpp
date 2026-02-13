#include "poc/Screens/LoadingGameMode.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/PlayerController.h"

ALoadingGameMode::ALoadingGameMode()
{
	static ConstructorHelpers::FClassFinder<UUserWidget> LoadingWidgetBP(TEXT("/Game/Widgets/WBP_Loading"));
	if (LoadingWidgetBP.Succeeded())
	{
		LoadingWidgetClass = LoadingWidgetBP.Class;
	}
}

void ALoadingGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PC)
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeUIOnly());
	}

	if (LoadingWidgetClass)
	{
		LoadingWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), LoadingWidgetClass);
		if (LoadingWidgetInstance)
		{
			LoadingWidgetInstance->AddToViewport(9999);
		}
	}
}
