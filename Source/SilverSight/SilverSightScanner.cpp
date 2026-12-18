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
        GEngine->AddOnScreenDebugMessage(
            -1, 6.0f, FColor::Cyan,
            TEXT("[SilverSight Neural Core] Coklu LiDAR & Vision Lens Motoru Baslatildi!")
        );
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

void ASilverSightScanner::ExecuteSpatialScan(float DeltaTime)
{
    DetectedTargets.Empty();

    CurrentAngle += ScanRotationSpeed * DeltaTime;
    if (CurrentAngle >= 360.0f) CurrentAngle -= 360.0f;

    FVector Origin = GetActorLocation();
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);

    // Mod'a gore isin sayisi ve aci araligi belirle
    int32 RaysToFire = (CurrentMode == EScanMode::SpatialMapping) ? MultiRayCount : 1;
    float AngleStep = (RaysToFire > 1) ? (360.0f / RaysToFire) : 0.0f;

    for (int32 i = 0; i < RaysToFire; ++i)
    {
        float YawAngle = CurrentAngle + (i * AngleStep);
        FVector Direction = FRotator(0.0f, YawAngle, 0.0f).Vector();
        FVector EndPoint = Origin + (Direction * ScanRange);

        FHitResult HitResult;
        bool bHit = GetWorld()->LineTraceSingleByChannel(
            HitResult,
            Origin,
            EndPoint,
            ECC_Visibility,
            QueryParams
        );

        if (bHit && HitResult.GetActor())
        {
            AActor* HitActor = HitResult.GetActor();
            float DistanceM = HitResult.Distance / 100.0f;
            float Confidence = CalculateAIConfidence(DistanceM, HitActor);

            // Telemetri paketini kaydet
            FDetectedEvidence Evidence;
            Evidence.ActorName = HitActor->GetName();
            Evidence.DistanceMeters = DistanceM;
            Evidence.ConfidenceScore = Confidence;
            Evidence.ImpactLocation = HitResult.ImpactPoint;
            DetectedTargets.Add(Evidence);

            // Gorsel LiDAR nokta bulutu ve yesil/sari kilitlenme cizgisi
            FColor LineColor = (Confidence > 80.0f) ? FColor::Green : FColor::Yellow;
            DrawDebugLine(GetWorld(), Origin, HitResult.ImpactPoint, LineColor, false, 0.06f, 0, 1.8f);
            DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 16.0f, 10, LineColor, false, 0.12f, 0, 1.2f);
        }
        else
        {
            // Bos alana giden mavi tarama isini
            DrawDebugLine(GetWorld(), Origin, EndPoint, FColor::Cyan, false, 0.06f, 0, 0.8f);
        }
    }

    // Ekranda canli ozet telemetri paneli goster
    if (GEngine)
    {
        FString ModeText = (CurrentMode == EScanMode::SpatialMapping) ? TEXT("SPATIAL LIDAR") :
                           (CurrentMode == EScanMode::FocusedLens)    ? TEXT("FOCUSED LENS") : TEXT("PASSIVE RADAR");

        FString StatusMsg = FString::Printf(
            TEXT("[SilverSight AI | %s] Aktif Hedef: %d | Menzil: %.0fm"),
            *ModeText,
            DetectedTargets.Num(),
            ScanRange / 100.0f
        );
        GEngine->AddOnScreenDebugMessage(10, 0.1f, FColor::Cyan, StatusMsg);

        // En yakin ilk 2 hedefi listele
        for (int32 idx = 0; idx < FMath::Min(2, DetectedTargets.Num()); ++idx)
        {
            const FDetectedEvidence& Ev = DetectedTargets[idx];
            FString TargetMsg = FString::Printf(
                TEXT("  -> %s | %.2fm | Guven: %%%.1f"),
                *Ev.ActorName,
                Ev.DistanceMeters,
                Ev.ConfidenceScore
            );
            GEngine->AddOnScreenDebugMessage(11 + idx, 0.1f, FColor::Green, TargetMsg);
        }
    }
}

float ASilverSightScanner::CalculateAIConfidence(float DistanceMeters, AActor* TargetActor) const
{
    // Mesafeye dayali basit sinyal/guven skoru (0-100)
    float MaxRangeM = ScanRange / 100.0f;
    float DistanceFactor = FMath::Clamp(1.0f - (DistanceMeters / MaxRangeM), 0.15f, 1.0f);
    float BaseScore = DistanceFactor * 98.5f;

    // Eger hedef bir karakterse oncelikli tespit bonusu
    if (TargetActor && TargetActor->GetName().Contains(TEXT("Character")))
    {
        BaseScore = FMath::Clamp(BaseScore + 5.0f, 0.0f, 99.8f);
    }
    return BaseScore;
}
