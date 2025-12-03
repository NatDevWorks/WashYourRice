// Shows the loading widget and switches levels after a delay.

#include "LoadingGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ALoadingGameMode::ALoadingGameMode() {
	// Finds the loading widget Blueprint class at startup.
	// This loads WBP_LoadingScreen so it can be created at BeginPlay.
	static ConstructorHelpers::FClassFinder<UUserWidget> Find(
		TEXT("/Game/Ui/UserInterface/"
			 "WBP_LoadingScreen.WBP_LoadingScreen_C")
	);

	// If the widget Blueprint exists, store its class.
	if (Find.Succeeded())
		LoadingWidgetClass = Find.Class;
}

/* Runs when the Loading level begins.
   Creates the loading UI widget and places it on screen.
   Starts a timer that will later trigger the level switch. */
void ALoadingGameMode::BeginPlay() {
	Super::BeginPlay();

	// If the widget class was found, create the widget instance.
	if (LoadingWidgetClass) {
		// Creates the loading UI and attaches it to the viewport.
		UUserWidget* W = CreateWidget<UUserWidget>(
			GetWorld(), LoadingWidgetClass
		);
		if (W)
			W->AddToViewport(); // Displays the loading screen.
	}

	// Timer handle used for the delay before switching levels.
	FTimerHandle H;

	// Starts a countdown lasting LoadingDuration seconds.
	// When it completes, FinishLoading() will be called.
	GetWorld()->GetTimerManager().SetTimer(
		H, this, &ALoadingGameMode::FinishLoading,
		LoadingDuration, false
	);
}

/* Called after the loading delay.
   This function transitions from the loading level to MainGame. */
void ALoadingGameMode::FinishLoading() {
	// Opens the next map. "MainGame" must match the actual level name.
	UGameplayStatics::OpenLevel(
	this, FName(TEXT("/Game/Maps/MainMap"))
	);
}
