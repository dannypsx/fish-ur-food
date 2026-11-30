#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NurseryHUD.generated.h"

UCLASS()
class NURSERYPREVIEW_API ANurseryHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawBar(float X, float Y, float Width, float Height, float Fraction,
        const FLinearColor& FillColor, const FString& Label);
    void DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact);
    void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color);
};
