#include "SettingsPanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/InputKeySelector.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/RichTextBlock.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/InputSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/SlateTypes.h"
#include "GenericPlatform/GenericApplication.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "poc/BryceCharacter.h"

namespace
{
	const TCHAR* SharedSettingsSection = TEXT("WashYourRice.Settings");

	bool ParseResolutionString(const FString& InText, FIntPoint& OutResolution)
	{
		FString Left;
		FString Right;

		if (!InText.Split(TEXT("x"), &Left, &Right) && !InText.Split(TEXT("X"), &Left, &Right))
		{
			return false;
		}

		OutResolution.X = FCString::Atoi(*Left);
		OutResolution.Y = FCString::Atoi(*Right);
		return OutResolution.X > 0 && OutResolution.Y > 0;
	}

	FString GetWindowModeLabel(EWindowMode::Type Mode)
	{
		switch (Mode)
		{
		case EWindowMode::Fullscreen:
			return TEXT("Fullscreen");
		case EWindowMode::WindowedFullscreen:
			return TEXT("Windowed Fullscreen");
		default:
			return TEXT("Windowed");
		}
	}


	FIntPoint GetDefaultDesktopResolution()
	{
		FDisplayMetrics DisplayMetrics;
		FDisplayMetrics::RebuildDisplayMetrics(DisplayMetrics);

		const FIntPoint Primary(DisplayMetrics.PrimaryDisplayWidth, DisplayMetrics.PrimaryDisplayHeight);
		if (Primary.X > 0 && Primary.Y > 0)
		{
			return Primary;
		}

		return FIntPoint(1920, 1080);
	}
	static void ApplyPerformanceBudgetSettings(UGameUserSettings* Settings, int32 OverallQualityLevel)
	{
		if (!Settings)
		{
			return;
		}

		const int32 ClampedLevel = FMath::Clamp(OverallQualityLevel, 0, 3);
		const float ScreenPercentage = (ClampedLevel <= 0) ? 70.f : (ClampedLevel == 1 ? 85.f : 100.f);
		const float FrameRateLimit = (ClampedLevel <= 1) ? 60.f : (ClampedLevel == 2 ? 90.f : 120.f);

		Settings->SetOverallScalabilityLevel(ClampedLevel);
		Settings->SetResolutionScaleValueEx(ScreenPercentage);
		Settings->SetFrameRateLimit(FrameRateLimit);
		Settings->SetVSyncEnabled(true);
		Settings->SetDynamicResolutionEnabled(false);
	}

	bool ParseWindowModeLabel(const FString& InText, EWindowMode::Type& OutMode)
	{
		if (InText.Equals(TEXT("Fullscreen"), ESearchCase::IgnoreCase))
		{
			OutMode = EWindowMode::Fullscreen;
			return true;
		}
		if (InText.Equals(TEXT("Windowed Fullscreen"), ESearchCase::IgnoreCase))
		{
			OutMode = EWindowMode::WindowedFullscreen;
			return true;
		}
		if (InText.Equals(TEXT("Windowed"), ESearchCase::IgnoreCase))
		{
			OutMode = EWindowMode::Windowed;
			return true;
		}
		return false;
	}

	float LoadSharedFloat(const TCHAR* Key, float DefaultValue)
	{
		float Value = DefaultValue;
		if (GConfig)
		{
			GConfig->GetFloat(SharedSettingsSection, Key, Value, GGameUserSettingsIni);
		}
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}

