#include "PlantTraffic.h"
#include "GameFramework/Actor.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace {
constexpr double Clearance=1350.;
FVector ReadPoint(const TSharedPtr<FJsonValue>& Value){
    const auto& A=Value->AsArray();
    return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());
}
double Distance2(const FVector& P,const FVector& A,const FVector& B){
    const FVector2D Start(A),D=FVector2D(B)-Start,Delta=FVector2D(P)-Start;
    const double T=FMath::Clamp((Delta|D)/FMath::Max(1e-8,D.SizeSquared()),0.,1.);
    return (Delta-D*T).SizeSquared();
}
}

void FPlantTraffic::Init(const TArray<TWeakObjectPtr<AActor>>& Actors){
    FString Text;
    TSharedPtr<FJsonObject> Root;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("ImpulsAI/Traffic/routes.json")))||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root)||!Root.IsValid()){
        UE_LOG(LogTemp,Error,TEXT("MNPZ traffic data unavailable"));
        return;
    }
    const auto& Obs=Root->GetObjectField(TEXT("obstacles"));
    for(auto& C:Obs->GetArrayField(TEXT("circles")))Cylinders.Add(ReadPoint(C));
    for(auto& V:Obs->GetArrayField(TEXT("boxes"))){
        const auto& Row=V->AsArray();
        FVector2D Center(Row[0]->AsNumber(),Row[1]->AsNumber());
        FVector2D Half(Row[2]->AsNumber()+Clearance,Row[3]->AsNumber()+Clearance);
        Boxes.Emplace(Center-Half,Center+Half);
    }
    for(const auto& Pair:Root->GetObjectField(TEXT("routes"))->Values){
        auto& R=Routes.Add(FString(Pair.Key));
        for(const auto& V:Pair.Value->AsArray()){
            FVector P=ReadPoint(V);
            double Length=R.Points.IsEmpty()?0.:FVector::Distance(P,R.Points.Last());
            if(!R.Points.IsEmpty()&&Length<=1.)continue;
            R.Distance.Add(Length+(R.Distance.IsEmpty()?0.:R.Distance.Last()));
            R.Points.Add(P);
        }
    }
    for(auto& Ref:Actors){
        if(!Ref.IsValid()||!Ref->ActorHasTag(TEXT("Impulse.Vehicle")))continue;
        Ref->SetActorTickEnabled(false);
        FString ID;
        double Offset=-1;
        for(const auto& Tag:Ref->Tags){
            FString S=Tag.ToString();
            if(S.RemoveFromStart(TEXT("Impulse.Id.")))ID=S;
            else if(S.RemoveFromStart(TEXT("TrafficStart_")))Offset=FCString::Atod(*S);
        }
        if(Offset<0 || !Root->GetObjectField(TEXT("fleet"))->HasField(ID))continue;
        const auto& Info=Root->GetObjectField(TEXT("fleet"))->GetObjectField(ID);
        const FString Key=Info->GetStringField(TEXT("route"));
        if(!Routes.Contains(Key)||Routes[Key].Points.Num()<2)continue;
        Fleet.Add(FMover{Ref,Key,Offset,Info->GetNumberField(TEXT("speed")),Key.StartsWith(TEXT("ROAD_"))});
    }
    UE_LOG(LogTemp,Display,TEXT("TRAFFIC_READY vehicles=%d routes=%d"),Fleet.Num(),Routes.Num());
}

bool FPlantTraffic::Clear(const FMover& Self,const FVector& A,const FVector& B)const{
    for(const auto& Other:Fleet)
        if(&Self!=&Other&&Other.Actor.IsValid()&&Distance2(Other.Actor->GetActorLocation(),A,B)<FMath::Square(2.*Clearance))return false;
    FBox2D Span(ForceInit);
    Span+=FVector2D(A);
    Span+=FVector2D(B);
    for(const auto& Box:Boxes)if(Box.Intersect(Span))return false;
    for(const auto& C:Cylinders){
        const double R=C.Z+Clearance;
        if(C.X<Span.Min.X-R||C.X>Span.Max.X+R||C.Y<Span.Min.Y-R||C.Y>Span.Max.Y+R)continue;
        if(Distance2(C,A,B)<R*R)return false;
    }
    return true;
}

void FPlantTraffic::Step(){
    for(auto& V:Fleet){
        if(!V.Actor.IsValid())continue;
        const FRoute& R=Routes.FindChecked(V.Route);
        double Next=V.Offset+V.Speed*.05;
        if(Next>R.Distance.Last()||Next<0.){
            if(V.Loop)Next=FMath::Fmod(Next+R.Distance.Last(),R.Distance.Last());
            else{V.Speed=-V.Speed;continue;}
        }
        int32 I=1;
        while(I<R.Distance.Num()-1&&R.Distance[I]<Next)++I;
        const double T=(Next-R.Distance[I-1])/(R.Distance[I]-R.Distance[I-1]);
        const FVector Target=FMath::Lerp(R.Points[I-1],R.Points[I],T);
        const FVector Current=V.Actor->GetActorLocation();
        if(FVector::Dist(Current,Target)>100.||!Clear(V,Current,Target)){++Blocked;continue;}
        const double Yaw=(R.Points[I]-R.Points[I-1]).Rotation().Yaw;
        if(V.Actor->SetActorLocationAndRotation(Target,FRotator(0,Yaw,0),false,nullptr,ETeleportType::None)){
            V.Offset=Next;
            ++Moves;
        }
    }
}
void FPlantTraffic::Report()const{
    int32 Conflicts=0;
    for(int32 I=0;I<Fleet.Num();++I)for(int32 J=0;J<I;++J){
        const auto& A=Fleet[I].Actor;
        const auto& B=Fleet[J].Actor;
        if(A.IsValid()&&B.IsValid()&&FVector::Dist2D(A->GetActorLocation(),B->GetActorLocation())<2.*Clearance)++Conflicts;
    }
    UE_LOG(LogTemp,Display,TEXT("TRAFFIC_CHECK vehicles=%d moves=%d blocked=%d conflicts=%d"),Fleet.Num(),Moves,Blocked,Conflicts);
}
