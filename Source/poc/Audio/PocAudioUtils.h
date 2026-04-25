#pragma once

#include "CoreMinimal.h"
#include "Misc/ConfigCacheIni.h"

namespace PocAudioUtils
{
	inline float GetSavedMasterVolume(float DefaultValue = 0.75f)
	{
		float Value = DefaultValue;
		if (GConfig)
		{
			GConfig->GetFloat(TEXT("WashYourRice.Settings"), TEXT("Volume"), Value, GGameUserSettingsIni);
		}
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}

	inline bool IsMasterVolumeMuted()
	{
		return GetSavedMasterVolume() <= KINDA_SMALL_NUMBER;
	}

	inline float ScaleByMasterVolume(float VolumeMultiplier)
	{
		if (IsMasterVolumeMuted())
		{
			return 0.0f;
		}

		return FMath::Max(0.0f, VolumeMultiplier) * GetSavedMasterVolume();
	}
}
