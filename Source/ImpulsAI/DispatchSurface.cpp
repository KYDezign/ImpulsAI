#include "DispatchSurface.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"

void ApplyDispatchSurface(const TArray<TWeakObjectPtr<AActor>>& Actors){
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ImpulsAI/Models/Surface/M_StreamSurface.M_StreamSurface"));
    if(!Base)return;
    TMap<FColor,UMaterialInstanceDynamic*> Cache;
    int32 Count=0;
    for(auto Ref:Actors)if(auto* Actor=Ref.Get()){
        if(Actor->ActorHasTag(TEXT("Impulse.Layer.Flows"))||Actor->ActorHasTag(TEXT("Impulse.Layer.Trees")))continue;
        TInlineComponentArray<UStaticMeshComponent*> Components(Actor);
        for(auto* C:Components){
            if(!C->GetStaticMesh())continue;
            const FString Mesh=C->GetStaticMesh()->GetName();
            if(!Mesh.StartsWith(TEXT("SM_"))||Mesh.Contains(TEXT("Tree"))||Mesh.Contains(TEXT("Bush"))||Mesh.Contains(TEXT("Flow_")))continue;
            for(int32 I=0;I<C->GetNumMaterials();++I){
                auto* Source=C->GetMaterial(I);
                if(!Source||Source->GetBlendMode()!=BLEND_Opaque)continue;
                const FString Name=Source->GetName();
                FColor Tint(139,157,184);
                if(Mesh.Contains(TEXT("MNPZ_Base")))Tint=FColor(40,49,65);
                else if(Mesh.Contains(TEXT("Roads")))Tint=FColor(74,86,106);
                else if(Mesh.Contains(TEXT("_Pad"))||Mesh.Contains(TEXT("Concrete"))||Name==TEXT("Plant_conc"))Tint=FColor(66,80,99);
                else if(Mesh.Contains(TEXT("Pipe"))||Name==TEXT("Plant_pipe"))Tint=FColor(95,155,201);
                else if(Mesh.Contains(TEXT("Rail"))||Name==TEXT("Plant_rail"))Tint=FColor(176,201,231);
                else if(Mesh.Contains(TEXT("Building"))||Name==TEXT("Plant_steel"))Tint=FColor(93,112,139);
                else if(Name==TEXT("Plant_alu2")||Name==TEXT("Plant_stW"))Tint=FColor(193,209,229);
                else if(Name==TEXT("Plant_aluD")||Name==TEXT("Plant_furn"))Tint=FColor(107,130,156);
                else if(Actor->ActorHasTag(TEXT("Impulse.Vehicle")))Tint=FColor(98,177,241);
                auto*& Mat=Cache.FindOrAdd(Tint);
                if(!Mat){
                    Mat=UMaterialInstanceDynamic::Create(Base,GetTransientPackage());
                    auto Color=FLinearColor::FromSRGBColor(Tint);
                    Mat->SetVectorParameterValue(TEXT("Tint"),Color*.55f);
                    Mat->SetVectorParameterValue(TEXT("AmbientTint"),Color*.32f);
                }
                C->SetMaterial(I,Mat);++Count;
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("DISPATCH_SURFACE slots=%d shared=%d"),Count,Cache.Num());
}
