#include "DispatchPanel.h"
#include "MapMode.h"
#include "PlantTraffic.h"
#include "Blueprint/WidgetTree.h"
#include "StreamHUD.h"
#include "Components/BackgroundBlur.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

namespace {
struct FLayer { const TCHAR* Key; const TCHAR* Title; };
const FLayer Layers[]={
    {TEXT("Map"),TEXT("Обзор ЦДС")},{TEXT("Regions"),TEXT("Регионы")},
    {TEXT("Groups"),TEXT("Группы объектов")},{TEXT("Depots"),TEXT("Нефтебазы")},
    {TEXT("Net"),TEXT("Логистика")},{TEXT("MNPZ"),TEXT("МНПЗ")},

    {TEXT("AT"),TEXT("АТ")},{TEXT("MLSP"),TEXT("МЛСП")},{TEXT("UMBA"),TEXT("Умба")}
};
FString LayerName(const FString& Key){
    for(const auto& Layer:Layers) if(Key==Layer.Key)return Layer.Title;
    return Key;
}
constexpr int32 PageSize=6;
}

UTextBlock* UDispatchWidget::Label(const FString& Text,int32 Size){
    auto* Field=WidgetTree->ConstructWidget<UTextBlock>();
    Field->SetText(FText::FromString(Text));
    Field->SetColorAndOpacity(FSlateColor(Ink));
    auto Font=Field->GetFont();
    Font.Size=Size;
    Field->SetFont(Font);
    Field->SetAutoWrapText(true);
    Field->SetWrapTextAt(260.f);
    return Field;
}

void UDispatchAction::Configure(UDispatchSession* Owner,const FString& Id,const FString& Caption){
    Session=Owner;
    ActionId=Id;
    auto* Button=WidgetTree->ConstructWidget<UButton>();
    FButtonStyle Style=Button->GetStyle();
    Style.SetNormal(FSlateRoundedBoxBrush(StreamHUD::Control,StreamHUD::ControlRadius,StreamHUD::Track,1.f));
    Style.SetHovered(FSlateRoundedBoxBrush(StreamHUD::Hover,StreamHUD::ControlRadius,StreamHUD::Accent,1.f));
    Style.SetPressed(FSlateRoundedBoxBrush(StreamHUD::Pressed,StreamHUD::ControlRadius,StreamHUD::Accent,1.f));
    Style.SetNormalPadding(FMargin(10,7));
    Style.SetPressedPadding(FMargin(10,7));
    Button->SetStyle(Style);
    auto* TextLabel=Label(Caption,12);
    TextLabel->SetAutoWrapText(false);
    TextLabel->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    Button->SetContent(TextLabel);
    Button->SetToolTipText(FText::FromString(Caption));
    Button->OnClicked.AddDynamic(this,&UDispatchAction::ActivateAction);
    auto* Margin=WidgetTree->ConstructWidget<UBorder>();
    Margin->SetBrushColor(FLinearColor::Transparent);
    Margin->SetPadding(FMargin(0,2));
    Margin->SetContent(Button);
    WidgetTree->RootWidget=Margin;
}

void UDispatchAction::ActivateAction(){
    if(Session)Session->Execute(ActionId);
}

void UDispatchPanel::NativeOnInitialized(){
    Super::NativeOnInitialized();
    auto* Root=WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget=Root;
    auto* Card=WidgetTree->ConstructWidget<UBorder>();
    Card->SetBrush(FSlateRoundedBoxBrush(Surface,StreamHUD::Radius,StreamHUD::Track,1.f));
    auto* Glass=WidgetTree->ConstructWidget<UBackgroundBlur>();
    Glass->SetBlurStrength(StreamHUD::Blur);
    Glass->SetCornerRadius(FVector4(StreamHUD::Radius,StreamHUD::Radius,StreamHUD::Radius,StreamHUD::Radius));
    Glass->SetPadding(FMargin(0));
    Glass->SetContent(Card);
    Card->SetPadding(FMargin(14));
    auto* Layout=Root->AddChildToCanvas(Glass);
    Layout->SetAnchors(FAnchors(0,0,0,1));
    Layout->SetOffsets(FMargin(16,16,305,16));
    auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();
    Card->SetContent(Scroll);
    Body=WidgetTree->ConstructWidget<UVerticalBox>();
    Scroll->AddChild(Body);
    if(!ActionClass)ActionClass=LoadClass<UDispatchAction>(nullptr,TEXT("/Game/ImpulsAI/UI/Atoms/WBP_DispatchAction.WBP_DispatchAction_C"));
    if(!ActionClass)ActionClass=UDispatchAction::StaticClass();
}

