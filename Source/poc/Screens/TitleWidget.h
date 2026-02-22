#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "TitleWidget.generated.h"

UCLASS()
class POC_API UTitleWidget : public UUserWidget {
    GENERATED_BODY()

public:

    virtual void NativeConstruct() override;
    
    UFUNCTION()
    void OnExitClicked();

    UFUNCTION()
    void OnExitSettingsClicked();

    UFUNCTION()
    void OnNewGameClicked();

    UFUNCTION()
    void OnLoadGameClicked();

    UFUNCTION()
    void OnSettingsClicked();

    UFUNCTION()
    void OnResolutionChanged(FString SelectedItem,
        ESelectInfo::Type SelectionType);

    UFUNCTION()
    void OnBrightnessChanged(float Value);


    UFUNCTION()
    void OnVolumeChanged(float Value);


    UFUNCTION()
    void OnResetDefault();

    UFUNCTION()
    void OnDifficultyBack();

    UFUNCTION()
    void OnTutorialClicked();
    
<<<<<<< HEAD
  
=======
>>>>>>> tutorial-safety
    UFUNCTION()
    void OnDifficultyEasy();

    UFUNCTION()
    void OnDifficultyNormal();

    UFUNCTION()
    void OnDifficultyHard();

public:

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UWidget* DifficultyOverlay;
    

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Easy;
    
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Normal;
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Hard;
    

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_DifficultyBack;

<<<<<<< HEAD
=======
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Tutorial;

>>>>>>> tutorial-safety
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* NewGameButton;
    
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* LoadGameButton;


    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* SettingGameButton;

  
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* ExitGameButton;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_Exit;


    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class UComboBoxString* ResolutionDropdown;

 
    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UWidget* SettingsOverlay;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class USlider* BrightnessSlider;

    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    class USlider* VolumeSlider;


    UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
    UButton* Btn_ResetDefault;
};
