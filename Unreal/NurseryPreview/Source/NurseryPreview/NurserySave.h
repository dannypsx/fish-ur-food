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
};
