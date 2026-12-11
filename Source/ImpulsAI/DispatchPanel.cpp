#include "DispatchPanel.h"
#include "Components/EditableTextBox.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Components/ProgressBar.h"
#include "DispatchSurface.h"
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
#include "Components/VerticalBoxSlot.h"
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
    NavLayout=Layout;
    auto MakeGlass=[this,Root](FAnchors Anchors,FMargin Offsets, UWidget* Child){
        auto* SurfaceBox=WidgetTree->ConstructWidget<UBorder>();
        SurfaceBox->SetBrush(FSlateRoundedBoxBrush(Surface,StreamHUD::Radius,StreamHUD::Track,1.f));
        SurfaceBox->SetPadding(FMargin(14,10));
        SurfaceBox->SetContent(Child);
        auto* Blur=WidgetTree->ConstructWidget<UBackgroundBlur>();
        Blur->SetBlurStrength(StreamHUD::Blur);
        Blur->SetCornerRadius(FVector4(StreamHUD::Radius,StreamHUD::Radius,StreamHUD::Radius,StreamHUD::Radius));
        Blur->SetPadding(FMargin(0));
        Blur->SetContent(SurfaceBox);
        auto* Anchor=Root->AddChildToCanvas(Blur);
        Anchor->SetAnchors(Anchors);
        Anchor->SetOffsets(Offsets);
        return Blur;
    };
    MetricsBar=WidgetTree->ConstructWidget<UHorizontalBox>();
    MetricsFrame=MakeGlass(FAnchors(0,0,1,0),FMargin(16,16,16,88),MetricsBar);
    Inspector=WidgetTree->ConstructWidget<UVerticalBox>();
    auto* RightScroll=WidgetTree->ConstructWidget<UScrollBox>();
    RightScroll->AddChild(Inspector);
    DetailFrame=MakeGlass(FAnchors(1,0,1,1),FMargin(-310,118,294,16),RightScroll);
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