	void SaveSharedFloat(const TCHAR* Key, float Value)
	{
		if (GConfig)
		{
			GConfig->SetFloat(SharedSettingsSection, Key, FMath::Clamp(Value, 0.0f, 1.0f), GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	int32 LoadSharedInt(const TCHAR* Key, int32 DefaultValue)
	{
		int32 Value = DefaultValue;
		if (GConfig)
		{
			GConfig->GetInt(SharedSettingsSection, Key, Value, GGameUserSettingsIni);
		}
		return Value;
	}

	void SaveSharedInt(const TCHAR* Key, int32 Value)
	{
		if (GConfig)
		{
			GConfig->SetInt(SharedSettingsSection, Key, Value, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	FString GetQualityLabel(int32 Level)
	{
		switch (Level)
		{
		case 0:
			return TEXT("Low");
		case 1:
			return TEXT("Medium");
		case 3:
			return TEXT("Epic");
		case 2:
		default:
			return TEXT("High");
		}
	}
}

void USettingsPanelWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BuildSharedSettingsPanel();
}

void USettingsPanelWidget::BuildSharedSettingsPanel()
{
	if (!SettingsContentHost || !SettingsFooterHost || !WidgetTree)
	{
		return;
	}
	/*
	if (SettingsTitle)
	{
		SettingsTitle->SetText(FText::FromString(TEXT("Settings")));

		FSlateFontInfo Font = SettingsTitle->GetFont();
		Font.Size = 32;
		SettingsTitle->SetFont(Font);
	}
	*/
	
	SettingsContentHost->ClearChildren();
	SettingsFooterHost->ClearChildren();
	ResolutionDropdown = nullptr;
	WindowModeDropdown = nullptr;
	BrightnessSlider = nullptr;
	VolumeSlider = nullptr;
	Btn_ResetDefault = nullptr;

	auto MakeText = [this](const FString& InText, int32 FontSize, const FLinearColor& Color) -> UTextBlock*
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(InText));
		Text->SetAutoWrapText(true);
		Text->SetColorAndOpacity(Color);

		FSlateFontInfo Font = Text->GetFont();
		Font.Size = FontSize;
		Text->SetFont(Font);
		return Text;
	};

	auto StyleDarkComboBox = [](UComboBoxString* Combo)
	{
		if (!Combo)
		{
			return;
		}
	};

	auto StyleKeySelector = [](UInputKeySelector* Selector)
	{
		if (!Selector)
		{
			return;
		}

		FTextBlockStyle TextStyle = Selector->GetTextStyle();
		TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		Selector->SetTextStyle(TextStyle);
		Selector->SetMargin(FMargin(12.f, 6.f));
	};

	auto AddComboRow = [this, &MakeText, &StyleDarkComboBox](const FString& LabelText, const TCHAR* RowName, const TCHAR* ComboName, float WidthOverride) -> UComboBoxString*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		if (UVerticalBoxSlot* VBoxSlot = SettingsContentHost->AddChildToVerticalBox(Row))
		{
			VBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UTextBlock* Label = MakeText(LabelText, 18, FLinearColor::White);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SizeBox->SetWidthOverride(WidthOverride);

		UComboBoxString* Combo = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), ComboName);
		StyleDarkComboBox(Combo);
		SizeBox->SetContent(Combo);

		if (UHorizontalBoxSlot* ControlSlot = Row->AddChildToHorizontalBox(SizeBox))
		{
			ControlSlot->SetHorizontalAlignment(HAlign_Right);
		}

		return Combo;
	};

	auto AddSliderRow = [this, &MakeText](const FString& LabelText, const TCHAR* RowName, const TCHAR* SliderName, float WidthOverride, float BottomPadding = 12.f) -> USlider*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		if (UVerticalBoxSlot* VBoxSlot = SettingsContentHost->AddChildToVerticalBox(Row))
		{
			VBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, BottomPadding));
		}

		UTextBlock* Label = MakeText(LabelText, 18, FLinearColor::White);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SizeBox->SetWidthOverride(WidthOverride);

		USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), SliderName);
		Slider->SetStepSize(0.01f);
		SizeBox->SetContent(Slider);

		if (UHorizontalBoxSlot* ControlSlot = Row->AddChildToHorizontalBox(SizeBox))
		{
			ControlSlot->SetHorizontalAlignment(HAlign_Right);
		}

		return Slider;
	};

	auto AddKeySelectorRow = [this, &MakeText, &StyleKeySelector](const FString& LabelText, const TCHAR* RowName, const TCHAR* SelectorName) -> UInputKeySelector*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), RowName);
		if (UVerticalBoxSlot* VBoxSlot = SettingsContentHost->AddChildToVerticalBox(Row))
		{
			VBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UTextBlock* Label = MakeText(LabelText, 18, FLinearColor::White);
		if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label))
		{
			LabelSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		USizeBox* SelectorSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SelectorSizeBox->SetWidthOverride(220.f);

		UInputKeySelector* Selector = WidgetTree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass(), SelectorName);
		Selector->SetAllowGamepadKeys(false);
		Selector->SetAllowModifierKeys(false);
		Selector->SetKeySelectionText(FText::FromString(TEXT("Press a key...")));
		Selector->SetNoKeySpecifiedText(FText::FromString(TEXT("Unbound")));
		StyleKeySelector(Selector);
		SelectorSizeBox->SetContent(Selector);

		if (UHorizontalBoxSlot* ControlSlot = Row->AddChildToHorizontalBox(SelectorSizeBox))
		{
			ControlSlot->SetHorizontalAlignment(HAlign_Right);
		}

		return Selector;
	};

	UTextBlock* GraphicsHeader = MakeText(TEXT("Graphics"), 24, FLinearColor::White);
	if (UVerticalBoxSlot* VBoxSlot = SettingsContentHost->AddChildToVerticalBox(GraphicsHeader))
	{
		VBoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}

	ResolutionDropdown = AddComboRow(TEXT("Resolution"), TEXT("ResolutionRow_Runtime"), TEXT("ResolutionDropdown_Runtime"), 300.f);
	WindowModeDropdown = AddComboRow(TEXT("Window Mode"), TEXT("WindowModeRow_Runtime"), TEXT("WindowModeDropdown_Runtime"), 300.f);
	QualityDropdown = AddComboRow(TEXT("Graphics Quality"), TEXT("QualityRow_Runtime"), TEXT("QualityDropdown_Runtime"), 300.f);
	BrightnessSlider = AddSliderRow(TEXT("Brightness"), TEXT("BrightnessRow_Runtime"), TEXT("BrightnessSlider_Runtime"), 220.f);
	VolumeSlider = AddSliderRow(TEXT("Master Volume"), TEXT("VolumeRow_Runtime"), TEXT("VolumeSlider_Runtime"), 220.f, 18.f);

	ResolutionDropdown->AddOption(TEXT("1280x720"));
	ResolutionDropdown->AddOption(TEXT("1600x900"));
	ResolutionDropdown->AddOption(TEXT("1920x1080"));
	ResolutionDropdown->AddOption(TEXT("2560x1440"));
	ResolutionDropdown->AddOption(TEXT("3840x2160"));

	WindowModeDropdown->AddOption(TEXT("Fullscreen"));
	WindowModeDropdown->AddOption(TEXT("Windowed Fullscreen"));
	WindowModeDropdown->AddOption(TEXT("Windowed"));

	QualityDropdown->AddOption(TEXT("Low"));
	QualityDropdown->AddOption(TEXT("Medium"));
	QualityDropdown->AddOption(TEXT("High"));
	QualityDropdown->AddOption(TEXT("Epic"));

	UTextBlock* ControlsHeader = MakeText(TEXT("Key Bindings"), 24, FLinearColor::White);
	if (UVerticalBoxSlot* VBoxSlot = SettingsContentHost->AddChildToVerticalBox(ControlsHeader))
	{
		VBoxSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 12.f));
	}
	
	UInputKeySelector* InteractSelector = AddKeySelectorRow(TEXT("Interact"), TEXT("InteractRow_Runtime"), TEXT("InteractSelector_Runtime"));
	UInputKeySelector* InventorySelector = AddKeySelectorRow(TEXT("Inventory"), TEXT("InventoryRow_Runtime"), TEXT("InventorySelector_Runtime"));
	UInputKeySelector* ForwardSelector = AddKeySelectorRow(TEXT("Look Forward"), TEXT("ForwardRow_Runtime"), TEXT("ForwardSelector_Runtime"));
	UInputKeySelector* BackSelector = AddKeySelectorRow(TEXT("Look Back"), TEXT("BackRow_Runtime"), TEXT("BackSelector_Runtime"));
	UInputKeySelector* LeftSelector = AddKeySelectorRow(TEXT("Look Left"), TEXT("LeftRow_Runtime"), TEXT("LeftSelector_Runtime"));
	UInputKeySelector* RightSelector = AddKeySelectorRow(TEXT("Look Right"), TEXT("RightRow_Runtime"), TEXT("RightSelector_Runtime"));
	
	InteractSelector->SetSelectedKey(GetCurrentActionChord(TEXT("Interact")));
	InventorySelector->SetSelectedKey(GetCurrentActionChord(TEXT("ToggleInventory")));
	ForwardSelector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceForward")));
	BackSelector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceBack")));
	LeftSelector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceLeft")));
	RightSelector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceRight")));
	
	InteractSelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnInteractKeySelected);
	InventorySelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnInventoryKeySelected);
	ForwardSelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnMoveForwardKeySelected);
	BackSelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnMoveBackKeySelected);
	LeftSelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnMoveLeftKeySelected);
	RightSelector->OnKeySelected.AddDynamic(this, &USettingsPanelWidget::OnMoveRightKeySelected);

	USizeBox* ResetButtonSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ResetButtonSizeBox_Runtime"));
	ResetButtonSizeBox->SetWidthOverride(300.f);

	Btn_ResetDefault = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_ResetDefault_Runtime"));
	Btn_ResetDefault->SetBackgroundColor(FLinearColor(0.85f, 0.85f, 0.85f, 1.f));
	ResetButtonSizeBox->SetContent(Btn_ResetDefault);

	if (UHorizontalBoxSlot* FooterSlot = SettingsFooterHost->AddChildToHorizontalBox(ResetButtonSizeBox))
	{
		FooterSlot->SetHorizontalAlignment(HAlign_Right);
	}

	UTextBlock* ResetLabel = MakeText(TEXT("Reset to Default"), 18, FLinearColor::Black);
	Btn_ResetDefault->AddChild(ResetLabel);

	bSyncingSharedSettings = true;

	FString SelectedResolution = TEXT("1920x1080");
	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			const FIntPoint CurrentResolution = UserSettings->GetScreenResolution();
			if (CurrentResolution.X > 0 && CurrentResolution.Y > 0)
			{
				SelectedResolution = FString::Printf(TEXT("%dx%d"), CurrentResolution.X, CurrentResolution.Y);
			}
		}
	}

	if (ResolutionDropdown->FindOptionIndex(SelectedResolution) == INDEX_NONE)
	{
		ResolutionDropdown->AddOption(SelectedResolution);
	}

	ResolutionDropdown->SetSelectedOption(SelectedResolution);
	BrightnessSlider->SetValue(LoadSharedFloat(TEXT("Brightness"), 0.5f));
	VolumeSlider->SetValue(LoadSharedFloat(TEXT("Volume"), 0.75f));

	FString SelectedWindowMode = TEXT("Fullscreen");
	int32 SelectedQualityLevel = 2;

	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->LoadSettings(false);
			ApplyPerformanceBudgetSettings(UserSettings, UserSettings->GetOverallScalabilityLevel());
			UserSettings->ApplySettings(false);
			SelectedWindowMode = GetWindowModeLabel(UserSettings->GetFullscreenMode());
			SelectedQualityLevel = UserSettings->GetOverallScalabilityLevel();
		}
	}

	SelectedQualityLevel = FMath::Clamp(LoadSharedInt(TEXT("GraphicsQuality"), SelectedQualityLevel), 0, 3);
	WindowModeDropdown->SetSelectedOption(SelectedWindowMode);
	QualityDropdown->SetSelectedOption(GetQualityLabel(SelectedQualityLevel));

	bSyncingSharedSettings = false;

	ApplyBrightnessSetting(BrightnessSlider->GetValue());
	ApplyVolumeSetting(VolumeSlider->GetValue());

	ResolutionDropdown->OnSelectionChanged.Clear();
	ResolutionDropdown->OnSelectionChanged.AddDynamic(this, &USettingsPanelWidget::OnSharedResolutionChanged);
	WindowModeDropdown->OnSelectionChanged.Clear();
	WindowModeDropdown->OnSelectionChanged.AddDynamic(this, &USettingsPanelWidget::OnSharedWindowModeChanged);
	QualityDropdown->OnSelectionChanged.Clear();
	QualityDropdown->OnSelectionChanged.AddDynamic(this, &USettingsPanelWidget::OnSharedQualityChanged);
	BrightnessSlider->OnValueChanged.Clear();
	BrightnessSlider->OnValueChanged.AddDynamic(this, &USettingsPanelWidget::OnSharedBrightnessChanged);
	VolumeSlider->OnValueChanged.Clear();
	VolumeSlider->OnValueChanged.AddDynamic(this, &USettingsPanelWidget::OnSharedVolumeChanged);
	Btn_ResetDefault->OnClicked.Clear();
	Btn_ResetDefault->OnClicked.AddDynamic(this, &USettingsPanelWidget::OnSharedResetDefault);
}

