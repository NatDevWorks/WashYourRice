// Implements logic for showing the loading widget and switching levels after a delay.

#include "Screens/LoadingGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ALoadingGameMode::ALoadingGameMode()
{
	// Loads the loading screen widget blueprint class from content
	static ConstructorHelpers::FClassFinder<UUserWidget> WidgetFinder(
		TEXT("/Game/Ui/UserInterface/WBP_LoadingScreen.WBP_LoadingScreen_C")
	);

	if (WidgetFinder.Succeeded())
	{
		LoadingWidgetClass = WidgetFinder.Class;
	}
}

void ALoadingGameMode::BeginPlay()
{
	// Runs when the Loading Screen level begins
	Super::BeginPlay();

	// Creates and displays the loading screen widget
	if (LoadingWidgetClass)
	{
		UUserWidget* Widget = CreateWidget<UUserWidget>(GetWorld(), LoadingWidgetClass);
		if (Widget)
		{
			Widget->AddToViewport();
		}
	}

	// Starts a timer that waits LoadingDuration seconds before calling FinishLoading
	FTimerHandle TimerHandle;
	GetWorld()->GetTimerManager().SetTimer(
		TimerHandle,
		this,
		&ALoadingGameMode::FinishLoading,
		LoadingDuration,
		false
	);
}

void ALoadingGameMode::FinishLoading()
{
	// Opens the target level after the loading time has passed
	UGameplayStatics::OpenLevel(this, FName(TEXT("MainGame")));
}