void UDispatchPanel::EditGoal(const FText& Text){
    if(Session)Session->GoalDraft=Text.ToString();
}
void UDispatchPanel::Refresh(){
    Body->ClearChildren();
    MetricsBar->ClearChildren();
    Inspector->ClearChildren();
    auto& Model=Session->Domain;
    const auto* Record=Model.Records.Find(Session->ObjectId);
    const FString Scope=Session->Selection.IsEmpty()?(Session->Group==TEXT("Map")?FString(TEXT("CDS")):Session->Group):Session->ObjectId;
    const auto* Rows=Model.Metrics.Find(Scope);
    auto Note=[this](UVerticalBox* Box,const FString& Title,const FLinearColor& Color,int Size){
        auto* L=Label(Title,Size);
        L->SetColorAndOpacity(FSlateColor(Color));
        Box->AddChildToVerticalBox(L)->SetPadding(FMargin(0,3));
    };
    const bool Compact=Session->Spatial;
    MetricsFrame->SetVisibility(Compact?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
    DetailFrame->SetVisibility(Compact?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
    NavLayout->SetOffsets(FMargin(16,Compact?16:118,282,16));
    UVerticalBox* Details=Compact?Body.Get():Inspector.Get();
    FString Context=Session->Selection.IsEmpty()?LayerName(Session->Group):Session->Selection;
    auto Tile=[this](const FString& Title,const FString& Value,const FString& Foot,const FLinearColor& Color){
        auto* Box=WidgetTree->ConstructWidget<UVerticalBox>();
        for(const auto& Pair:TArray<TPair<FString,int32>>{{Title,11},{Value,15},{Foot,11}}){
            auto* T=Label(Pair.Key,Pair.Value);
            T->SetAutoWrapText(false);
            T->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
            T->SetColorAndOpacity(FSlateColor(Pair.Value==15?Color:StreamHUD::Muted));
            Box->AddChild(T);
        }
        auto* Cell=MetricsBar->AddChildToHorizontalBox(Box);
        Cell->SetPadding(FMargin(10,1));
        Cell->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    };
    if(Session->BoardOpen){
        const auto& Spec=Session->Board;
        const auto& Plan=Session->BoardView;
        const bool Compare=Spec.Goal==EBoardGoal::Compare;
        const bool Custom=!Spec.Query.IsEmpty();
        const bool Coverage=Custom?Plan.IsCoverage:Spec.Goal==EBoardGoal::Coverage;
        const FString Area=Spec.Role.IsEmpty()?FString(TEXT("Все установки")):Model.Roles.FindRef(Spec.Role);
        Note(Body,TEXT("МНПЗ   /   Конструктор"),StreamHUD::Accent,14);
        Note(Body,TEXT("ВАША ЦЕЛЬ"),StreamHUD::Muted,10);
        auto* Input=WidgetTree->ConstructWidget<UEditableTextBox>();
        auto Style=Input->GetWidgetStyle();
        Style.TextStyle.Font.Size=12;
        Style.TextStyle.SetColorAndOpacity(FSlateColor(Ink));
        Style.SetForegroundColor(FSlateColor(Ink)).SetFocusedForegroundColor(FSlateColor(Ink));
        Style.SetBackgroundColor(FSlateColor(FLinearColor::White)).SetPadding(FMargin(8,7));
        Style.SetBackgroundImageNormal(FSlateRoundedBoxBrush(StreamHUD::Control,StreamHUD::ControlRadius,StreamHUD::Track,1.f));
        Style.SetBackgroundImageHovered(FSlateRoundedBoxBrush(StreamHUD::Hover,StreamHUD::ControlRadius,StreamHUD::Accent,1.f));
        Style.SetBackgroundImageFocused(FSlateRoundedBoxBrush(StreamHUD::Control,StreamHUD::ControlRadius,StreamHUD::Accent,1.f));
        Input->SetWidgetStyle(Style);
        Input->SetHintText(FText::FromString(TEXT("Например, GTR ниже плана")));
        Input->SetText(FText::FromString(Session->GoalDraft));
        Input->OnTextChanged.AddDynamic(this,&UDispatchPanel::EditGoal);
        Body->AddChildToVerticalBox(Input)->SetPadding(FMargin(0,3));
        AddAction(TEXT("board/compose"),TEXT("Собрать дашборд"));
        if(!Session->BoardNotice.IsEmpty())Note(Body,Session->BoardNotice,StreamHUD::Missing,11);
        if(Custom)Note(Body,Spec.Query,Ink,11);
        if(Plan.Sections.Num()>1){
            Note(Body,TEXT("ПОКАЗАТЕЛИ"),StreamHUD::Muted,10);
            for(int32 I=0;I<Plan.Sections.Num();++I)
                AddAction(FString::Printf(TEXT("board/section/%d"),I),(I==Session->BoardSection?FString(TEXT("✓  ")):FString())+Plan.Sections[I].Caption);
        }
        Note(Body,TEXT("БЫСТРЫЙ ВЫБОР"),StreamHUD::Muted,10);
        AddAction(TEXT("board/problems"),(!Custom&&Spec.Goal==EBoardGoal::Exceptions?FString(TEXT("✓  ")):FString())+TEXT("Найти отклонения"));
        AddAction(TEXT("board/compare"),(Compare?FString(TEXT("✓  ")):FString())+TEXT("Сравнить установки"));
        AddAction(TEXT("board/coverage"),(!Custom&&Coverage?FString(TEXT("✓  ")):FString())+TEXT("Проверить данные"));
        if(!Custom){
        Note(Body,TEXT("ОБЛАСТЬ"),StreamHUD::Muted,10);
        AddAction(TEXT("board/roles"),Area+TEXT("   ▾"));
        if(Session->BoardMenu==1)for(int32 I=0;I<Plan.Roles.Num();++I)
            AddAction(FString::Printf(TEXT("board/role/%d"),I),I?Model.Roles.FindRef(Plan.Roles[I]):FString(TEXT("Все установки")));
        if(Compare){
            Note(Body,TEXT("ПОКАЗАТЕЛЬ"),StreamHUD::Muted,10);
            AddAction(TEXT("board/metrics"),(Spec.Metric.IsEmpty()?FString(TEXT("Авто · ")):FString())+
                (Plan.MissingChoice?FString(TEXT("Выбрать")):Plan.Indicator)+TEXT("   ▾"));
            if(Session->BoardMenu==2){
                AddAction(TEXT("board/auto"),TEXT("Максимальный охват"));
                for(int32 I=0;I<Plan.Choices.Num();++I){
                    const auto& M=Plan.Choices[I];
                    AddAction(FString::Printf(TEXT("board/metric/%d"),I),M.Title+TEXT(" · ")+M.Unit);
                }
            }
        }else if(!Coverage)AddAction(TEXT("board/critical"),Spec.CriticalOnly?TEXT("Показать все отклонения"):TEXT("Только критические"));
        }
        Note(Body,TEXT("МОЙ ДАШБОРД"),StreamHUD::Muted,10);
        AddAction(TEXT("board/save"),TEXT("Сохранить настройку"));
        AddAction(TEXT("board/restore"),TEXT("Открыть сохранённую"));
        AddAction(TEXT("board/reload"),TEXT("Обновить данные"));
        AddAction(TEXT("Spatial"),Session->Spatial?TEXT("Панель на экране"):TEXT("Панель в пространстве"));
        AddAction(TEXT("board/close"),TEXT("← Вернуться в ЦДС"));
        const FString Count=FString::Printf(TEXT("%d из %d"),Plan.WithData,Plan.Total);
        Tile(TEXT("МНПЗ   /   ДЕМО"),Plan.Title,Model.Period,StreamHUD::Accent);
        if(Custom&&!Plan.Total){Note(Details,Plan.Explanation,StreamHUD::Missing,12);return;}
        Tile(TEXT("Есть показатели"),Count,Custom?FString(TEXT("По запросу")):Area,Ink);
        Tile(TEXT("Без показателей"),FString::FromInt(Plan.Total-Plan.WithData),TEXT("установок"),StreamHUD::Missing);
        if(Coverage){
            Tile(TEXT("Нет привязки к функции"),FString::FromInt(Plan.Unassigned),TEXT("установок"),StreamHUD::Missing);
        }else{
            Tile(TEXT("С отклонениями"),FString::FromInt(Plan.Alerts),TEXT("установок"),StreamHUD::Missing);
            Tile(TEXT("Критические"),FString::FromInt(Plan.Critical),TEXT("установок"),StreamHUD::Critical);
        }
        Note(Details,Compare&&!Plan.MissingChoice?Plan.Indicator:Plan.Title,StreamHUD::Accent,13);
        Note(Details,TEXT("Демо · ")+Model.Period+TEXT("   /   Данные у ")+Count,StreamHUD::Muted,10);
        if(Plan.Total){
            auto* CoverageBar=WidgetTree->ConstructWidget<UProgressBar>();
            CoverageBar->SetPercent(float(Plan.WithData)/Plan.Total);
            CoverageBar->SetFillColorAndOpacity(StreamHUD::Accent);
            auto* BarBox=WidgetTree->ConstructWidget<USizeBox>();
            BarBox->SetHeightOverride(5.f);
            BarBox->SetContent(CoverageBar);
            Details->AddChildToVerticalBox(BarBox)->SetPadding(FMargin(0,4,0,7));
        }
        Note(Details,Plan.Explanation,Ink,11);
        if(!Plan.Sections.IsEmpty()){
            {
                const auto& Section=Plan.Sections[FMath::Clamp(Session->BoardSection,0,Plan.Sections.Num()-1)];
                Note(Details,Section.Caption,StreamHUD::Accent,13);
                Note(Details,FString::Printf(TEXT("Данные у %d из %d · найдено %d"),Section.Count,Plan.Total,Section.End-Section.Start),StreamHUD::Muted,10);
                if(Section.End==Section.Start)Note(Details,!Section.Count?TEXT("Нет значений"):TEXT("Нет совпадений"),StreamHUD::Missing,11);
                for(int32 I=Section.Start;I<Section.End;++I){
                    const auto& Row=Plan.Items[I];
                    auto* A=CreateWidget<UDispatchAction>(GetOwningPlayer(),ActionClass);
                    A->Configure(Session,TEXT("board/focus/")+Row.Id,Row.Title+TEXT("  →"));
                    Details->AddChildToVerticalBox(A)->SetPadding(FMargin(0,5,0,0));
                    Note(Details,(Row.Severity==3?FString(TEXT("Критично · ")):FString())+Row.Detail,Row.Severity==3?StreamHUD::Critical:Ink,11);
                    if(Section.Bars){
                        auto* Bar=WidgetTree->ConstructWidget<UProgressBar>();
                        Bar->SetPercent(float(FMath::Abs(Row.Value)/Section.Scale));
                        Bar->SetFillColorAndOpacity(StreamHUD::Accent);
                        auto* Box=WidgetTree->ConstructWidget<USizeBox>();
                        Box->SetHeightOverride(4);Box->SetContent(Bar);Details->AddChild(Box);
                    }
                }
            }
            return;
        }
        if(Compare&&Plan.WithData==1)Note(Details,TEXT("Есть только одна установка. Для сравнения нужна вторая."),StreamHUD::Missing,11);
        if(Plan.Total==0)Note(Details,TEXT("В области нет установок."),StreamHUD::Missing,12);
        else if(Plan.MissingChoice||(!Coverage&&!Plan.WithData))Note(Details,TEXT("Нет сопоставимых данных."),StreamHUD::Missing,12);
        else if(Plan.Items.IsEmpty())Note(Details,Coverage?TEXT("Пропусков не найдено"):TEXT("Нет отклонений по фильтру"),Ink,12);
        else{
            Note(Details,FString::Printf(TEXT("Результатов  ·  %d"),Plan.Items.Num()),StreamHUD::Muted,10);
            FString Previous;
            for(int32 I=0;I<Plan.Items.Num();++I){
                const auto& Row=Plan.Items[I];
                if(Previous!=Row.Id){
                    auto* A=CreateWidget<UDispatchAction>(GetOwningPlayer(),ActionClass);
                    A->Configure(Session,TEXT("board/focus/")+Row.Id,Row.Title+TEXT("  →"));
                    Details->AddChildToVerticalBox(A)->SetPadding(FMargin(0,6,0,0));
                    Previous=Row.Id;
                }
                const FString Flag=Row.Severity==3?TEXT("Критично · "):TEXT("");
                Note(Details,Flag+Row.Detail,Row.Severity==3?StreamHUD::Critical:Row.Severity==2?StreamHUD::Missing:Ink,11);
            }
        }
        return;
    }
    Tile(TEXT("ИМПУЛЬС   /   ЦДС"),Context,Model.Period.IsEmpty()?TEXT("Данные недоступны"):TEXT("Демо  ·  ")+Model.Period,StreamHUD::Accent);
    if(Rows)for(const auto& M:*Rows){
        const auto Color=M.Severity>=3?StreamHUD::Critical:M.Severity==2?StreamHUD::Missing:StreamHUD::Ink;
        Tile(M.Title,M.Fact+TEXT(" ")+M.Unit,M.Delta,Color);
    }
    if(!Rows)Tile(TEXT("Показатели объекта"),TEXT("Нет данных"),TEXT("Значения не подменены нулями"),StreamHUD::Muted);
    Note(Details,Context,StreamHUD::Accent,14);
    Note(Details,Model.Period.IsEmpty()?TEXT("Справочник недоступен"):TEXT("Демонстрация  ·  ")+Model.Period,StreamHUD::Muted,10);
    if(Record)Note(Details,Record->Summary,Record->Role.IsEmpty()?StreamHUD::Missing:StreamHUD::Ink,11);
    if(Model.Chains.IsValidIndex(Session->Chain)){
        const auto& C=Model.Chains[Session->Chain];
        const auto& Step=C.Steps[Session->Stage];
        Note(Details,FString::Printf(TEXT("%s  ·  %d / %d"),*C.Title,Session->Stage+1,C.Steps.Num()),StreamHUD::Accent,12);
        Note(Details,Step.Title,Ink,12);
        Note(Details,Step.Text,StreamHUD::Muted,11);
    }
    if(Rows){
        Note(Details,TEXT("ПЛАН И ФАКТ"),StreamHUD::Muted,10);
        for(const auto& M:*Rows){
            Note(Details,M.Title,Ink,11);
            Note(Details,M.Plan+TEXT("  →  ")+M.Fact+TEXT(" ")+M.Unit+TEXT("   ")+M.Delta,
                M.Severity>=3?StreamHUD::Critical:M.Severity==2?StreamHUD::Missing:StreamHUD::Accent,11);
        }
    }
    if(Record)for(int32 I=0;I<Record->Sections.Num();++I){
        const auto& S=Record->Sections[I];
        auto* A=CreateWidget<UDispatchAction>(GetOwningPlayer(),ActionClass);
        A->Configure(Session,FString::Printf(TEXT("section/%d"),I),(Session->Section==I?TEXT("−  "):TEXT("+  "))+S.Key);
        Details->AddChild(A);
        if(Session->Section==I)Note(Details,S.Value,Ink,11);
    }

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
    if(!Session->Products)AddAction(Session->BoardDrill?TEXT("board/return"):TEXT("board/open"),
        Session->BoardDrill?TEXT("← К дашборду"):TEXT("Дашборд по цели"));
    AddAction(TEXT("Earth"),TEXT("← Земля"));
    AddAction(TEXT("Spatial"),Session->Spatial?TEXT("Панель на экране"):TEXT("Панель в пространстве"));
    if(Session->Products){
        if(Session->Domain.Chains.IsValidIndex(Session->Chain)){
            const auto& C=Session->Domain.Chains[Session->Chain];
            if(Session->Stage>0)AddAction(TEXT("Rewind"),TEXT("← Предыдущий этап"));
            if(Session->Stage+1<C.Steps.Num())AddAction(TEXT("Forward"),TEXT("Следующий этап →"));
            AddAction(TEXT("Products"),TEXT("Выбрать продукт"));
        }else{
            for(int32 I=0;I<Model.Chains.Num();++I)
                AddAction(FString::Printf(TEXT("chain/%d"),I),Model.Chains[I].Title);
        }
        AddAction(TEXT("CloseProducts"),TEXT("Завершить просмотр"));
        return;
    }
    if((Session->Group==TEXT("Map")||Session->Group==TEXT("MNPZ"))&&!Model.Chains.IsEmpty())
        AddAction(TEXT("Products"),TEXT("Путь продукта"));
    if(Session->Group==TEXT("MNPZ")&&Session->Selection.IsEmpty())
        AddAction(Session->Fleet?TEXT("Units"):TEXT("Fleet"),Session->Fleet?TEXT("К установкам"):TEXT("Транспорт"));
    if(Session->Group!=TEXT("MNPZ"))AddAction(TEXT("Routes"),Session->Routes?TEXT("Скрыть сеть"):TEXT("Показать сеть"));
    if(Session->Group==TEXT("Map")){
        AddAction(TEXT("MNPZ"),TEXT("МНПЗ   /   Открыть"));
        for(const auto& Layer:Layers)if(FString(Layer.Key)!=TEXT("Map")&&FString(Layer.Key)!=TEXT("MNPZ"))AddAction(Layer.Key,Layer.Title);
        auto* Inactive=Label(TEXT("ЯНОС   ·   заглушка\nОНПЗ   ·   заглушка"),11);
        Inactive->SetColorAndOpacity(FSlateColor(StreamHUD::Muted));
        Body->AddChild(Inactive);
    }else{
        if(!Session->BoardDrill)AddAction(TEXT("Back"),Session->Selection.IsEmpty()?TEXT("← Обзор ЦДС"):TEXT("← К списку"));
        if(!Session->Selection.IsEmpty()){
            Body->AddChild(Label(Session->Selection,14));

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
    if(!Domain.Load()){
        Domain=FDispatchDomain{};
        UE_LOG(LogTemp,Warning,TEXT("Dispatch snapshot unavailable"));
    }
    PC=Player;
    SnapshotStamp=IFileManager::Get().GetTimeStamp(*(FPaths::ProjectContentDir()/TEXT("ImpulsAI/Dispatch/domain.json")));
    PC->GetWorldTimerManager().SetTimer(BoardTimer,this,&UDispatchSession::ObserveSnapshot,5.f,true);
    View=Camera;
    for(TActorIterator<AActor> It(PC->GetWorld());It;++It){
        for(const auto& Tag:It->Tags){
            FString Key=Tag.ToString();
            if(Key.RemoveFromStart(TEXT("CDSGroup_")))Members.FindOrAdd(Key).Add(*It);
        }
    }
    ApplyDispatchSurface(Members.FindRef(TEXT("MNPZ")));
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
    if(Panel->IsInViewport())Panel->RemoveFromParent();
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
    if(const auto* Record=Domain.Records.Find(FDispatchDomain::Key(Actor)))return Record->Title;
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
    Selection.Reset(); ObjectId.Reset(); Section=INDEX_NONE;
    if(Key!=TEXT("MNPZ"))Fleet=false;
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
            if(Plant && !Actor->ActorHasTag(Fleet?TEXT("Impulse.Vehicle"):TEXT("Impulse.Unit")))continue;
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
    if(Id==TEXT("board/open")||Id==TEXT("board/return")||(Id==TEXT("Back")&&BoardDrill)){
        BoardOpen=true;BoardDrill=false;BoardMenu=0;BoardNotice.Reset();
        BoardView=FBoardPlan::Build(Domain,Board);
        Panel->Refresh();return;
    }
    if(BoardOpen&&Id==TEXT("Spatial")){Display(!Spatial);return;}
    if(BoardOpen){
        if(Id==TEXT("Back")||Id==TEXT("board/close")){
            BoardOpen=false;BoardMenu=0;Panel->Refresh();return;
        }
        BoardNotice.Reset();
        if(Id.StartsWith(TEXT("board/section/"))){
            const int32 Index=FCString::Atoi(*Id.Mid(14));
            if(BoardView.Sections.IsValidIndex(Index)){BoardSection=Index;Panel->Refresh();}
            return;
        }
        if(Id==TEXT("board/roles")||Id==TEXT("board/metrics")){
            const int32 Mode=Id==TEXT("board/roles")?1:2;
            BoardMenu=BoardMenu==Mode?0:Mode;Panel->Refresh();return;
        }
        BoardMenu=0;
        if(Id==TEXT("board/compare")||Id==TEXT("board/problems")||Id==TEXT("board/coverage"))Board.Query.Reset();
        if(Id==TEXT("board/compose")){
            const FString Query=GoalDraft.TrimStartAndEnd();
            const auto Result=FBoardPlan::Compose(Domain,Query);
            if(!Result.Total){BoardNotice=Result.Explanation;Panel->Refresh();return;}
            Board=FBoardSpec{};Board.Query=Query;BoardSection=0;
        }
        else if(Id==TEXT("board/compare"))Board.Goal=EBoardGoal::Compare;
        else if(Id==TEXT("board/problems"))Board.Goal=EBoardGoal::Exceptions;
        else if(Id==TEXT("board/coverage"))Board.Goal=EBoardGoal::Coverage;
        else if(Id==TEXT("board/critical"))Board.CriticalOnly=!Board.CriticalOnly;
        else if(Id==TEXT("board/auto")){Board.Metric.Reset();Board.Unit.Reset();}
        else if(Id.StartsWith(TEXT("board/role/"))){
            const int32 I=FCString::Atoi(*Id.Mid(11));
            if(!BoardView.Roles.IsValidIndex(I))return;
            Board.Role=BoardView.Roles[I];
        }else if(Id.StartsWith(TEXT("board/metric/"))){
            const int32 I=FCString::Atoi(*Id.Mid(13));
            if(!BoardView.Choices.IsValidIndex(I))return;
            Board.Metric=BoardView.Choices[I].Id;Board.Unit=BoardView.Choices[I].Unit;
        }else if(Id==TEXT("board/save")){
            BoardNotice=Board.Save()?TEXT("Настройка сохранена"):TEXT("Не удалось сохранить настройку");
        }else if(Id==TEXT("board/restore")){
            FBoardSpec Saved;
            if(!Saved.Restore())BoardNotice=TEXT("Нет доступной настройки");
            else if(!Saved.Role.IsEmpty()&&!Domain.Roles.Contains(Saved.Role))BoardNotice=TEXT("Сохранённая область недоступна");
            else{Board=Saved;BoardSection=0;GoalDraft=Board.Query;BoardNotice=TEXT("Настройка загружена");}
        }else if(Id==TEXT("board/reload")){
            FDispatchDomain Next;
            if(Next.Load()){Domain=MoveTemp(Next);BoardNotice=TEXT("Снимок перечитан");}
            else BoardNotice=TEXT("Ошибка чтения. Сохранён прежний снимок");
        }else if(Id.StartsWith(TEXT("board/focus/"))){
            const FString Key=Id.Mid(12);
            if(!BoardView.Items.ContainsByPredicate([&](const auto& Entry){return Entry.Id==Key;}))return;
            Fleet=false;SelectGroup(TEXT("MNPZ"));
            const int32 Index=Entries.IndexOfByPredicate([&](const auto& A){return FDispatchDomain::Key(A.Get())==Key;});
            if(Index!=INDEX_NONE){
                BoardOpen=false;BoardDrill=true;Page=Index/PageSize;
                Execute(FString::Printf(TEXT("item/%d"),Index));return;
            }
            BoardNotice=TEXT("Объект не найден в сцене");
        }
        BoardView=FBoardPlan::Build(Domain,Board);
        Panel->Refresh();return;
    }
    if(Id==TEXT("Products")||Id==TEXT("Fleet")||Id==TEXT("Units"))BoardDrill=false;
    if(Id.StartsWith(TEXT("section/"))){
        const int32 Index=FCString::Atoi(*Id.Mid(8));
        Section=Index==Section?INDEX_NONE:Index;
        Panel->Refresh();return;
    }
    if(Id==TEXT("Products")){Products=true;Chain=INDEX_NONE;Stage=0;Panel->Refresh();return;}
    if(Id==TEXT("CloseProducts")){Products=false;Chain=INDEX_NONE;Stage=0;SelectGroup(TEXT("MNPZ"));Panel->Refresh();return;}
    if(Id.StartsWith(TEXT("chain/"))||Id==TEXT("Forward")||Id==TEXT("Rewind")){
        if(Id.StartsWith(TEXT("chain/"))){
            const int32 Index=FCString::Atoi(*Id.Mid(6));
            if(!Domain.Chains.IsValidIndex(Index))return;
            Chain=Index;Stage=0;Products=true;
        }
        if(!Domain.Chains.IsValidIndex(Chain))return;
        const auto& Steps=Domain.Chains[Chain].Steps;
        Stage=FMath::Clamp(Stage+(Id==TEXT("Forward")?1:Id==TEXT("Rewind")?-1:0),0,Steps.Num()-1);
        const auto& S=Steps[Stage];
        Fleet=false;
        SelectGroup(S.Target.IsEmpty()?S.Layer:FString(TEXT("MNPZ")));
        if(!S.Target.IsEmpty()){
            const int32 I=Entries.IndexOfByPredicate([&](const auto& A){return FDispatchDomain::Key(A.Get())==S.Target;});
            if(I!=INDEX_NONE){Execute(FString::Printf(TEXT("item/%d"),I));return;}
        }
        Panel->Refresh();return;
    }
    if(Id==TEXT("Fleet")||Id==TEXT("Units")){
        Fleet=Id==TEXT("Fleet");SelectGroup(TEXT("MNPZ"));Panel->Refresh();return;
    }
    if(Id==TEXT("Back")&&Products){Execute(TEXT("CloseProducts"));return;}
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
        ObjectId=FDispatchDomain::Key(Actor);
        Section=INDEX_NONE;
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
void UDispatchSession::ObserveSnapshot(){
    if(!BoardOpen||!Panel)return;
    const FDateTime Stamp=IFileManager::Get().GetTimeStamp(*(FPaths::ProjectContentDir()/TEXT("ImpulsAI/Dispatch/domain.json")));
    if(Stamp!=SnapshotStamp){
        SnapshotStamp=Stamp;
        Execute(TEXT("board/reload"));
    }
}
void UDispatchSession::Finish(){
    if(PC)PC->GetWorldTimerManager().ClearTimer(BoardTimer);
    if(PC)PC->GetWorldTimerManager().ClearTimer(TrafficTimer);
    if(Traffic)Traffic->Report();
    Traffic.Reset();
    for(auto& Ref:Suppressed)if(Ref.IsValid())Ref->SetActorHiddenInGame(false);
    Suppressed.Reset();
    if(PC&&PC->InputComponent)PC->InputComponent->ClearBindingsForObject(this);
    if(Panel&&Panel->IsInViewport())Panel->RemoveFromParent();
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
    OK &= ObjectId==TEXT("AVT-6")&&Domain.Records.Num()==65&&Domain.Metrics.FindRef(ObjectId).Num()==5;
    Execute(TEXT("section/0"));OK &= Section==0;
    Execute(TEXT("Back"));Execute(TEXT("Fleet"));OK &= Entries.Num()==38;
    Execute(TEXT("item/0"));OK &= Domain.Records.Contains(ObjectId);
    Execute(TEXT("Units"));OK &= Entries.Num()==27;
    OK &= Domain.Chains.Num()==6;
    int32 Visited=0;
    for(int32 I=0;I<Domain.Chains.Num();++I){
        Execute(FString::Printf(TEXT("chain/%d"),I));
        for(int32 J=0;J<Domain.Chains[I].Steps.Num();++J){
            if(J)Execute(TEXT("Forward"));
            const auto& S=Domain.Chains[I].Steps[J];
            OK &= Chain==I&&Stage==J&&(S.Target.IsEmpty()?Group==S.Layer:ObjectId==S.Target);
            ++Visited;
        }
    }
    Execute(TEXT("CloseProducts"));Execute(TEXT("item/0"));
    Execute(TEXT("board/open"));
    OK &= BoardView.Total==27&&BoardView.WithData==16&&BoardView.Alerts==13&&BoardView.Critical==6&&BoardView.Items.Num()==23;
    Execute(TEXT("Spatial"));OK &= Spatial&&BoardOpen;Execute(TEXT("Spatial"));
    Execute(TEXT("board/critical"));
    for(const auto& R:BoardView.Items)OK &= R.Severity==3;
    Execute(TEXT("board/focus/AVT-6"));
    OK &= BoardDrill&&ObjectId==TEXT("AVT-6");
    Execute(TEXT("Back"));OK &= BoardOpen&&Board.CriticalOnly;
    Execute(TEXT("board/compare"));OK &= BoardView.WithData==15;
    FBoardSpec BadChoice=Board;BadChoice.Metric=TEXT("gtr");BadChoice.Unit=TEXT("t");
    const auto Empty=FBoardPlan::Build(Domain,BadChoice);
    OK &= Empty.MissingChoice&&Empty.Items.IsEmpty()&&Empty.WithData==0;
    Execute(TEXT("board/role/1"));OK &= Board.Role==TEXT("MNPZ.P0")&&BoardView.Total==6;
    Execute(TEXT("board/metric/0"));OK &= !Board.Metric.IsEmpty();
    Execute(TEXT("board/save"));const FString SelectedMetric=Board.Metric;
    Execute(TEXT("board/coverage"));Execute(TEXT("board/role/0"));
    OK &= BoardView.Total==27&&BoardView.Unassigned==12;
    Execute(TEXT("board/restore"));OK &= Board.Goal==EBoardGoal::Compare&&Board.Metric==SelectedMetric&&Board.Role==TEXT("MNPZ.P0");
    Execute(TEXT("board/reload"));OK &= BoardNotice==TEXT("Снимок перечитан");
    Board=FBoardSpec{};Execute(TEXT("board/open"));
    UE_LOG(LogTemp,Display,TEXT("BOARD_CHECK %s objects=%d coverage=%d alerts=%d critical=%d results=%d"),OK?TEXT("PASS"):TEXT("FAIL"),BoardView.Total,BoardView.WithData,BoardView.Alerts,BoardView.Critical,BoardView.Items.Num());
    GoalDraft=TEXT("Сравни GTR и выход светлых");Execute(TEXT("board/compose"));
    bool Semantic=BoardView.Sections.Num()==2&&BoardView.WithData>=15&&BoardView.Sections[0].Bars;
    Execute(TEXT("board/section/1"));Semantic &= BoardSection==1;
    Execute(TEXT("board/save"));Execute(TEXT("board/coverage"));Execute(TEXT("board/restore"));
    Semantic &= Board.Query==TEXT("Сравни GTR и выход светлых")&&BoardView.Sections.Num()==2;
    auto Test=[this](const TCHAR* Text){return FBoardPlan::Compose(Domain,Text);};
    auto Below=Test(TEXT("GTR ниже плана"));
    Semantic &= !Below.Items.IsEmpty();
    for(const auto& R:Below.Items)Semantic &= R.Difference<0;
    auto Single=Test(TEXT("Покажи GTR АВТ-6"));
    Semantic &= Single.Total==1&&Single.Items.Num()==1&&!Single.Sections[0].Bars;
    Semantic &= !Test(TEXT("Сравни GTR и температуру")).Total&&!Test(TEXT("GTR за неделю")).Total;
    auto Threshold=Test(TEXT("GTR ниже 90,5%"));
    Semantic &= !Threshold.Items.IsEmpty();
    for(const auto& R:Threshold.Items)Semantic &= R.Value<90.5;
    Semantic &= !Test(TEXT("Загрузка выше 80%")).Total;
    Semantic &= Test(TEXT("Критические отклонения")).Critical==6;
    Semantic &= Test(TEXT("Где нет GTR")).Items.Num()==12;
    Semantic &= Test(TEXT("Загрузка производства 1")).Total==6;
    UE_LOG(LogTemp,Display,TEXT("GOAL_CHECK %s sections=%d below=%d single=%d"),Semantic?TEXT("PASS"):TEXT("FAIL"),BoardView.Sections.Num(),Below.Items.Num(),Single.Total);
    OK &= Semantic;
    UE_LOG(LogTemp,Display,TEXT("DOMAIN_CHECK records=%d steps=%d selected=%s"),Domain.Records.Num(),Visited,*ObjectId);
    UE_LOG(LogTemp,Display,TEXT("CDS_CHECK %s layers=%d panel=%s"),OK?TEXT("PASS"):TEXT("FAIL"),Members.Num(),*Panel->GetClass()->GetName());
    FScreenshotRequest::RequestScreenshot(TEXT("CDS.png"),true,false);
    FTimerHandle Timer;
    PC->GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateLambda([](){FPlatformMisc::RequestExit(false);}),2.f,false);
}
