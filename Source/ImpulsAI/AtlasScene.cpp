#include "AtlasStore.h"
#include "MapMode.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/JsonSerializer.h"

FString UAtlasStore::ApplyScene(const FString& Payload) {
    AMapMode* Mode = GetTypedOuter<AMapMode>();
    UWorld* World = Mode ? Mode->GetWorld() : nullptr;
    TArray<TSharedPtr<FJsonValue>> Rows;
    if (!World || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload), Rows))
        return TEXT("Ошибка чтения объектов сцены");
    TMap<FName,AStaticMeshActor*> Existing;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It) {
        if (It->ActorHasTag(TEXT("AtlasPin")) || It->ActorHasTag(TEXT("AtlasArc"))) {
            It->Destroy();
            continue;
        }
        for (FName Tag : It->Tags) Existing.Add(Tag,*It);
    }
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ImpulsAI/Materials/M_Asset.M_Asset"));
    const FVector Center(1000000,0,0);
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Rod=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto Spawn=[&](FName Tag,UStaticMesh* Mesh,UMaterialInterface* Mat,FVector Location,FVector Scale){
        auto* Actor=World->SpawnActor<AStaticMeshActor>();
        Actor->Tags.Add(Tag);
        auto* Comp=Actor->GetStaticMeshComponent();
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetStaticMesh(Mesh);
        Comp->SetMaterial(0,Mat);
        Actor->SetActorLocation(Location);
        Actor->SetActorScale3D(Scale);
        return Actor;
    };
    if (!Existing.Contains(TEXT("AtlasEarth"))) {
        auto* Globe=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ImpulsAI/Earth/Globe.Globe"));
        auto* Dark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ImpulsAI/Earth/MI_EC_Globe8_Dark.MI_EC_Globe8_Dark"));
        if (!Globe || !Dark) return TEXT("Earth assets unavailable");
        Spawn(TEXT("AtlasEarth"),Globe,Dark,Center,FVector(1));
    }
    TMap<FString,FVector> Points;
    TMap<FString,FString> Links;
    for (const auto& Row : Rows) {
        const auto O=Row->AsObject();
        if (!O.IsValid()) return TEXT("Пустой объект");
        FString Id, Type;
        double X,Y,W,H,Z;
        if (!O->TryGetStringField(TEXT("id"),Id) || Id.IsEmpty() ||
            !O->TryGetStringField(TEXT("type"),Type) || !O->TryGetNumberField(TEXT("x"),X) ||
            !O->TryGetNumberField(TEXT("y"),Y) || !O->TryGetNumberField(TEXT("w"),W) ||
            !O->TryGetNumberField(TEXT("h"),H) || !O->TryGetNumberField(TEXT("z"),Z) ||
            W<=0 || H<=0 || Z<=0)
            return TEXT("Некорректная геометрия");
        double Lat=0,Lon=0;
        if (!O->TryGetNumberField(TEXT("lat"),Lat)||!O->TryGetNumberField(TEXT("lon"),Lon)||
            FMath::Abs(Lat)>90||FMath::Abs(Lon)>180) return TEXT("Invalid coordinates");
        const FVector Unit=FRotator(Lat,-Lon,0).Vector();
        Points.Add(Id,Unit);
        FString Target;
        if (O->TryGetStringField(TEXT("relation"),Target)&&!Target.IsEmpty()) Links.Add(Id,Target);
        auto* Pin=Spawn(TEXT("AtlasPin"),Sphere,Material,Center+Unit*10045,FVector(1.3));
        Pin->Tags.Add(FName(*Id));
        const bool Remote=FMath::Abs(X)>5000 || FMath::Abs(Y)>5000;
        if (Remote) { X=0; Y=0; }
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Type==TEXT("Tank")?
            TEXT("/Game/ImpulsAI/Models/Storage/SM_Tank.SM_Tank"):TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Mesh || !Material) return TEXT("Недоступен ресурс примитива");
        AStaticMeshActor* Actor=Existing.FindRef(FName(*Id));
        if (!Actor) Actor=World->SpawnActor<AStaticMeshActor>();
        if (!Actor) return TEXT("Не удалось создать объект");
        Actor->Tags.AddUnique(FName(*Id));
#if WITH_EDITOR
        FString Label;
        if (!O->TryGetStringField(TEXT("editorLabel"),Label) || Label.IsEmpty()) Label=Type+TEXT("_")+Id.Left(8);
        Actor->SetActorLabel(Label);
        Actor->SetFolderPath(TEXT("World/Assets"));
#endif
        Actor->SetActorHiddenInGame(Remote);
        Actor->SetActorEnableCollision(!Remote);
        UStaticMeshComponent* Comp=Actor->GetStaticMeshComponent();
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetStaticMesh(Mesh);
        Comp->SetMaterial(0,Material);
        const FVector Location(X*100,-Y*100,(Type==TEXT("Land")?-1:1)*Z*50);
        Actor->SetActorLocation(Location);
        Actor->SetActorScale3D(FVector(W,H,Z));
        if (!Actor->GetActorLocation().Equals(Location,1.0)) return TEXT("Расхождение координат сцены");
    }
    for (const auto& Link:Links) {
        const FVector* End=Points.Find(Link.Value);
        if (!End) continue;
        const FVector Start=Points[Link.Key];
        const FQuat Rotation=FQuat::FindBetweenNormals(Start,*End);
        const int32 Steps=FMath::Max(1,FMath::CeilToInt(Rotation.GetAngle()*12.0));
        FVector A=Center+Start*10045;
        for (int32 I=1; I<=Steps; ++I) {
            const FVector B=Center+FQuat::Slerp(FQuat::Identity,Rotation,double(I)/Steps).RotateVector(Start)*10045;
            if ((B-A).Size()>0.01) {
                auto* Part=Spawn(TEXT("AtlasArc"),Rod,Material,(A+B)*0.5,FVector(.16,.16,(B-A).Size()/100));
                Part->SetActorRotation(FRotationMatrix::MakeFromZ(B-A).Rotator());
            }
            A=B;
        }
    }
    return FString();
}

FString UAtlasStore::FocusObject(const FString& Id) {
    AMapMode* Mode=GetTypedOuter<AMapMode>();
    return Mode && Mode->ShowObject(Id)?TEXT(""):TEXT("Объект не найден в сцене");
}
