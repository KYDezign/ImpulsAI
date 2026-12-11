#include "DispatchDomain.h"
#include "GameFramework/Actor.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace {
FString DecimalText(double Value){
    return FString::SanitizeFloat(Value,0).Replace(TEXT("."),TEXT(","));
}
FString Lines(const TSharedPtr<FJsonObject>& Data,const TCHAR* Key){
    const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
    TArray<FString> Parts;
    if(Data->TryGetArrayField(Key,Values))for(const auto& V:*Values)Parts.Add(V->AsString());
    return FString::Join(Parts,TEXT("\n"));
}
}
FString FDispatchDomain::Key(const AActor* Actor){
    FString Unit;
    if(Actor)for(const auto& Tag:Actor->Tags){
        FString S=Tag.ToString();
        if(S.RemoveFromStart(TEXT("Impulse.Id.")))return S;
        if(S.RemoveFromStart(TEXT("Impulse.Unit.")))Unit=TEXT("unit.")+S;
    }
    return Unit;
}
bool FDispatchDomain::Load(){
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("ImpulsAI/Dispatch/domain.json"))) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root.IsValid() ||
       Root->GetIntegerField(TEXT("version"))!=1 || Root->GetStringField(TEXT("quality"))!=TEXT("demo"))return false;
    for(auto Key:{TEXT("functions"),TEXT("entities"),TEXT("metrics")})
        if(!Root->HasTypedField<EJson::Object>(Key))return false;
    if(!Root->HasTypedField<EJson::Array>(TEXT("chains")))return false;
    Period=Root->GetStringField(TEXT("period"));
    for(const auto& P:Root->GetObjectField(TEXT("functions"))->Values){
        auto V=P.Value->AsObject();
        if(!V)return false;
        Roles.Add(FString(P.Key),V->GetStringField(TEXT("title")));
    }
    for(const auto& P:Root->GetObjectField(TEXT("entities"))->Values){
        auto V=P.Value->AsObject();
        if(!V||!V->HasTypedField<EJson::Object>(TEXT("details")))return false;
        auto& R=Records.Add(FString(P.Key));
        R.Title=V->GetStringField(TEXT("title"));
        R.Location=V->GetStringField(TEXT("location"));
        R.Type=V->GetStringField(TEXT("type"));
        R.Role=V->GetStringField(TEXT("function"));
        R.Summary=Roles.FindRef(R.Role);
        if(R.Summary.IsEmpty())R.Summary=TEXT("Принадлежность требует сверки");
        auto D=V->GetObjectField(TEXT("details"));
        if(R.Type==TEXT("Vehicle")){
            for(auto K:{TEXT("Model"),TEXT("Trip"),TEXT("Cargo"),TEXT("Status"),TEXT("Capacity")}){
                FString Field;
                if(D->TryGetStringField(K,Field))R.Summary+=TEXT("\n")+Field;
            }
        }else{
            for(const auto& T:TArray<TPair<FString,FString>>{{TEXT("inputs"),TEXT("Входящие потоки")},{TEXT("outputs"),TEXT("Выходящие потоки")},{TEXT("equipment"),TEXT("Оборудование")}}){
                FString Section=Lines(D,*T.Key);
                if(!Section.IsEmpty())R.Sections.Emplace(T.Value,Section);
            }
        }
    }
    for(const auto& P:Root->GetObjectField(TEXT("metrics"))->Values){
        auto& Rows=Metrics.Add(FString(P.Key));
        for(auto& Item:P.Value->AsArray()){
            auto V=Item->AsObject();
            double Plan,Fact;
            if(!V||!V->TryGetNumberField(TEXT("plan"),Plan)||!V->TryGetNumberField(TEXT("fact"),Fact))return false;
            FString MetricId,Unit;
            double Severity;
            if(!V->TryGetStringField(TEXT("id"),MetricId)||MetricId.IsEmpty()||
               !V->TryGetStringField(TEXT("unit"),Unit)||Unit.IsEmpty()||
               !V->TryGetNumberField(TEXT("st"),Severity)||Severity<0||Severity>4||Severity!=int32(Severity)||
               !FMath::IsFinite(Plan)||!FMath::IsFinite(Fact)||
               Rows.ContainsByPredicate([&](const auto& X){return X.Id==MetricId;}))return false;
            Rows.Add(FDispatchMetric{V->GetStringField(TEXT("title")),V->GetStringField(TEXT("unit")),DecimalText(Plan),
                DecimalText(Fact),V->GetStringField(TEXT("delta")),int32(Severity),MetricId,Plan,Fact});
        }
    }
    for(const auto& Item:Root->GetArrayField(TEXT("chains"))){
        auto C=Item->AsObject();
        if(!C||!C->HasTypedField<EJson::Array>(TEXT("steps")))return false;
        auto& Chain=Chains.AddDefaulted_GetRef();
        Chain.Title=C->GetStringField(TEXT("title"));
        for(const auto& Step:C->GetArrayField(TEXT("steps"))){
            auto S=Step->AsObject();
            if(!S)return false;
            Chain.Steps.Add(FDispatchStep{S->GetStringField(TEXT("title")),S->GetStringField(TEXT("layer")),S->GetStringField(TEXT("target")),Lines(S,TEXT("messages"))});
        }
        if(Chain.Steps.IsEmpty())return false;
    }
    return !Records.IsEmpty()&&!Metrics.IsEmpty();
}
