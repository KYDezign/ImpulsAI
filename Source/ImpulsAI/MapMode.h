#pragma once
#include "GameFramework/GameModeBase.h"
#include "MapMode.generated.h"
UCLASS()
class AMapMode : public AGameModeBase {
    GENERATED_BODY()
public:
    virtual void StartPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() TObjectPtr<class UAtlasStore> Store;
    TSharedPtr<class SWebBrowser> Panel;
};
