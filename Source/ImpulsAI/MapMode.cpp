#include "MapMode.h"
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
    Panel->LoadURL(Url);
    Controller->bShowMouseCursor = true;
    Controller->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel));
}
void AMapMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (Panel && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();
    Super::EndPlay(Reason);
}