void UDispatchPanel::AddAction(const FString& Id,const FString& Caption){
    auto* Action=CreateWidget<UDispatchAction>(GetOwningPlayer(),ActionClass);
    Action->Configure(Session,Id,Caption);
    Body->AddChild(Action);
}

void UDispatchPanel::Refresh(){
    Body->ClearChildren();
    auto* Heading=Label(Session->Group==TEXT("Map")?FString(TEXT("Обзор ЦДС")):TEXT("ЦДС   /   ")+LayerName(Session->Group),15);
    Heading->SetColorAndOpacity(FSlateColor(StreamHUD::Accent));
    Body->AddChild(Heading);
    int32 Loaded=0;
    auto* Strip=WidgetTree->ConstructWidget<UHorizontalBox>();
    for(const auto& Layer:Layers){
        const auto* GroupActors=Session->Members.Find(Layer.Key);
        const bool Present=GroupActors && GroupActors->ContainsByPredicate([](const auto& Item){return Item.IsValid();});
        Loaded+=Present?1:0;
        const bool Hidden=FString(Layer.Key)==TEXT("Net")&&!Session->Routes;
        auto* Segment=WidgetTree->ConstructWidget<UBorder>();
        Segment->SetPadding(FMargin(0));
        Segment->SetBrush(FSlateRoundedBoxBrush(!Present?StreamHUD::Missing:Hidden?StreamHUD::Track:
            Session->Group==Layer.Key?StreamHUD::Accent:StreamHUD::Muted,1.5f));
        Segment->SetToolTipText(FText::FromString(FString(Layer.Title)+(!Present?TEXT(" · нет данных"):Hidden?TEXT(" · скрыта"):TEXT(" · загружено"))));
        auto* Size=WidgetTree->ConstructWidget<USizeBox>();
        Size->SetHeightOverride(4);
        Size->SetContent(Segment);
        auto* SlotItem=Strip->AddChildToHorizontalBox(Size);
        SlotItem->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        SlotItem->SetPadding(FMargin(0,6,3,10));
    }
    auto* Summary=Label(FString::Printf(TEXT("Загружено слоёв   %d / %d"),Loaded,int32(UE_ARRAY_COUNT(Layers))),11);
    Summary->SetColorAndOpacity(FSlateColor(Loaded==UE_ARRAY_COUNT(Layers)?StreamHUD::Muted:StreamHUD::Missing));
    Body->AddChild(Summary);
    Body->AddChild(Strip);
    AddAction(TEXT("Earth"),TEXT("← Земля"));
    AddAction(TEXT("Spatial"),Session->Spatial?TEXT("Панель на экране"):TEXT("Панель в пространстве"));
    if(Session->Group!=TEXT("MNPZ"))AddAction(TEXT("Routes"),Session->Routes?TEXT("Скрыть сеть"):TEXT("Показать сеть"));
    if(Session->Group==TEXT("Map")){
        AddAction(TEXT("MNPZ"),TEXT("МНПЗ   /   Открыть"));
        for(const auto& Layer:Layers)if(FString(Layer.Key)!=TEXT("Map")&&FString(Layer.Key)!=TEXT("MNPZ"))AddAction(Layer.Key,Layer.Title);
        auto* Inactive=Label(TEXT("ЯНОС   ·   заглушка\nОНПЗ   ·   заглушка"),11);
        Inactive->SetColorAndOpacity(FSlateColor(StreamHUD::Muted));
        Body->AddChild(Inactive);
    }else{
        AddAction(TEXT("Back"),Session->Selection.IsEmpty()?TEXT("← Обзор ЦДС"):TEXT("← К списку"));
        if(!Session->Selection.IsEmpty()){
            Body->AddChild(Label(Session->Selection,14));
            Body->AddChild(Label(Session->Stats,12));
            Body->AddChild(Label(TEXT("Мнемосхема · в разработке"),11));
        }else{
            Body->AddChild(Label(FString::Printf(TEXT("В списке: %d"),Session->Entries.Num()),11));
            const int32 Start=Session->Page*PageSize;
            for(int32 I=Start;I<FMath::Min(Start+PageSize,Session->Entries.Num());I++)
                AddAction(FString::Printf(TEXT("item/%d"),I),Session->Caption(Session->Entries[I].Get()));
            if(Start>0)AddAction(TEXT("Prev"),TEXT("Предыдущие"));
            if(Start+PageSize<Session->Entries.Num())AddAction(TEXT("Next"),TEXT("Следующие"));
        }
    }
}

