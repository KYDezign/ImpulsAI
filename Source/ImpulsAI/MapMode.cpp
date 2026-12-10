#include "MapMode.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "AtlasStore.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "SWebBrowser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
void AMapMode::StartPlay() {
    Super::StartPlay();
    auto* Viewport = GetGameInstance()->GetGameViewportClient();
    auto* Controller = GetWorld()->GetFirstPlayerController();
    if (!Viewport || !Controller) return;
    FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Atlas/index.html"));
    FString Phase;
    FParse::Value(FCommandLine::Get(),TEXT("AtlasCheck="),Phase);
    const FString Url=TEXT("file:///")+Path+(Phase.IsEmpty()?FString():TEXT("?check=")+Phase);
    Store=NewObject<UAtlasStore>(this);
    Panel=SNew(SWebBrowser)
        .InitialURL(TEXT("about:blank")).ShowControls(false)
        .OnTitleChanged_Lambda([Phase](const FText& Text){
            if (!Phase.IsEmpty() && Text.ToString().StartsWith(TEXT("IMPULS_QA_"))) {
                UE_LOG(LogTemp,Display,TEXT("%s"),*Text.ToString());
                FPlatformMisc::RequestExit(false);
            }
        })
        .OnBeforeNavigation_Lambda([Url](const FString& Next,const FWebNavigationRequest&) {
            return Next!=Url && Next!=TEXT("about:blank");
        });
    Panel->BindUObject(TEXT("atlas"),Store);
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(),5);
    ReturnButton=SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(12)
        [SNew(SButton).Text(FText::FromString(TEXT("← Карта"))).OnClicked_Lambda([this](){
            ReturnButton->SetVisibility(EVisibility::Collapsed);
            Panel->SetVisibility(EVisibility::Visible);
            return FReply::Handled();
        })];
    ReturnButton->SetVisibility(EVisibility::Collapsed);
    Viewport->AddViewportWidgetContent(ReturnButton.ToSharedRef(),6);
    Panel->LoadURL(Url);
    Controller->bShowMouseCursor = true;
    Controller->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel));
}
void AMapMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (Panel && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    if (ReturnButton && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(ReturnButton.ToSharedRef());
    ReturnButton.Reset();
    Panel.Reset();
    Super::EndPlay(Reason);
}

bool AMapMode::ShowObject(const FString& Id) {
    for (TActorIterator<AActor> It(GetWorld()); It; ++It) {
        if (!It->ActorHasTag(FName(*Id))) continue;
        FVector Origin, Extent;
        It->GetActorBounds(false,Origin,Extent);
        const FVector Offset=FVector(-1,-1,0.9).GetSafeNormal()*FMath::Max(450.0,Extent.Size()*3.0);
        if (!Camera) Camera=GetWorld()->SpawnActor<ACameraActor>();
        auto* Controller=GetWorld()->GetFirstPlayerController();
        if (!Camera || !Controller) return false;
        Camera->SetActorLocationAndRotation(Origin+Offset,(-Offset).Rotation());
        Controller->SetViewTarget(Camera);
        Panel->SetVisibility(EVisibility::Collapsed);
        ReturnButton->SetVisibility(EVisibility::Visible);
        return true;
    }
    return false;
}
