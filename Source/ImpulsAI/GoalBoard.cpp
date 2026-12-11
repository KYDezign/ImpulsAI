#include "GoalBoard.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Serialization/JsonSerializer.h"

namespace {
FString PresetPath(){
    return FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("CDSCheck"))?
        TEXT("Automation/Board-v1.json"):TEXT("Dashboards/Board-v1.json"));
}
FString GoalId(EBoardGoal G){
    if(G==EBoardGoal::Exceptions)return TEXT("exceptions");
    return G==EBoardGoal::Compare?TEXT("compare"):TEXT("coverage");
}
FString Delta(double N){
    return (N>0?FString(TEXT("+")):FString())+FString::SanitizeFloat(N,0).Replace(TEXT("."),TEXT(","));
}
}
bool FBoardSpec::Save()const{
    FString Data;
    auto W=TJsonWriterFactory<>::Create(&Data);
    W->WriteObjectStart();
    W->WriteValue(TEXT("version"),Query.IsEmpty()?1:2);
    if(!Query.IsEmpty())W->WriteValue(TEXT("query"),Query);
    W->WriteValue(TEXT("goal"),GoalId(Goal));
    W->WriteValue(TEXT("role"),Role);
    W->WriteValue(TEXT("metric"),Metric);
    W->WriteValue(TEXT("unit"),Unit);
    W->WriteValue(TEXT("critical"),Goal==EBoardGoal::Exceptions&&CriticalOnly);
    W->WriteObjectEnd();
    if(!W->Close())return false;
    auto& Files=IFileManager::Get();
    const FString Path=PresetPath(),Temp=Path+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if(!Files.MakeDirectory(*FPaths::GetPath(Path),true) ||
       !FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
       !Files.Move(*Path,*Temp,true,false,false,true)){
        Files.Delete(*Temp);return false;
    }
    return true;
}
bool FBoardSpec::Restore(){
    FString Data,G;
    TSharedPtr<FJsonObject> Root;
    FBoardSpec Next;
    double Version;
    if(!FFileHelper::LoadFileToString(Data,*PresetPath())||Data.Len()>4096||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Root)||!Root||
       !Root->TryGetNumberField(TEXT("version"),Version)||(Version!=1&&Version!=2)||
       (Version==2&&(!Root->TryGetStringField(TEXT("query"),Next.Query)||Next.Query.IsEmpty()||Next.Query.Len()>300))||
       !Root->TryGetStringField(TEXT("goal"),G)||!Root->TryGetStringField(TEXT("role"),Next.Role)||
       !Root->TryGetStringField(TEXT("metric"),Next.Metric)||!Root->TryGetStringField(TEXT("unit"),Next.Unit)||
       !Root->TryGetBoolField(TEXT("critical"),Next.CriticalOnly))return false;
    if(G==TEXT("compare"))Next.Goal=EBoardGoal::Compare;
    else if(G==TEXT("coverage"))Next.Goal=EBoardGoal::Coverage;
    else if(G!=TEXT("exceptions"))return false;
    *this=Next;return true;
}
FBoardPlan FBoardPlan::Build(const FDispatchDomain& D,const FBoardSpec& S){
    if(!S.Query.IsEmpty())return Compose(D,S.Query);
    FBoardPlan B;
    const bool Compare=S.Goal==EBoardGoal::Compare;
    const bool Coverage=S.Goal==EBoardGoal::Coverage;
    B.Title=Compare?TEXT("Сравнение установок"):Coverage?TEXT("Полнота данных"):TEXT("Отклонения от плана");
    B.Explanation=Compare?TEXT("Факт минус план. Сначала наибольшее расхождение по модулю."):
        Coverage?TEXT("Установки без показателей или подтверждённой функции."):
        TEXT("По статусу из источника. Сначала критические отклонения.");
    TArray<FString> Keys;
    B.Roles.Add(TEXT(""));
    for(const auto& Pair:D.Records){
        const auto& R=Pair.Value;
        if(R.Type!=TEXT("Installation")||R.Location!=TEXT("MNPZ"))continue;
        if(!R.Role.IsEmpty())B.Roles.AddUnique(R.Role);
        if(!S.Role.IsEmpty()&&S.Role!=R.Role)continue;
        Keys.Add(Pair.Key);
        if(const auto* Rows=D.Metrics.Find(Pair.Key))for(const auto& M:*Rows){
            if(!B.Choices.ContainsByPredicate([&](const auto& X){return X.Id==M.Id&&X.Unit==M.Unit;}))B.Choices.Add(M);
        }
    }
    B.Roles.Sort();
    B.Choices.Sort([](const auto& A,const auto& C){return A.Id==C.Id?A.Unit<C.Unit:A.Id<C.Id;});
    B.Total=Keys.Num();
    const auto* Choice=B.Choices.FindByPredicate([&](const auto& M){return M.Id==S.Metric&&M.Unit==S.Unit;});
    if(Compare&&S.Metric.IsEmpty()){
        int32 Best=0;
        for(const auto& M:B.Choices){
            int32 Count=0;
            for(const auto& K:Keys)if(const auto* Rows=D.Metrics.Find(K))
                Count+=Rows->ContainsByPredicate([&](const auto& X){return M.Id==X.Id&&M.Unit==X.Unit;})?1:0;
            if(Count>Best){Best=Count;Choice=&M;}
        }
    }
    if(Compare){
        B.MissingChoice=!Choice;
        if(Choice)B.Indicator=Choice->Title+TEXT(" · ")+Choice->Unit;
    }
    for(const auto& Key:Keys){
        const auto& R=D.Records.FindChecked(Key);
        const auto* Rows=D.Metrics.Find(Key);
        const bool Has=Rows&&!Rows->IsEmpty();
        if(R.Role.IsEmpty())++B.Unassigned;
        if(!Compare&&Has)++B.WithData;
        if(Coverage){
            if(!Has||R.Role.IsEmpty())B.Items.Add(FBoardItem{Key,R.Title,
                !Has?(R.Role.IsEmpty()?TEXT("Нет показателей и функции"):TEXT("Нет показателей")):TEXT("Требуется сверить функцию"),2});
            continue;
        }
        if(!Has)continue;
        bool Alert=false,Severe=false;
        for(const auto& M:*Rows){
            if(Compare){
                if(!Choice||M.Id!=Choice->Id||M.Unit!=Choice->Unit)continue;
                ++B.WithData;
            }
            Alert|=M.Severity==2||M.Severity==3;
            Severe|=M.Severity==3;
            if(!Compare&&M.Severity!=3&&(S.CriticalOnly||M.Severity!=2))continue;
            const double Difference=M.FactNumber-M.PlanNumber;
            FString Detail=Compare?TEXT("Δ ")+Delta(Difference)+(M.Unit==TEXT("%")?TEXT(" п.п."):TEXT(" ")+M.Unit):M.Title+TEXT("  ·  ")+M.Delta;
            Detail+=TEXT("\n")+M.Plan+TEXT("  →  ")+M.Fact+TEXT(" ")+M.Unit;
            B.Items.Add(FBoardItem{Key,R.Title,Detail,M.Severity,Difference});
        }
        if(Alert)++B.Alerts;
        if(Severe)++B.Critical;
    }
    B.Items.Sort([Compare](const auto& A,const auto& C){
        if(Compare&&FMath::Abs(A.Difference)!=FMath::Abs(C.Difference))return FMath::Abs(A.Difference)>FMath::Abs(C.Difference);
        if(!Compare&&A.Severity!=C.Severity)return A.Severity>C.Severity;
        return A.Id==C.Id?A.Detail<C.Detail:A.Id<C.Id;
    });
    return B;
}
