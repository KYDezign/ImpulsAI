#pragma once
#include "GameFramework/GameModeBase.h"
#include "MapMode.generated.h"
UCLASS()
class AMapMode : public AGameModeBase {
    GENERATED_BODY()
public:
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool ShowObject(const FString& Id);
private:
    UPROPERTY() TObjectPtr<class ACameraActor> Camera;
    FVector Pivot = FVector(2500,-1500,0);
    double Radius = 18400;
    double Yaw = 40;
    double Pitch = -43;
public:
    TSharedPtr<class SConstraintCanvas> Glass;
    bool GlobeView=false;
    void Navigate(double Horizontal, double Vertical, double Zoom);
    FString Pick(double X, double Y);
private:
    UPROPERTY() TObjectPtr<class UAtlasStore> Store;
    TSharedPtr<class SWebBrowser> Panel;
};
