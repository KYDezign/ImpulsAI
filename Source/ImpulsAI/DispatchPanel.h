#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StreamHUD.h"
#include "GoalBoard.h"
#include "DispatchPanel.generated.h"

class UDispatchSession;
class UVerticalBox;
class UWidgetInteractionComponent;
class UWidgetComponent;
class ACameraActor;

UCLASS(Abstract, Blueprintable)
class UDispatchWidget : public UUserWidget {
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Style")
    FLinearColor Surface = StreamHUD::Surface;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Style")
    FLinearColor Ink = StreamHUD::Ink;
    UPROPERTY(BlueprintReadOnly,Category="Data")
    TObjectPtr<UDispatchSession> Session;
    class UTextBlock* Label(const FString& Text, int32 Size);
};

UCLASS(Blueprintable)
class UDispatchAction : public UDispatchWidget {
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly,Category="Data") FString ActionId;
    UFUNCTION(BlueprintCallable,Category="CDS") void ActivateAction();
    void Configure(UDispatchSession* Owner,const FString& Id,const FString& Caption);
};

UCLASS(Blueprintable)
class UDispatchPanel : public UDispatchWidget {
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly,Category="Components") TSubclassOf<UDispatchAction> ActionClass;
    virtual void NativeOnInitialized() override;
    void Refresh();
    UFUNCTION() void EditGoal(const FText& Text);
private:
    UPROPERTY() TObjectPtr<UVerticalBox> Body;
    UPROPERTY() TObjectPtr<class UHorizontalBox> MetricsBar;
    UPROPERTY() TObjectPtr<UVerticalBox> Inspector;
    UPROPERTY() TObjectPtr<class UCanvasPanelSlot> NavLayout;
    UPROPERTY() TObjectPtr<class UBackgroundBlur> MetricsFrame;
    UPROPERTY() TObjectPtr<class UBackgroundBlur> DetailFrame;
    void AddAction(const FString& Id,const FString& Caption);
};

UCLASS(BlueprintType)
class UDispatchSession : public UObject {
    GENERATED_BODY()
public:
    void Start(APlayerController* Player,ACameraActor* Camera);
    void Finish();
    UFUNCTION(BlueprintCallable,Category="CDS") void Execute(const FString& Id);
    UFUNCTION(BlueprintCallable,Category="CDS") void Trigger(bool Down);
    UPROPERTY(BlueprintReadOnly,Category="CDS") FString Group;
    UPROPERTY(BlueprintReadOnly,Category="CDS") FString Selection;
    UPROPERTY(BlueprintReadOnly,Category="CDS") bool Spatial=false;
    UPROPERTY(BlueprintReadOnly,Category="CDS") bool Routes=true;
    UPROPERTY(BlueprintReadOnly,Category="CDS") int32 Page=0;
    TMap<FString,TArray<TWeakObjectPtr<AActor>>> Members;
    TArray<TWeakObjectPtr<AActor>> Entries;
    FString Caption(AActor* Actor) const;
    FDispatchDomain Domain;
    FBoardSpec Board;
    FBoardPlan BoardView;
    FString BoardNotice,GoalDraft;
    int32 BoardMenu=0,BoardSection=0;
    bool BoardOpen=false,BoardDrill=false;
    FString ObjectId;
    int32 Section=INDEX_NONE,Chain=INDEX_NONE,Stage=0;
    bool Fleet=false,Products=false;
private:
    UPROPERTY() TObjectPtr<APlayerController> PC;
    UPROPERTY() TObjectPtr<ACameraActor> View;
    UPROPERTY() TObjectPtr<UDispatchPanel> Panel;
    UPROPERTY() TObjectPtr<UWidgetComponent> Plane;
    UPROPERTY() TObjectPtr<UWidgetInteractionComponent> Pointer;
    TSharedPtr<class FPlantTraffic> Traffic;
    FTimerHandle TrafficTimer,BoardTimer;
    FDateTime SnapshotStamp;
    void ObserveSnapshot();
    TSet<TWeakObjectPtr<AActor>> Suppressed;
    void Display(bool InWorld);
    void Frame(const FBox& Bounds);
    void SelectGroup(const FString& Key);
    void Click();
    void Release();
    void Back();
    void Check();
};