void USettingsPanelWidget::ApplyBrightnessSetting(float Value)
{
	const float Gamma = FMath::Lerp(0.5f, 1.5f, Value);
	const FString Command = FString::Printf(TEXT("r.gamma %s"), *FString::SanitizeFloat(Gamma));
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

void USettingsPanelWidget::ApplyVolumeSetting(float Value)
{
	const float ClampedValue = FMath::Clamp(Value, 0.0f, 1.0f);
	const float AppliedVolume = ClampedValue;

	if (!MasterSoundMix)
	{
		MasterSoundMix = NewObject<USoundMix>(this, TEXT("RuntimeMasterVolumeSoundMix"));
	}

	if (!MasterSoundClass)
	{
		MasterSoundClass = LoadObject<USoundClass>(nullptr, TEXT("/Engine/EngineSounds/Master.Master"));
	}

	if (!MasterSoundMix || !MasterSoundClass)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[SettingsPanelWidget] MasterSoundMix or MasterSoundClass is missing; C++ sounds will still read the saved volume directly.")
		);
		return;
	}

	UGameplayStatics::PushSoundMixModifier(this, MasterSoundMix);

	UGameplayStatics::SetSoundMixClassOverride(
		this,
		MasterSoundMix,
		MasterSoundClass,
		AppliedVolume,
		1.0f,
		0.0f,
		true
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("[SettingsPanelWidget] Applied master volume: %f (requested: %f)"),
		AppliedVolume,
		ClampedValue
	);
}

