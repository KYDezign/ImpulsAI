#include "GoalBoard.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace GoalLanguage {
FString Normalize(FString Text){
    Text.ToLowerInline();
    for(TCHAR& C:Text){
        if(C>=0x410&&C<=0x42F)C+=32;
        if(C==0x401||C==0x451)C=0x435;
        if(C==0x2013||C==0x2011||C==0x2014)C='-';
        if(FString(TEXT(",?!:;()«»\n\t")).Contains(FString::Chr(C)))C=' ';
    }
    Text.TrimStartAndEndInline();Text.RemoveFromEnd(TEXT("."));return Text;
}
bool Matches(const FString& Word,const FString& Patterns){
    TArray<FString> Tokens;
    Patterns.ParseIntoArrayWS(Tokens);
    for(const auto& T:Tokens)
        if(T.EndsWith(TEXT("*"))?Word.StartsWith(T.LeftChop(1)):Word==T)return true;
    return false;
}
struct FIntent {
    TSet<FString> Ops,Metrics,Assets,Roles;
    FString Unknown;
    TOptional<double> Limit;
    bool Percent=false;
};
bool Read(const FDispatchDomain& D,const FString& Query,FIntent& Intent){

    FString Raw,Neutral;
    TSharedPtr<FJsonObject> Root;
    double Version=0;
    if(!FFileHelper::LoadFileToString(Raw,*(FPaths::ProjectContentDir()/TEXT("ImpulsAI/Dispatch/intent.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Root)||!Root||
       !Root->TryGetNumberField(TEXT("version"),Version)||Version!=1||
       !Root->TryGetStringField(TEXT("neutral"),Neutral))return false;
    TMap<FString,FString> Terms,Functions,Ops;
    auto Load=[&](const TCHAR* Key,TMap<FString,FString>& Out){
        const TSharedPtr<FJsonObject>* Obj=nullptr;
        if(!Root->TryGetObjectField(Key,Obj)||!Obj||!Obj->IsValid())return false;
        for(const auto& P:(*Obj)->Values){
            FString Words;
            if(!P.Value->TryGetString(Words))return false;
            Out.Add(FString(P.Key),Words);
        }
        return !Out.IsEmpty();
    };
    if(!Load(TEXT("metrics"),Terms)||!Load(TEXT("roles"),Functions)||!Load(TEXT("operations"),Ops))return false;
    FString RawText=Query;
    for(int32 I=1;I+1<RawText.Len();++I)
        if(RawText[I]==','&&FChar::IsDigit(RawText[I-1])&&FChar::IsDigit(RawText[I+1]))RawText[I]='.';
    FString Text=Normalize(RawText);
    Text.ReplaceInline(TEXT(" %"),TEXT("%"));
    Text.ReplaceInline(TEXT("не хватает"),TEXT("нет"));
    TArray<FString> Words;
    Text.ParseIntoArrayWS(Words);
    for(int32 I=0;I<Words.Num();++I){
        const FString& W=Words[I];
        if(W.StartsWith(TEXT("производств"))&&Words.IsValidIndex(I+1)&&Words[I+1].IsNumeric()){
            const FString Name=TEXT("производство ")+Words[++I];
            bool Found=false;
            for(const auto& P:D.Roles)if((Normalize(P.Value)+TEXT(" ")).StartsWith(Name+TEXT(" "))){
                Intent.Roles.Add(P.Key); Found=true;
            }
            if(!Found)Intent.Unknown=Name;
            continue;
        }
        FString Number=W;
        const bool Percent=Number.RemoveFromEnd(TEXT("%"));
        if(I>0&&(Words[I-1]==TEXT("выше")||Words[I-1]==TEXT("ниже"))&&Number.IsNumeric()){
            double Parsed=0;
            if(!Intent.Limit.IsSet()&&LexTryParseString(Parsed,*Number)&&FMath::IsFinite(Parsed)){
                Intent.Limit=Parsed;Intent.Percent=Percent;continue;
            }
        }
        bool Known=false;
        for(const auto& P:D.Records){
            if(P.Value.Type!=TEXT("Installation")||P.Value.Location!=TEXT("MNPZ"))continue;
            const auto Title=Normalize(P.Value.Title);
            if(Normalize(P.Key)==W||Title==W||(W.Contains(TEXT("-"))&&Title.EndsWith(TEXT("-")+W))||Title.StartsWith(W+TEXT(" ·"))){
                if(!W.IsNumeric()){Intent.Assets.Add(P.Key);Known=true;}
            }
            if(!P.Value.Role.IsEmpty()&&W==Normalize(P.Value.Role)){Intent.Roles.Add(P.Value.Role);Known=true;}
            if(const auto* Lines=D.Metrics.Find(P.Key))for(const auto& M:*Lines)
                if(Normalize(M.Id)==W||Normalize(M.Title)==W){Intent.Metrics.Add(M.Id);Known=true;}
        }
        auto Collect=[&](const auto& Dict,auto& Set){
            for(const auto& P:Dict)if(Matches(W,P.Value)){Set.Add(P.Key);Known=true;}
        };
        Collect(Functions,Intent.Roles);Collect(Terms,Intent.Metrics);Collect(Ops,Intent.Ops);
        if(!Known&&!Matches(W,Neutral))Intent.Unknown=W;
    }
    return true;
}
}
FBoardPlan FBoardPlan::Compose(const FDispatchDomain& D,const FString& Query){
    FBoardPlan Out;
    Out.Title=TEXT("По вашей цели");
    auto Ask=[](const FString& Message){
        FBoardPlan Error;Error.Title=TEXT("Уточните цель");Error.Explanation=Message;return Error;
    };
    if(Query.IsEmpty()||Query.Len()>300)return Ask(TEXT("Введите цель до 300 символов."));
    GoalLanguage::FIntent Q;
    if(!GoalLanguage::Read(D,Query,Q))return Ask(TEXT("Словарь целей недоступен."));
    if(!Q.Unknown.IsEmpty())return Ask(TEXT("Не удалось распознать «")+Q.Unknown+TEXT("». Пример — «Сравни GTR и выход светлых»."));
    auto Has=[&](const TCHAR* Op){return Q.Ops.Contains(Op);};
    bool Low=Has(TEXT("lowest")),High=Has(TEXT("highest")),Under=Has(TEXT("under")),Over=Has(TEXT("over"));
    bool Missing=Has(TEXT("missing")),Critical=Has(TEXT("critical")),Alerts=Critical||Has(TEXT("alerts"));
    if(Q.Limit.IsSet()&&(Q.Metrics.Num()!=1||(!Under&&!Over)||Q.Ops.Contains(TEXT("facts"))))
        return Ask(TEXT("Для порога укажите один показатель и число. Например, GTR ниже 90%."));
    if((Low&&High)||(Under&&Over)||(Missing&&(Low||High||Under||Over||Alerts||Has(TEXT("compare")))))
        return Ask(TEXT("Разделите разные условия на две цели."));
    if(Q.Metrics.IsEmpty()&&(High||Low||Under||Over))return Ask(TEXT("Укажите показатель для отбора. Например, GTR ниже плана."));
    if(Q.Metrics.IsEmpty()&&Q.Assets.IsEmpty()&&Q.Ops.IsEmpty())return Ask(TEXT("Укажите показатель или задачу. Например, поиск отклонений."));
    FDispatchDomain Scope;
    for(const auto& P:D.Records){
        const auto& R=P.Value;
        if(R.Type!=TEXT("Installation")||R.Location!=TEXT("MNPZ")||
            (!Q.Roles.IsEmpty()&&!Q.Roles.Contains(R.Role))||(!Q.Assets.IsEmpty()&&!Q.Assets.Contains(P.Key)))continue;
        Scope.Records.Add(P.Key,R);
        if(R.Role.IsEmpty())++Out.Unassigned;
        if(const auto* Lines=D.Metrics.Find(P.Key))for(const auto& M:*Lines)
            if(Q.Metrics.IsEmpty()||Q.Metrics.Contains(M.Id))Scope.Metrics.FindOrAdd(P.Key).Add(M);
    }
    Out.Total=Scope.Records.Num();
    if(!Out.Total||(!Q.Assets.IsEmpty()&&Out.Total!=Q.Assets.Num()))return Ask(TEXT("Проверьте принадлежность установок к производству."));
    if(Q.Metrics.IsEmpty()&&(Missing||Alerts)){
        FBoardSpec S;S.Goal=Missing?EBoardGoal::Coverage:EBoardGoal::Exceptions;S.CriticalOnly=Critical;
        auto Result=Build(Scope,S);
        Result.IsCoverage=Missing;
        if(Critical)Result.Title=TEXT("Критические отклонения");
        return Result;
    }
    TSet<FString> Covered,Warnings,Severe;
    for(const auto& P:Scope.Metrics)for(const auto& M:P.Value){
        Covered.Add(P.Key);
        if(M.Severity==2||M.Severity==3)Warnings.Add(P.Key);
        if(M.Severity==3)Severe.Add(P.Key);
    }
    Out.WithData=Covered.Num();Out.Alerts=Warnings.Num();Out.Critical=Severe.Num();
    Out.IsCoverage=Missing;
    Out.Title=Missing?TEXT("Пробелы в данных"):Low||High?TEXT("Рейтинг по факту"):Under?TEXT("Ниже плана"):Over?TEXT("Выше плана"):Critical?TEXT("Критические"):Alerts?TEXT("Отклонения"):TEXT("План и факт");
    Out.Explanation=Missing?TEXT("Для каждого показателя — установки без значения."):
        Low?TEXT("По возрастанию факта."):High?TEXT("По убыванию факта."):TEXT("План → факт. Сначала наибольшие расхождения.");
    if(Q.Limit.IsSet())Out.Title=FString(Under?TEXT("Ниже "):TEXT("Выше "))+FString::SanitizeFloat(Q.Limit.GetValue(),0)+(Q.Percent?TEXT("%"):TEXT(""));
    if(Critical)Out.Explanation+=TEXT(" Только критические статусы.");
    else if(Alerts)Out.Explanation+=TEXT(" Только статусы отклонения.");
    FBoardSpec Auto;Auto.Goal=EBoardGoal::Compare;
    const auto Catalog=Build(Scope,Auto);
    TArray<FDispatchMetric> Choices=Catalog.Choices;
    if(Q.Metrics.IsEmpty()&&Has(TEXT("compare"))&&!Choices.IsEmpty()){
        int32 Best=0;
        FDispatchMetric Selected;
        for(const auto& C:Choices){
            int32 N=0;
            for(const auto& P:Scope.Metrics)for(const auto& M:P.Value)if(C.Id==M.Id&&C.Unit==M.Unit)++N;
            if(N>Best){Best=N;Selected=C;}
        }
        Choices={Selected};Out.Explanation+=TEXT(" Выбран показатель с наибольшим охватом.");
    }
    for(const auto& Id:Q.Metrics)if(!Choices.ContainsByPredicate([&](const auto& M){return M.Id==Id;})){
        FDispatchMetric Absent;Absent.Id=Id;Absent.Title=Id;Choices.Add(Absent);
    }
    Choices.Sort([](const auto& A,const auto& B){return A.Id==B.Id?A.Unit<B.Unit:A.Id<B.Id;});
    if(Q.Limit.IsSet()&&(Choices.Num()!=1||Choices[0].Unit.IsEmpty()||(Q.Percent&&Choices[0].Unit!=TEXT("%"))))
        return Ask(TEXT("Проверьте единицу измерения выбранного показателя."));
    for(const auto& C:Choices){
        FBoardSection Section;
        Section.Caption=C.Title+(C.Unit.IsEmpty()?FString():TEXT(" · ")+C.Unit);
        Section.Start=Out.Items.Num();
        for(const auto& P:Scope.Records){
            auto* Lines=Scope.Metrics.Find(P.Key);
            auto* M=Lines?Lines->FindByPredicate([&](const auto& V){return V.Id==C.Id&&V.Unit==C.Unit;}):nullptr;
            if(!M){if(Missing)Out.Items.Add(FBoardItem{P.Key,P.Value.Title,TEXT("Нет значения"),2});continue;}
            ++Section.Count;
            if(Missing||(Critical&&M->Severity!=3)||(Alerts&&M->Severity!=2&&M->Severity!=3))continue;
            const double Diff=M->FactNumber-M->PlanNumber;
            const double Compared=Q.Limit.IsSet()?M->FactNumber-Q.Limit.GetValue():Diff;
            if((Under&&Compared>=0)||(Over&&Compared<=0))continue;
            FBoardItem Item{P.Key,P.Value.Title,M->Plan+TEXT(" → ")+M->Fact+TEXT(" · ")+M->Delta,M->Severity,Diff};
            Item.Value=M->FactNumber;
            Section.Scale=FMath::Max(Section.Scale,FMath::Abs(Item.Value));
            Out.Items.Add(Item);
        }
        Section.End=Out.Items.Num();
        Section.Bars=!Missing&&Section.End-Section.Start>1&&Section.Scale>0;
        if(Section.End>Section.Start){
            MakeArrayView(Out.Items).Slice(Section.Start,Section.End-Section.Start).Sort([=](const auto& A,const auto& B){
                if(Missing)return A.Id<B.Id;
                if((Low||High)&&A.Value!=B.Value)return Low?A.Value<B.Value:A.Value>B.Value;
                if(FMath::Abs(A.Difference)!=FMath::Abs(B.Difference))return FMath::Abs(A.Difference)>FMath::Abs(B.Difference);
                return A.Id<B.Id;
            });
        }
        Out.Sections.Add(Section);
    }
    return Out;
}
