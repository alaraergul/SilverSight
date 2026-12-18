#include "SilverPalaceBuilder.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ASilverPalaceBuilder::ASilverPalaceBuilder()
{
    PrimaryActorTick.bCanEverTick = false;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
}

void ASilverPalaceBuilder::BeginPlay()
{
    Super::BeginPlay();
    BuildGothicHall();
}

UStaticMeshComponent* ASilverPalaceBuilder::SpawnBlock(const FString& Name, const FVector& Location, const FVector& Scale, const FLinearColor& Color)
{
    UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(this, *Name);
    if (!MeshComp) return nullptr;

    MeshComp->RegisterComponent();
    MeshComp->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
    MeshComp->SetRelativeLocation(Location);
    MeshComp->SetRelativeScale3D(Scale);
    MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    MeshComp->SetCollisionResponseToAllChannels(ECR_Block);

    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh)
    {
        MeshComp->SetStaticMesh(CubeMesh);
    }

    UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (BaseMat)
    {
        UMaterialInstanceDynamic* DynMat = UMaterialInstanceDynamic::Create(BaseMat, this);
        DynMat->SetVectorParameterValue(TEXT("Color"), Color);
        MeshComp->SetMaterial(0, DynMat);
    }
    return MeshComp;
}

void ASilverPalaceBuilder::SpawnEvidence(const FString& Name, const FString& Category, float Anomaly, const FVector& Location, const FVector& Scale)
{
    // Altin/kehribar rengi parlayan ipucu objesi
    FLinearColor EvidenceColor(0.95f, 0.72f, 0.15f, 1.0f);
    UStaticMeshComponent* Comp = SpawnBlock(Name, Location, Scale, EvidenceColor);
    if (Comp)
    {
        // Etiket (Tag) ekle ki AI tarayici bunu ozel kanit olarak tanisin
        Comp->ComponentTags.Add(FName("Evidence"));
        Comp->ComponentTags.Add(FName(*Category));

        FPalaceEvidenceData Data;
        Data.EvidenceID = Name;
        Data.Category = Category;
        Data.AnomalyLevel = Anomaly;
        EvidenceRegistry.Add(Name, Data);

        // Kanitin uzerine hafif altin vurgu isigi
        SpawnGothicLight(Name + TEXT("_Glow"), Location + FVector(0, 0, 80), FLinearColor(1.0f, 0.8f, 0.3f), 2500.0f, 350.0f);
    }
}

void ASilverPalaceBuilder::SpawnGothicLight(const FString& Name, const FVector& Location, const FLinearColor& Color, float Intensity, float Radius)
{
    UPointLightComponent* Light = NewObject<UPointLightComponent>(this, *Name);
    if (!Light) return;

    Light->RegisterComponent();
    Light->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
    Light->SetRelativeLocation(Location);
    Light->SetIntensity(Intensity);
    Light->SetAttenuationRadius(Radius);
    Light->SetLightColor(Color);
}

void ASilverPalaceBuilder::BuildGothicHall()
{
    EvidenceRegistry.Empty();

    FLinearColor FloorColor(0.04f, 0.04f, 0.06f, 1.0f);
    FLinearColor WallColor(0.07f, 0.07f, 0.10f, 1.0f);
    FLinearColor PillarColor(0.14f, 0.13f, 0.18f, 1.0f);
    FLinearColor DeskColor(0.12f, 0.08f, 0.06f, 1.0f);

    // 1. Ana Salon Zemini ve Tavan
    SpawnBlock(TEXT("Palace_Floor"), FVector(0.0f, 0.0f, -50.0f), FVector(28.0f, 28.0f, 1.0f), FloorColor);
    SpawnBlock(TEXT("Palace_Ceiling"), FVector(0.0f, 0.0f, 850.0f), FVector(28.0f, 28.0f, 1.0f), WallColor);

    // 2. Dis Duvarlar
    SpawnBlock(TEXT("Wall_North"), FVector(1400.0f, 0.0f, 400.0f), FVector(1.0f, 28.0f, 9.0f), WallColor);
    SpawnBlock(TEXT("Wall_South"), FVector(-1400.0f, 0.0f, 400.0f), FVector(1.0f, 28.0f, 9.0f), WallColor);
    SpawnBlock(TEXT("Wall_East"), FVector(0.0f, 1400.0f, 400.0f), FVector(28.0f, 1.0f, 9.0f), WallColor);
    SpawnBlock(TEXT("Wall_West"), FVector(0.0f, -1400.0f, 400.0f), FVector(28.0f, 1.0f, 9.0f), WallColor);

    // 3. Gotik Sutunlar & Viktoryan Aydinlatma
    float PillarX[3] = { -700.0f, 0.0f, 700.0f };
    float PillarY[2] = { -700.0f, 700.0f };
    int32 idx = 0;
    for (float X : PillarX)
    {
        for (float Y : PillarY)
        {
            SpawnBlock(FString::Printf(TEXT("Gothic_Pillar_%d"), idx), FVector(X, Y, 400.0f), FVector(1.4f, 1.4f, 8.0f), PillarColor);
            SpawnGothicLight(FString::Printf(TEXT("Palace_Light_%d"), idx), FVector(X, Y * 0.72f, 420.0f), FLinearColor(0.55f, 0.72f, 1.0f), 9000.0f, 1300.0f);
            idx++;
        }
    }

    // 4. Dedektif Calisma Masasi ve Merkez Platform
    SpawnBlock(TEXT("Detective_Desk"), FVector(450.0f, 0.0f, 40.0f), FVector(2.2f, 1.2f, 0.8f), DeskColor);
    SpawnBlock(TEXT("Center_Pedestal"), FVector(0.0f, 0.0f, 25.0f), FVector(2.0f, 2.0f, 0.5f), PillarColor);

    // 5. AI Tarafindan Taranacak 4 Ozel Kanit (Evidence)
    SpawnEvidence(TEXT("Evidence_Cipher_Journal"), TEXT("Cipher"), 0.88f, FVector(450.0f, 0.0f, 100.0f), FVector(0.45f, 0.35f, 0.15f));
    SpawnEvidence(TEXT("Evidence_Silver_Dagger"), TEXT("Forensic"), 0.94f, FVector(0.0f, 0.0f, 75.0f), FVector(0.6f, 0.2f, 0.2f));
    SpawnEvidence(TEXT("Evidence_Poison_Vial"), TEXT("Forensic"), 0.79f, FVector(-450.0f, 400.0f, 45.0f), FVector(0.3f, 0.3f, 0.6f));
    SpawnEvidence(TEXT("Evidence_Mirror_Shard"), TEXT("Artifact"), 0.91f, FVector(300.0f, -500.0f, 60.0f), FVector(0.5f, 0.1f, 0.8f));
}