FInputChord USettingsPanelWidget::GetCurrentActionChord(FName ActionName) const
{
	const UInputSettings* Settings = UInputSettings::GetInputSettings();
	if (!Settings)
	{
		return FInputChord();
	}

	TArray<FInputActionKeyMapping> Mappings;
	Settings->GetActionMappingByName(ActionName, Mappings);
	if (Mappings.Num() == 0)
	{
		return FInputChord();
	}

	const FInputActionKeyMapping& Mapping = Mappings[0];
	return FInputChord(Mapping.Key, Mapping.bShift, Mapping.bCtrl, Mapping.bAlt, Mapping.bCmd);
}

void USettingsPanelWidget::RefreshRuntimeInputHints()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (ABryceCharacter* Bryce = PC ? Cast<ABryceCharacter>(PC->GetPawn()) : nullptr)
		{
			Bryce->RefreshInputHintVisuals();
		}
	}
}

void USettingsPanelWidget::ApplyActionRebind(FName ActionName, const FInputChord& SelectedKey)
{
	if (!SelectedKey.IsValidChord())
	{
		return;
	}

	UInputSettings* Settings = UInputSettings::GetInputSettings();
	if (!Settings)
	{
		return;
	}

	TArray<FInputActionKeyMapping> ConflictingMappings;
	for (const FInputActionKeyMapping& Mapping : Settings->GetActionMappings())
	{
		const bool bMatchesSelectedChord =
			Mapping.Key == SelectedKey.Key &&
			Mapping.bShift == SelectedKey.bShift &&
			Mapping.bCtrl == SelectedKey.bCtrl &&
			Mapping.bAlt == SelectedKey.bAlt &&
			Mapping.bCmd == SelectedKey.bCmd;

		if (bMatchesSelectedChord && Mapping.ActionName != ActionName)
		{
			ConflictingMappings.Add(Mapping);
		}
	}

	for (const FInputActionKeyMapping& Mapping : ConflictingMappings)
	{
		Settings->RemoveActionMapping(Mapping, false);
	}

	TArray<FInputActionKeyMapping> ExistingMappings;
	Settings->GetActionMappingByName(ActionName, ExistingMappings);

	for (const FInputActionKeyMapping& Mapping : ExistingMappings)
	{
		Settings->RemoveActionMapping(Mapping, false);
	}

	FInputActionKeyMapping NewMapping;
	NewMapping.ActionName = ActionName;
	NewMapping.Key = SelectedKey.Key;
	NewMapping.bShift = SelectedKey.bShift;
	NewMapping.bCtrl = SelectedKey.bCtrl;
	NewMapping.bAlt = SelectedKey.bAlt;
	NewMapping.bCmd = SelectedKey.bCmd;

	Settings->AddActionMapping(NewMapping, false);
	Settings->SaveKeyMappings();
	Settings->ForceRebuildKeymaps();

	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("InteractSelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("Interact")));
	}
	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("InventorySelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("ToggleInventory")));
	}
	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("ForwardSelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceForward")));
	}
	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("BackSelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceBack")));
	}
	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("LeftSelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceLeft")));
	}
	if (UInputKeySelector* Selector = Cast<UInputKeySelector>(WidgetTree ? WidgetTree->FindWidget(TEXT("RightSelector_Runtime")) : nullptr))
	{
		Selector->SetSelectedKey(GetCurrentActionChord(TEXT("FaceRight")));
	}

	RefreshRuntimeInputHints();
}

