#include "MapMode.h"
#include "DispatchPanel.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/Level.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Serialization/JsonSerializer.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraComponent.h"
#include "AtlasStore.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "SWebBrowser.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
void AMapMode::StartPlay() {
    FWorldDelegates::LevelAddedToWorld.AddUObject(this,&AMapMode::OnLevelReady);
    for(auto* Level:GetWorld()->GetLevels())OnLevelReady(Level,GetWorld());
    Super::StartPlay();
    auto* Viewport = GetGameInstance()->GetGameViewportClient();
    auto* Controller = GetWorld()->GetFirstPlayerController();
    if (!Viewport || !Controller) return;
    FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("ImpulsAI/Atlas/index.html"));
    FString Phase;
    FParse::Value(FCommandLine::Get(),TEXT("AtlasCheck="),Phase);
    const FString Url=TEXT("file:///")+Path+(Phase.IsEmpty()?FString():TEXT("?check=")+Phase);
    if (APawn* Pawn=Controller->GetPawn()) Pawn->SetActorHiddenInGame(true);
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    if (!Camera) return;
    Camera->GetCameraComponent()->bConstrainAspectRatio=false;
    if (UGameplayStatics::GetCurrentLevelName(this)==TEXT("L_CDS_Main")) {
        Controller->SetViewTarget(Camera);
        Dispatch=NewObject<UDispatchSession>(this);
        Dispatch->Start(Controller,Camera);
        return;
    }
    Navigate(0,0,1);
    Store=NewObject<UAtlasStore>(this);
    Panel=SNew(SWebBrowser)
        .SupportsTransparency(true).BackgroundColor(FColor::Transparent)
        .InitialURL(TEXT("about:blank")).ShowControls(false)
        .OnTitleChanged_Lambda([Phase](const FText& Text){
            if (!Phase.IsEmpty() && Text.ToString()==TEXT("IMPULS_FRAME")) {
                FScreenshotRequest::RequestScreenshot(TEXT("AtlasScene.png"),true,false);
            }
            if (!Phase.IsEmpty() && Text.ToString().StartsWith(TEXT("IMPULS_QA_"))) {
                UE_LOG(LogTemp,Display,TEXT("%s"),*Text.ToString());
                FPlatformMisc::RequestExit(false);
            }
        })
        .OnBeforeNavigation_Lambda([Url](const FString& Next,const FWebNavigationRequest&) {
            return Next!=Url && Next!=TEXT("about:blank");
        });
    Panel->BindUObject(TEXT("atlas"),Store);
    Glass=SNew(SConstraintCanvas).Visibility(EVisibility::HitTestInvisible);
    Viewport->AddViewportWidgetContent(Glass.ToSharedRef(),4);
    Viewport->AddViewportWidgetContent(Panel.ToSharedRef(),5);
    Panel->LoadURL(Url);
    if(FParse::Param(FCommandLine::Get(),TEXT("SiteCheck"))){
        ShowObject(TEXT("@earth"));
        StartStreaming();
    }
    Controller->bShowMouseCursor = true;
    Controller->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel));
}
void AMapMode::EndPlay(const EEndPlayReason::Type Reason) {
    GetWorldTimerManager().ClearTimer(StreamTimer);
    FWorldDelegates::LevelAddedToWorld.RemoveAll(this);
    if (Dispatch) Dispatch->Finish();
    if (Panel && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    if (Glass && GetGameInstance() && GetGameInstance()->GetGameViewportClient())
        GetGameInstance()->GetGameViewportClient()->RemoveViewportWidgetContent(Glass.ToSharedRef());
    Glass.Reset();
    Panel.Reset();
    Super::EndPlay(Reason);
}

bool AMapMode::ShowObject(const FString& Id) {
    if (Id==TEXT("@cds")) {
        if(Panel && !Dispatch && !GetWorldTimerManager().IsTimerActive(StreamTimer))StartStreaming();
        return true;
    }
    if (Id==TEXT("@earth")) {
        GlobeView=true;
        Pivot=FVector(1000000,0,0);
        Radius=26500;
        Pitch=-48;
        Yaw=120;
        Navigate(0,0,1);
        return true;
    }
    for (TActorIterator<AActor> It(GetWorld()); It; ++It) {
        if (It->ActorHasTag(TEXT("AtlasPin")) || !It->ActorHasTag(FName(*Id))) continue;
        GlobeView=false;
        Pitch=-43;
        Yaw=40;
        FVector Extent;
        It->GetActorBounds(false,Pivot,Extent);
        Radius=FMath::Max(500.0,Extent.Size()*2.25);
        Navigate(0,0,1);
        return true;
    }
    return false;
}

void AMapMode::Navigate(double Horizontal,double Vertical,double Zoom) {
    if (!Camera) return;
    Yaw=FMath::UnwindDegrees(Yaw+Horizontal);
    Pitch=FMath::Clamp(Pitch+Vertical,-89.9,GlobeView?89.9:-10.0);
    Radius=FMath::Clamp(Radius*Zoom,GlobeView?10100.0:300.0,80000.0);
    const FRotator Angle(Pitch,Yaw,0);
    Camera->SetActorLocationAndRotation(Pivot-Angle.Vector()*Radius,Angle);
    GetWorld()->GetFirstPlayerController()->SetViewTarget(Camera);
}

FString AMapMode::Pick(double X,double Y) {
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC) return {};
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    if (GlobeView) {
        FVector From,Dir;
        if (!PC->DeprojectScreenPositionToWorld(X*Width,Y*Height,From,Dir)) return {};
        const FVector Local=From-Pivot;
        const double B=Local.Dot(Dir);
        const double D=B*B-Local.SizeSquared()+10000.0*10000.0;
        if (D<0 || B>0) return {};
        const FVector N=(Local-Dir*(B+FMath::Sqrt(D))).GetSafeNormal();
        for (TActorIterator<AActor> It(GetWorld()); It; ++It) {
            if (!It->ActorHasTag(TEXT("AtlasPin")) || It->Tags.Num()<2) continue;
            const FVector Pos=It->GetActorLocation();
            if ((Pos-Pivot).Dot(From-Pos)<=0) continue;
            FVector2D Screen;
            if (PC->ProjectWorldLocationToScreen(Pos,Screen) &&
                FVector2D::Distance(Screen,FVector2D(X*Width,Y*Height))<10) return It->Tags[1].ToString();
        }
        return FString::Printf(TEXT("@%.8f,%.8f"),FMath::RadiansToDegrees(FMath::Asin(N.Z)),
            -FMath::RadiansToDegrees(FMath::Atan2(N.Y,N.X)));
    }
    FHitResult Hit;
    if (!PC->GetHitResultAtScreenPosition(FVector2D(X*Width,Y*Height),ECC_Visibility,false,Hit)) return {};
    AActor* Selected=Hit.GetActor();
    return Selected && !Selected->Tags.IsEmpty()?Selected->Tags[0].ToString():FString();
}

