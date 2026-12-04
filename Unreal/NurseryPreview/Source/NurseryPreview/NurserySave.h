#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NurseryTypes.h"
#include "NurserySave.generated.h"

UCLASS()
class NURSERYPREVIEW_API UNurserySaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY() int32 BestTimedScore = 0;
    UPROPERTY() bool bCoralHindCleared = false;
    UPROPERTY() bool bClownfishCleared = false;
    UPROPERTY() bool bMorayCleared = false;
    UPROPERTY() int32 TotalKills = 0;
    UPROPERTY() uint8 LastSpecies = 0;
    UPROPERTY() uint8 LastMode = 0;
    UPROPERTY() uint8 LastMap = 0;
    UPROPERTY() uint8 LastLanguage = 0;
    UPROPERTY() TArray<FName> KeybindNames;

    // AAA Hub Audio / Controls / Display Settings
    UPROPERTY() bool bSettingsInitialized = false;
    UPROPERTY() float MasterVolume = 1.0f;
    UPROPERTY() float AmbienceVolume = 0.85f;
    UPROPERTY() float SfxVolume = 0.90f;
    UPROPERTY() float MouseSensitivity = 1.0f;
    UPROPERTY() bool bInvertLookY = false;
    UPROPERTY() float BestSurvivalSeconds = 0.f;
    UPROPERTY() uint8 LastDifficulty = 1;
    UPROPERTY() bool bScreenShake = true;
    UPROPERTY() bool bHitStop = true;
    UPROPERTY() int32 GraphicsQuality = 2;
};