void USettingsPanelWidget::ResetKeybindsToDefault()
{
	ApplyActionRebind(TEXT("TogglePhone"), FInputChord(EKeys::Tab));
	ApplyActionRebind(TEXT("Interact"), FInputChord(EKeys::E));
	ApplyActionRebind(TEXT("ToggleInventory"), FInputChord(EKeys::I));
	ApplyActionRebind(TEXT("FaceForward"), FInputChord(EKeys::W));
	ApplyActionRebind(TEXT("FaceBack"), FInputChord(EKeys::S));
	ApplyActionRebind(TEXT("FaceLeft"), FInputChord(EKeys::A));
	ApplyActionRebind(TEXT("FaceRight"), FInputChord(EKeys::D));
}

void USettingsPanelWidget::OnSharedResolutionChanged(FString Sel, ESelectInfo::Type Type)
{
	if (bSyncingSharedSettings)
	{
		return;
	}

	FIntPoint ParsedResolution;
	if (!ParseResolutionString(Sel, ParsedResolution))
	{
		return;
	}

	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->SetScreenResolution(ParsedResolution);
			UserSettings->ApplyResolutionSettings(false);
			UserSettings->SaveSettings();
			return;
		}
	}

	const FString Command = FString::Printf(TEXT("r.SetRes %dx%df"), ParsedResolution.X, ParsedResolution.Y);
	UKismetSystemLibrary::ExecuteConsoleCommand(this, Command);
}

