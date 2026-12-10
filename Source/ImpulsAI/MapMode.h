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
    TSharedPtr<class SWidget> ReturnButton;
    UPROPERTY() TObjectPtr<class UAtlasStore> Store;
    TSharedPtr<class SWebBrowser> Panel;
};