FString UAtlasStore::Navigate(double Horizontal,double Vertical,double Zoom) {
    if (auto* Mode=GetTypedOuter<AMapMode>()) Mode->Navigate(Horizontal,Vertical,Zoom);
    return {};
}

FString UAtlasStore::Pick(double X,double Y) {
    auto* Mode=GetTypedOuter<AMapMode>();
    return Mode?Mode->Pick(X,Y):FString();
}

FString UAtlasStore::SetGlass(const FString& Payload) {
    auto* Mode=GetTypedOuter<AMapMode>();
    TArray<TSharedPtr<FJsonValue>> Rectangles;
    if (!Mode || !Mode->Glass || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Rectangles)) return {};
    Mode->Glass->ClearChildren();
    for(const auto& Item:Rectangles){
        const auto& Rect=Item->AsArray();
        if (Rect.Num()!=4) continue;
        Mode->Glass->AddSlot()
            .Anchors(FAnchors(Rect[0]->AsNumber(),Rect[1]->AsNumber(),Rect[2]->AsNumber(),Rect[3]->AsNumber()))
            .Offset(FMargin(0))
            [SNew(SBackgroundBlur).BlurStrength(3.5f).CornerRadius(FVector4(8,8,8,8))];
    }
    return {};
}

void AMapMode::StartStreaming(){
    LoadStarted=LastPoll=FPlatformTime::Seconds();
    WorstPoll=0;
    if(Streams.IsEmpty()){
        const TCHAR* Names[]={TEXT("L_MNPZ_Production"),TEXT("L_CDS_AT"),TEXT("L_CDS_Depots"),
            TEXT("L_CDS_Groups"),TEXT("L_CDS_MLSP"),TEXT("L_CDS_Map"),TEXT("L_CDS_Net"),
            TEXT("L_CDS_Regions"),TEXT("L_CDS_UMBA")};
        for(const auto* Name:Names){
            bool Success=false;
            auto* Stream=ULevelStreamingDynamic::LoadLevelInstance(this,
                FString(TEXT("/Game/ImpulsAI/CDS/Maps/"))+Name,FVector::ZeroVector,FRotator::ZeroRotator,Success);
            if(!Success||!Stream){
                for(auto Prev:Streams)Prev->SetIsRequestingUnloadAndRemoval(true);
                Streams.Reset();
                UE_LOG(LogTemp,Error,TEXT("CDS missing %s"),Name);
                return;
            }
            Streams.Add(Stream);
        }
    }else for(auto Stream:Streams)Stream->SetShouldBeVisible(true);
    GetWorldTimerManager().SetTimer(StreamTimer,this,&AMapMode::PollStreaming,.025f,true);
}