void UDispatchSession::Start(APlayerController* Player,ACameraActor* Camera){
    PC=Player;
    View=Camera;
    for(TActorIterator<AActor> It(PC->GetWorld());It;++It){
        for(const auto& Tag:It->Tags){
            FString Key=Tag.ToString();
            if(Key.RemoveFromStart(TEXT("CDSGroup_")))Members.FindOrAdd(Key).Add(*It);
        }
    }
    Traffic=MakeShared<FPlantTraffic>();
    Traffic->Init(Members.FindRef(TEXT("MNPZ")));
    PC->GetWorldTimerManager().SetTimer(TrafficTimer,FTimerDelegate::CreateSP(Traffic.ToSharedRef(),&FPlantTraffic::Step),.05f,true);
    auto* PanelClass=LoadClass<UDispatchPanel>(nullptr,TEXT("/Game/ImpulsAI/UI/Panels/WBP_DispatchPanel.WBP_DispatchPanel_C"));
    Panel=CreateWidget<UDispatchPanel>(PC,PanelClass?PanelClass:UDispatchPanel::StaticClass());
    Panel->Session=this;
    Plane=NewObject<UWidgetComponent>(View);
    Plane->SetupAttachment(View->GetCameraComponent());
    Plane->SetWidgetSpace(EWidgetSpace::World);
    Plane->SetDrawSize(FVector2D(340,760));
    Plane->SetTwoSided(true);
    Plane->SetRelativeTransform(FTransform(FRotator(0,180,0),FVector(180,-72,0),FVector(0.20)));
    Plane->SetBlendMode(EWidgetBlendMode::Transparent);
    Plane->RegisterComponent();
    Pointer=NewObject<UWidgetInteractionComponent>(View);
    Pointer->SetupAttachment(View->GetCameraComponent());
    Pointer->InteractionSource=EWidgetInteractionSource::Mouse;
    Pointer->InteractionDistance=600;
    Pointer->RegisterComponent();
    PC->bShowMouseCursor=true;
    PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    if(PC->InputComponent){
        PC->InputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&UDispatchSession::Click);
        PC->InputComponent->BindKey(EKeys::LeftMouseButton,IE_Released,this,&UDispatchSession::Release);
        PC->InputComponent->BindKey(EKeys::BackSpace,IE_Pressed,this,&UDispatchSession::Back);
    }
    SelectGroup(TEXT("Map"));
    Display(false);
    if(FParse::Param(FCommandLine::Get(),TEXT("CDSCheck"))){
        FTimerHandle Timer;
        PC->GetWorldTimerManager().SetTimer(Timer,this,&UDispatchSession::Check,2.f,false);
    }
}