void USettingsPanelWidget::OnSharedWindowModeChanged(FString Sel, ESelectInfo::Type Type)
{
	if (bSyncingSharedSettings)
	{
		return;
	}

	if (!GEngine)
	{
		return;
	}

	if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
	{
		EWindowMode::Type Mode;
		if (ParseWindowModeLabel(Sel, Mode))
		{
			UserSettings->SetFullscreenMode(Mode);
			UserSettings->ApplySettings(false);
			UserSettings->SaveSettings();
		}
	}
}

void USettingsPanelWidget::OnSharedQualityChanged(FString Sel, ESelectInfo::Type Type)
{
	if (bSyncingSharedSettings)
	{
		return;
	}

	if (!GEngine)
	{
		return;
	}

	if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
	{
		int32 Level = 2;

		if (Sel == TEXT("Low"))
		{
			Level = 0;
		}
		else if (Sel == TEXT("Medium"))
		{
			Level = 1;
		}
		else if (Sel == TEXT("High"))
		{
			Level = 2;
		}
		else if (Sel == TEXT("Epic"))
		{
			Level = 3;
		}

		UserSettings->SetOverallScalabilityLevel(Level);
		UserSettings->ApplySettings(false);
		UserSettings->SaveSettings();
		SaveSharedInt(TEXT("GraphicsQuality"), Level);
	}
}

