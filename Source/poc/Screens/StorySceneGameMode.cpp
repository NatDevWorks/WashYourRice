#include "poc/Screens/StorySceneGameMode.h"

#include "GameFramework/PlayerController.h"
#include "poc/Screens/StorySceneWidget.h"
#include "poc/UI/UIResponsiveUtils.h"

AStorySceneGameMode::AStorySceneGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = APlayerController::StaticClass();
	InitialStoryText = FText::FromString(TEXT("You've met with a terrible fate, haven't you? The last time you ate rice, you forgot to wash it... Did you ever think about the consequences of doing that? You took a cheap shortcut so you could have more time to study for your Computer Science finals...Foolish. The entity has been watching you for a long time. It has been letting your transgressions slide, but this one is too far. You are using the gift of life too lightly, too carelessly. What if your rice was contaminated? What if you failed your finals? You should really live with more consideration. For this final transgression, the entity and us underlings will give you your due penance.  "
										   "You have ONE opportunity to gain forgiveness. If you can pass the entity's puzzles, you will be given a reward of sorts for each night. Combine all of the pieces, and you will be granted your key. This is your only warning. Prepare for a horrible night..."));
}

void AStorySceneGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, TEXT("StorySceneGameMode BeginPlay fired"));
	}
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}

	PC->bShowMouseCursor = true;
	PC->SetInputMode(FInputModeUIOnly());

	StoryWidgetInstance = CreateWidget<UStorySceneWidget>(PC, UStorySceneWidget::StaticClass());
	if (!StoryWidgetInstance)
	{
		return;
	}

	StoryWidgetInstance->SetInitialStoryText(InitialStoryText);
	StoryWidgetInstance->AddToViewport(9999);
	PocUIResponsive::ApplyUniformRootScale(StoryWidgetInstance, FVector2D(1920.f, 1080.f), 0.60f, 1.0f);
	PocUIResponsive::ApplyTextWrappingToTree(StoryWidgetInstance, 0.50f, 320.f, 1000.f, 18);
}