void UDispatchSession::Display(bool InWorld){
    Spatial=InWorld;
    Panel->RemoveFromParent();
    Plane->SetWidget(nullptr);
    Plane->SetVisibility(Spatial);
    Plane->SetCollisionEnabled(Spatial?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    if(Spatial)Plane->SetWidget(Panel);
    else Panel->AddToViewport(10);
    Panel->Refresh();
}

void UDispatchSession::Frame(const FBox& Bounds){
    if(!Bounds.IsValid)return;
    const FVector Center=Bounds.GetCenter();
    const double Distance=FMath::Max(500.,Bounds.GetExtent().Size()*2.5);
    const FRotator Look(Selection.IsEmpty()?-56:-24,Selection.IsEmpty()?0:46,0);
    View->SetActorLocationAndRotation(Center-Look.Vector()*Distance-Look.Quaternion().GetRightVector()*Distance*.22,Look);
    PC->SetViewTarget(View);
}

FString UDispatchSession::Caption(AActor* Actor)const{
    if(!Actor)return TEXT("Недоступно");
    for(const auto& Tag:Actor->Tags){
        FString Name=Tag.ToString();
        if(Name.RemoveFromStart(TEXT("Impulse.Id.")))return Name==TEXT("AVT-6")?FString(TEXT("ЭЛОУ-АВТ-6")):Name;
        if(Name.RemoveFromStart(TEXT("Impulse.Hov.")))return Name;
    }
    return Actor->GetName();
}

void UDispatchSession::SelectGroup(const FString& Key){
    if(!Members.Contains(Key))return;
    Group=Key;
    Selection.Reset();
    Page=0;
    const bool Plant=Key==TEXT("MNPZ");
    for(auto& Pair:Members)if(Pair.Key!=TEXT("MNPZ")){
        for(auto& Ref:Pair.Value)if(auto* Item=Ref.Get()){
            if(Plant && !Item->IsHidden()){Item->SetActorHiddenInGame(true);Suppressed.Add(Item);}
            if(!Plant && Suppressed.Remove(Item)>0)Item->SetActorHiddenInGame(Pair.Key==TEXT("Net")&&!Routes);
        }
    }
    FBox Bounds(ForceInit);
    Entries.Reset();
    for(const auto& Ref:Members[Key]){
        if(auto* Actor=Ref.Get()){
            if(Plant && !Actor->ActorHasTag(TEXT("Impulse.Unit")))continue;
            const FBox Box=Actor->GetComponentsBoundingBox(true);
            if(Box.IsValid)Bounds+=Box;
            else Bounds+=Actor->GetActorLocation();
            const FString Type=Actor->GetClass()->GetName();
            if(Plant||Type.Contains(TEXT("POI"))||Type.Contains(TEXT("Vehicle")))Entries.Add(Actor);
        }
    }
    if(Entries.IsEmpty())Entries=Members[Key];
    Entries.Sort([this](const auto& A,const auto& B){const bool First=A.IsValid()&&A->ActorHasTag(TEXT("Impulse.Unit.AVT6"));
        const bool Second=B.IsValid()&&B->ActorHasTag(TEXT("Impulse.Unit.AVT6"));
        return First!=Second?First:Caption(A.Get())<Caption(B.Get());});
    if(Key==TEXT("Map") && Members.Contains(TEXT("MNPZ"))){
        FBox Site(ForceInit);
        for(const auto& Ref:Members[TEXT("MNPZ")])if(auto* Item=Ref.Get()){
            if(!Item->ActorHasTag(TEXT("Impulse.Unit")))continue;
            const auto SiteBox=Item->GetComponentsBoundingBox(true);
            if(SiteBox.IsValid)Site+=SiteBox;
        }
        if(Site.IsValid)Bounds=Site;
    }
    Frame(Bounds);
}

void UDispatchSession::Execute(const FString& Id){
    if(Id==TEXT("Earth")){
        PC->GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this](){
            if(auto* Mode=Cast<AMapMode>(PC->GetWorld()->GetAuthGameMode())) Mode->ReturnToAtlas();
        }));
        return;
    }
    if(Id==TEXT("Spatial")){Display(!Spatial);return;}
    if(Id==TEXT("Routes")){
        Routes=!Routes;
        for(const auto& Ref:Members.FindRef(TEXT("Net")))if(Ref.IsValid())Ref->SetActorHiddenInGame(!Routes);
    }else if(Id==TEXT("Back")){
        const int32 PreviousPage=Page;
        const bool FromItem=!Selection.IsEmpty();
        SelectGroup(FromItem?Group:FString(TEXT("Map")));
        if(FromItem)Page=FMath::Min(PreviousPage,FMath::Max(0,(Entries.Num()-1)/PageSize));
    }else if(Id==TEXT("Next")&&(Page+1)*PageSize<Entries.Num())++Page;
    else if(Id==TEXT("Prev")&&Page>0)--Page;
    else if(Id.StartsWith(TEXT("item/"))){
        const int32 Index=FCString::Atoi(*Id.Mid(5));
        if(!Entries.IsValidIndex(Index)||!Entries[Index].IsValid())return;
        auto* Actor=Entries[Index].Get();
        Selection=Caption(Actor);
        Stats=Actor->ActorHasTag(TEXT("Impulse.Unit.AVT6"))?TEXT("МНПЗ · Первичная переработка нефти\nИсходная компоновка · 3D"):LayerName(Group);
        FBox Box=Actor->GetComponentsBoundingBox(true);
        if(!Box.IsValid||Box.GetExtent().Size()<1)Box=FBox::BuildAABB(Actor->GetActorLocation(),FVector(500));
        Frame(Box);
    }else SelectGroup(Id);
    Panel->Refresh();
}

