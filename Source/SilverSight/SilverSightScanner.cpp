#include "SilverSightScanner.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"

ASilverSightScanner::ASilverSightScanner()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ASilverSightScanner::BeginPlay()
{
    Super::BeginPlay();
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(-1, 6.0f, FColor::Cyan, TEXT("[SilverSight] Neural Constellation & LiDAR Aktif!"));
    }
}

void ASilverSightScanner::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    ExecuteSpatialScan(DeltaTime);
}

void ASilverSightScanner::CycleScanMode()
{
    uint8 NextMode = (static_cast<uint8>(CurrentMode) + 1) % 3;
    CurrentMode = static_cast<EScanMode>(NextMode);
}

float ASilverSightScanner::ComputeNeuralConfidence(float DistanceMeters, bool bIsEvidence, float AngleCosine) const
{
    // Basit Agirlikli Yapay Zeka Skorlama (Logistic / Sigmoid benzeri aktivasyon)
    float MaxRangeM = ScanRange / 100.0f;
    float NormDist = 1.0f - FMath::Clamp(DistanceMeters / MaxRangeM, 0.0f, 1.0f);
    float EvidenceBoost = bIsEvidence ? 1.8f : 0.0f;

    // z = w1*mesafe + w2*aci + w3*kanit_etiketi + bias
    float Z = (NormDist * 2.5f) + (AngleCosine * 0.8f) + EvidenceBoost - 1.2f;
    float Sigmoid = 1.0f / (1.0f + FMath::Exp(-Z));
    return FMath::Clamp(Sigmoid * 100.0f, 10.0f, 99.6f);
}

void ASilverSightScanner::ExecuteSpatialScan(float DeltaTime)
{
    DetectedTargets.Empty();
    TotalEvidenceFound = 0;

    CurrentAngle += ScanRotationSpeed * DeltaTime;
    if (CurrentAngle >= 360.0f) CurrentAngle -= 360.0f;

    FVector Origin = GetActorLocation();
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    int32 RaysToFire = (CurrentMode == EScanMode::SpatialMapping) ? MultiRayCount : 1;
    float AngleStep = (RaysToFire > 1) ? (360.0f / RaysToFire) : 0.0f;

    for (int32 i = 0; i < RaysToFire; ++i)
    {
        float YawAngle = CurrentAngle + (i * AngleStep);
        FVector Direction = FRotator(0.0f, YawAngle, 0.0f).Vector();
        FVector EndPoint = Origin + (Direction * ScanRange);

        FHitResult HitResult;
        bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Origin, EndPoint, ECC_Visibility, QueryParams);

        if (bHit && HitResult.GetActor())
        {
            UPrimitiveComponent* HitComp = HitResult.GetComponent();
            bool bIsEvidence = HitComp && HitComp->ComponentHasTag(FName("Evidence"));
            if (bIsEvidence) TotalEvidenceFound++;

            float DistanceM = HitResult.Distance / 100.0f;
            float Confidence = ComputeNeuralConfidence(DistanceM, bIsEvidence, 1.0f);

            FDetectedEvidence Ev;
            Ev.ActorName = HitResult.GetActor()->GetName();
            Ev.ComponentTag = HitComp ? HitComp->GetName() : TEXT("Unknown");
            Ev.bIsEvidence = bIsEvidence;
            Ev.DistanceMeters = DistanceM;
            Ev.ConfidenceScore = Confidence;
            Ev.ImpactLocation = HitResult.ImpactPoint;
            DetectedTargets.Add(Ev);

            // Kanit bulunduysa PARLAK ALTIN, diger objeler YESIL/SARI
            FColor LineColor = bIsEvidence ? FColor::Orange : (Confidence > 75.0f ? FColor::Green : FColor::Yellow);
            float Thickness = bIsEvidence ? 3.2f : 1.5f;
            DrawDebugLine(GetWorld(), Origin, HitResult.ImpactPoint, LineColor, false, 0.06f, 0, Thickness);
            DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, bIsEvidence ? 24.0f : 14.0f, 10, LineColor, false, 0.12f, 0, 1.5f);
        }
        else
        {
            DrawDebugLine(GetWorld(), Origin, EndPoint, FColor::Cyan, false, 0.06f, 0, 0.8f);
        }
    }

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(10, 0.1f, FColor::Cyan, GetNeuralConstellationReport());

        int32 Shown = 0;
        for (const FDetectedEvidence& Ev : DetectedTargets)
        {
            if (Shown >= 3) break;
            if (Ev.bIsEvidence || Shown < 2)
            {
                FColor MsgColor = Ev.bIsEvidence ? FColor::Orange : FColor::Green;
                FString Prefix = Ev.bIsEvidence ? TEXT("[KANIT!]") : TEXT("[YUZEY]");
                GEngine->AddOnScreenDebugMessage(
                    11 + Shown, 0.1f, MsgColor,
                    FString::Printf(TEXT("  %s %s | %.2fm | AI Guven: %%%.1f"), *Prefix, *Ev.ComponentTag, Ev.DistanceMeters, Ev.ConfidenceScore)
                );
                Shown++;
            }
        }
    }
}

FString ASilverSightScanner::GetNeuralConstellationReport() const
{
    FString ModeText = (CurrentMode == EScanMode::SpatialMapping) ? TEXT("SPATIAL LIDAR") :
                       (CurrentMode == EScanMode::FocusedLens)    ? TEXT("FOCUSED LENS") : TEXT("PASSIVE RADAR");

    return FString::Printf(
        TEXT("[Neural Core | %s] Hedef: %d | Tespit Edilen Kanit: %d | Menzil: %.0fm"),
        *ModeText, DetectedTargets.Num(), TotalEvidenceFound, ScanRange / 100.0f
    );
}