void USettingsPanelWidget::OnSharedBrightnessChanged(float Value)
{
	if (bSyncingSharedSettings)
	{
		return;
	}

	SaveSharedFloat(TEXT("Brightness"), Value);
	ApplyBrightnessSetting(Value);
}

void USettingsPanelWidget::OnSharedVolumeChanged(float Value)
{
	if (bSyncingSharedSettings)
	{
		return;
	}

	SaveSharedFloat(TEXT("Volume"), Value);
	ApplyVolumeSetting(Value);
}

void USettingsPanelWidget::OnSharedResetDefault()
{
	const FIntPoint DefaultResolution(1920, 1080);
	const FString DefaultResolutionText = FString::Printf(TEXT("%dx%d"), DefaultResolution.X, DefaultResolution.Y);
	const FString DefaultWindowModeText = TEXT("Fullscreen");
	const FString DefaultQualityText = TEXT("High");

	if (GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			UserSettings->LoadSettings(false);
			UserSettings->SetScreenResolution(DefaultResolution);
			UserSettings->SetFullscreenMode(EWindowMode::Fullscreen);
			ApplyPerformanceBudgetSettings(UserSettings, 2);
			UserSettings->ApplySettings(false);
			UserSettings->ApplyResolutionSettings(false);
			UserSettings->SaveSettings();
		}
	}

	SaveSharedInt(TEXT("GraphicsQuality"), 2);
	SaveSharedFloat(TEXT("Brightness"), 0.5f);
	SaveSharedFloat(TEXT("Volume"), 0.75f);
	ResetKeybindsToDefault();

	bSyncingSharedSettings = true;
	if (WindowModeDropdown)
	{
		WindowModeDropdown->SetSelectedOption(DefaultWindowModeText);
	}
	if (ResolutionDropdown)
	{
		if (ResolutionDropdown->FindOptionIndex(DefaultResolutionText) == INDEX_NONE)
		{
			ResolutionDropdown->AddOption(DefaultResolutionText);
		}
		ResolutionDropdown->SetSelectedOption(DefaultResolutionText);
	}
	if (BrightnessSlider)
	{
		BrightnessSlider->SetValue(0.5f);
	}
	if (VolumeSlider)
	{
		VolumeSlider->SetValue(0.75f);
	}
	if (QualityDropdown)
	{
		QualityDropdown->SetSelectedOption(DefaultQualityText);
	}
	bSyncingSharedSettings = false;

	ApplyBrightnessSetting(0.5f);
	ApplyVolumeSetting(0.75f);
	BuildSharedSettingsPanel();
}

void USettingsPanelWidget::OnInteractKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("Interact"), SelectedKey);
}

void USettingsPanelWidget::OnPhoneKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("TogglePhone"), SelectedKey);
}

void USettingsPanelWidget::OnInventoryKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("ToggleInventory"), SelectedKey);
}

void USettingsPanelWidget::OnMoveForwardKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("FaceForward"), SelectedKey);
}

void USettingsPanelWidget::OnMoveBackKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("FaceBack"), SelectedKey);
}

void USettingsPanelWidget::OnMoveLeftKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("FaceLeft"), SelectedKey);
}

void USettingsPanelWidget::OnMoveRightKeySelected(FInputChord SelectedKey)
{
	ApplyActionRebind(TEXT("FaceRight"), SelectedKey);
}