void UDispatchSession::Trigger(bool Down){
    if(!Spatial)return;
    if(Down)Pointer->PressPointerKey(EKeys::LeftMouseButton);
    else Pointer->ReleasePointerKey(EKeys::LeftMouseButton);
}
void UDispatchSession::Click(){Trigger(true);}
void UDispatchSession::Release(){Trigger(false);}
void UDispatchSession::Back(){Execute(TEXT("Back"));}
void UDispatchSession::Finish(){
    if(PC)PC->GetWorldTimerManager().ClearTimer(TrafficTimer);
    if(Traffic)Traffic->Report();
    Traffic.Reset();
    for(auto& Ref:Suppressed)if(Ref.IsValid())Ref->SetActorHiddenInGame(false);
    Suppressed.Reset();
    if(PC&&PC->InputComponent)PC->InputComponent->ClearBindingsForObject(this);
    if(Panel)Panel->RemoveFromParent();
    if(Plane)Plane->DestroyComponent();
    if(Pointer)Pointer->DestroyComponent();
}

void UDispatchSession::Check(){
    bool OK=Members.Num()==UE_ARRAY_COUNT(Layers)&&Panel->IsInViewport();
    for(const auto& Layer:Layers){
        Execute(Layer.Key);
        OK &= Group==Layer.Key&&!Entries.IsEmpty();
        if(Entries.Num()>PageSize) Execute(TEXT("Next"));
        const int32 ExpectedPage=Page;
        Execute(FString::Printf(TEXT("item/%d"),Page*PageSize));
        OK &= !Selection.IsEmpty();
        Execute(TEXT("Back"));
        OK &= Selection.IsEmpty()&&Page==ExpectedPage;
    }
    Execute(TEXT("MNPZ"));
    Execute(TEXT("Routes"));
    OK &= !Routes;
    Execute(TEXT("Routes"));
    Display(true);
    OK &= Plane->GetWidget()==Panel;
    Display(false);
    OK &= Panel->IsInViewport()&&Entries.Num()==27;
    Execute(TEXT("item/0"));
    OK &= Selection==TEXT("ЭЛОУ-АВТ-6");
    UE_LOG(LogTemp,Display,TEXT("CDS_CHECK %s layers=%d panel=%s"),OK?TEXT("PASS"):TEXT("FAIL"),Members.Num(),*Panel->GetClass()->GetName());
    FScreenshotRequest::RequestScreenshot(TEXT("CDS.png"),true,false);
    FTimerHandle Timer;
    PC->GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExit(false);}),2.f,false);
}
