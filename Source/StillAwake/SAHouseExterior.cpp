#include "SAHouse.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::AddPane(ASAProp *Parent, FVector Position, FVector Size)
{
    auto *Pane = Box(Parent, Position, Size, {});
    Pane->SetMaterial(0, WindowGlass);
    Pane->SetCastShadow(false);
}

void ASAHouse::BuildExterior()
{
    WindowGlass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/Exterior/M_WindowGlass.M_WindowGlass"));
    Woodland = UMaterialInstanceDynamic::Create(
        LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/Exterior/M_Woodland.M_Woodland")), this);
    Weather = UMaterialInstanceDynamic::Create(
        LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/Exterior/M_Weather.M_Weather")), this);

    const FVector Center(1100, -150, 0);
    auto *Yard = Group(TEXT("exterior.grounds"));
    auto *Horizon = Group(TEXT("exterior.horizon"));
    auto *Ground = AddFurnishing(Yard, TEXT("Exterior/SM_Grounds"), {}, false);
    Ground->SetRelativeRotation({0, 180, 0});
    Ground->SetMaterial(0, Woodland);
    Ground->SetLightingChannels(true, true, false);
    auto *Sky = Shape(Horizon, Sphere, Center, FVector(90000), {}, false);
    Sky->SetMaterial(0, Weather);
    Sky->SetCastShadow(false);

    // Keep plant placement independent of the hunt seed and the story resets.
    FRandomStream Random(9241);
    auto Plant = [&](const TCHAR *Name, const TArray<FTransform> &Instances, bool bShadows = true)
    {
        const auto Path = FString::Printf(TEXT("/Game/StillAwake/Exterior/SM_%s.SM_%s"), Name, Name);
        auto *Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
        checkf(Mesh, TEXT("Missing exterior mesh %s"), *Path);
        auto *Owner = bShadows || FString(Name) == TEXT("Grass") ? Yard : Horizon;
        auto *Plants = NewObject<UInstancedStaticMeshComponent>(Owner);
        Owner->AddInstanceComponent(Plants);
        Plants->SetupAttachment(Owner->GetRootComponent());
        Plants->SetStaticMesh(Mesh);
        Plants->SetMaterial(0, Woodland);
        Plants->SetLightingChannels(true, true, false);
        Plants->SetCastShadow(bShadows);
        Plants->SetCollisionProfileName(TEXT("NoCollision"));
        Plants->AddInstances(Instances, false);
        Plants->RegisterComponent();
    };

    TArray<FTransform> Ridge;
    for (int Radius : {3500, 5000, 6900})
    {
        const int Count = Radius / 260;
        for (int I = 0; I < Count; ++I)
        {
            const double Angle = 360. * (I + .5) / Count;
            const FRotator Facing(0, Angle, 0);
            FVector Base = Center + Facing.Vector() * (Radius + Random.FRandRange(-250, 250));
            Base.Z = -90 + (Radius - 2850) * .12;
            Ridge.Emplace(FRotator(0, Angle + 90 + Random.FRandRange(-14, 14), 0), Base,
                          FVector(Random.FRandRange(.94f, 1.52f)));
        }
    }
    Plant(TEXT("Timberline"), Ridge, false);

    TArray<FTransform> Firs, Spruces, Maples, Ferns, Grass, Rocks;
    auto Place = [&](TArray<FTransform> &Group, double X, double Y, double Scale)
    {
        const double Radius = FVector::Dist2D({X, Y, 0}, Center);
        const double Z = -38 + FMath::Max(0., Radius - 2850) * .12;
        Group.Emplace(FRotator(0, Random.FRandRange(0, 360), 0), FVector(X, Y, Z), FVector(Scale));
    };
    // Frame the open views from the porch, the kitchen and the balcony.
    for (FVector2D P : {FVector2D(-790, -520), {-1100, 670}, {180, -1150}, {1700, -1240},
                        {2440, -1490}, {740, 1200}, {1910, 740}, {3050, 510}})
        Place(Firs, P.X, P.Y, Random.FRandRange(.8f, 1.2f));
    for (FVector2D P : {FVector2D(-1230, -825), {-370, 910}, {1270, -1420}, {2640, 1120}, {2890, -1090}})
        Place(Spruces, P.X, P.Y, Random.FRandRange(.58f, .92f));
    Place(Maples, -970, 465, .85);
    Place(Maples, 950, -1240, .98);
    Place(Maples, 2040, 1130, 1.14);
    Plant(TEXT("Fir"), Firs);
    Plant(TEXT("Spruce"), Spruces);
    Plant(TEXT("Maple"), Maples);
    Firs.Reset();
    Spruces.Reset();
    Maples.Reset();
    for (int I = 0; I < 46; ++I)
    {
        const FRotator Facing(0, I * 137.5, 0);
        const FVector P = Center + Facing.Vector() * Random.FRandRange(2260, 3430);
        if (P.X > 2500 && P.Y < -20 && P.Y > -1300)
            continue;
        if (P.X < -220 && FMath::Abs(P.Y) < 410)
            continue;
        Place(I % 7 == 0 ? Maples : I % 2 ? Spruces : Firs, P.X, P.Y, Random.FRandRange(.61f, 1.21f));
    }
    Plant(TEXT("Fir"), Firs, false);
    Plant(TEXT("Spruce"), Spruces, false);
    Plant(TEXT("Maple"), Maples, false);

    for (int I = 0; I < 2600; ++I)
    {
        const double X = Random.FRandRange(-1680, 3350);
        const double Y = Random.FRandRange(-1730, 1640);
        if (X > -310 && X < 2590 && Y > -865 && Y < 560)
            continue;
        // Leave the paved front walk and the curved gravel drive clear.
        if (X < -220 && FMath::Abs(Y - 150 * FMath::Sin((-X - 222) / 417)) < 144)
            continue;
        if (X > 2450 && FMath::Abs(Y + 334 + 345 * (1 - FMath::Cos((X - 2500) / 736))) < 345)
            continue;
        Place(Grass, X, Y, Random.FRandRange(.4f, 1.21f));
        if (I % 12 == 0)
            Place(Ferns, X, Y, Random.FRandRange(.65f, 1.62f));
        if (I % 43 == 0)
            Place(Rocks, X, Y, Random.FRandRange(.53f, 1.75f));
    }
    Plant(TEXT("Grass"), Grass, false);
    Plant(TEXT("Fern"), Ferns);
    Plant(TEXT("Granite"), Rocks);

    // Lanterns are mounted on the gate posts in SM_Grounds.
    for (FVector P : {FVector(-1500, -267, 146), {-1500, 185, 146}, {1376, -1626, 146}, {1830, -1650, 146},
                      {1240, 1630, 146}, {1730, 1620, 146}, {3430, 75, 146}})
    {
        auto *Lamp = NewObject<UPointLightComponent>(Yard);
        Yard->AddInstanceComponent(Lamp);
        Lamp->SetupAttachment(Yard->GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(P);
        Lamp->SetLightColor({1.f, .41f, .13f});
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetIntensity(48);
        Lamp->SetAttenuationRadius(425);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
    }

    // Channel 1 keeps the outdoor light off the house's interior surfaces.
    Sun = NewObject<UDirectionalLightComponent>(Yard);
    Yard->AddInstanceComponent(Sun);
    Sun->SetupAttachment(Yard->GetRootComponent());
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetRelativeRotation({-22, 54, 0});
    Sun->SetLightingChannels(false, true, false);
    Sun->SetDynamicShadowDistanceMovableLight(3600);
    Sun->SetDynamicShadowCascades(2);
    Sun->SetLightSourceAngle(2);
    Sun->RegisterComponent();

    Mist = NewObject<UExponentialHeightFogComponent>(Yard);
    Yard->AddInstanceComponent(Mist);
    Mist->SetupAttachment(Yard->GetRootComponent());
    Mist->SetStartDistance(1000);
    Mist->SetFogCutoffDistance(38500);
    Mist->SetFogHeightFalloff(.1f);
    Mist->RegisterComponent();
}

void ASAHouse::SetDaylight(bool bDay)
{
    Woodland->SetScalarParameterValue(TEXT("Daylight"), bDay ? 1.f : 0.f);
    Weather->SetScalarParameterValue(TEXT("Daylight"), bDay ? 1.f : 0.f);
    Sun->SetLightColor(bDay ? FLinearColor(1.f, .82f, .62f) : FLinearColor(.42f, .61f, 1.f));
    Sun->SetIntensity(bDay ? 5.6f : .84f);
    Mist->SetFogDensity(bDay ? .082f : .25f);
    Mist->SetFogInscatteringColor(bDay ? FLinearColor(.34f, .43f, .52f) : FLinearColor(.049f, .074f, .12f));
    for (auto *Lamp : TInlineComponentArray<UPointLightComponent *>(Sun->GetOwner()))
        Lamp->SetVisibility(!bDay);
}