void AMapMode::PollStreaming(){
    const double Now=FPlatformTime::Seconds();
    WorstPoll=FMath::Max(WorstPoll,Now-LastPoll);
    LastPoll=Now;
    if(Now-LoadStarted>120){
        GetWorldTimerManager().ClearTimer(StreamTimer);
        for(auto Stream:Streams)Stream->SetIsRequestingUnloadAndRemoval(true);
        Streams.Reset();
        UE_LOG(LogTemp,Error,TEXT("CDS stream timeout"));
        return;
    }
    for(auto Stream:Streams)if(!Stream->IsLevelVisible())return;
    GetWorldTimerManager().ClearTimer(StreamTimer);
    if(!SiteCamera) SiteCamera=GetWorld()->SpawnActor<ACameraActor>();
    SiteCamera->GetCameraComponent()->bConstrainAspectRatio=false;
    auto* PC=GetWorld()->GetFirstPlayerController();
    Panel->SetVisibility(EVisibility::Collapsed);
    Glass->SetVisibility(EVisibility::Collapsed);
    Dispatch=NewObject<UDispatchSession>(this);
    Dispatch->Start(PC,SiteCamera);
    Dispatch->Execute(TEXT("MNPZ"));
    PC->SetViewTarget(Camera);
    PC->SetViewTargetWithBlend(SiteCamera,1.35f,VTBlend_Cubic,2.f,true);
    UE_LOG(LogTemp,Display,TEXT("CDS_STREAM visible=%d load=%.3fs maxPollGap=%.3fs"),Streams.Num(),Now-LoadStarted,WorstPoll);
    if(FParse::Param(FCommandLine::Get(),TEXT("SiteCheck"))){
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[this](){
            Dispatch->Execute(TEXT("item/0"));
            FScreenshotRequest::RequestScreenshot(TEXT("MNPZ.png"),true,false);
            FTimerHandle End;
            GetWorldTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(this,[this](){
                ReturnToAtlas();
                FTimerHandle Done;
                GetWorldTimerManager().SetTimer(Done,FTimerDelegate::CreateWeakLambda(this,[this](){
                    UE_LOG(LogTemp,Display,TEXT("EARTH_RETURN %s"),GetWorld()->GetFirstPlayerController()->GetViewTarget()==Camera?TEXT("PASS"):TEXT("FAIL"));
                    FPlatformMisc::RequestExit(false);
                }),2.f,false);
            }),1.5f,false);
        }),2.5f,false);
    }
}

void AMapMode::ReturnToAtlas(){
    if(!Panel){
        UGameplayStatics::OpenLevel(this,TEXT("/Game/ImpulsAI/Maps/L_Earth"));
        return;
    }
    if(!Dispatch)return;
    Dispatch->Finish();
    Dispatch=nullptr;
    auto* PC=GetWorld()->GetFirstPlayerController();
    PC->SetViewTargetWithBlend(Camera,1.25f,VTBlend_Cubic,2.f,true);
    FTimerHandle Restore;
    GetWorldTimerManager().SetTimer(Restore,FTimerDelegate::CreateWeakLambda(this,[this](){
        for(auto Stream:Streams)Stream->SetShouldBeVisible(false);
        Panel->SetVisibility(EVisibility::Visible);
        Glass->SetVisibility(EVisibility::HitTestInvisible);
        GetWorld()->GetFirstPlayerController()->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel));
    }),1.3f,false);
}


void AMapMode::OnLevelReady(ULevel* Level,UWorld* World){
    if(World!=GetWorld()||!Level)return;
    for(auto Item:Level->Actors)
        if(IsValid(Item)&&Item->ActorHasTag(TEXT("Impulse.Vehicle")))Item->SetActorTickEnabled(false);
}
