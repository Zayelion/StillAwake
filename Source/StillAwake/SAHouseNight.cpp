#include "SAHouse.h"
#include "Core/SACycleRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
const FVector Screen(961, -425, 494);
const FRotator TVDirection(0, -22, 0);
const TCHAR *Hands[] = {TEXT("sleep.left"), TEXT("sleep.right")};
}

void ASAHouse::BuildNightProps()
{
    auto *TV = Group(TEXT("sleep.tv"), Screen);
    AddFurnishing(TV, TEXT("House/SM_LoungeTV"), {}, false);
    AddPrint(TV, TEXT("House/M_Interference"), {12, 0, 0}, {162, 90}, {0, -90, 90})->SetMaterial(0, TVInterference);
    auto *Glow = NewObject<UPointLightComponent>(TV);
    Glow->SetupAttachment(TV->GetRootComponent());
    Glow->SetRelativeLocation({84, 0, 30});
    Glow->SetIntensityUnits(ELightUnits::Lumens);
    Glow->SetIntensity(38);
    Glow->SetLightColor(FLinearColor(.48f, .69f, 1));
    Glow->SetAttenuationRadius(167);
    Glow->SetCastShadows(false);
    Glow->RegisterComponent();
    TV->SetActorScale3D(FVector(.70));
    TV->SetActorRotation(TVDirection);
    auto *Cat = Group(TEXT("sleep.cat"));
    AddFurnishing(Cat, TEXT("House/SM_CurledCat"), {}, false);

    // A bent wrist and three tapered segments per finger, curled over the seam.
    auto Link = [&](ASAProp *Figure, FVector A, FVector B, double Width, FName Finish)
    {
        auto *Part = Shape(Figure, Sphere, (A + B) / 2, {Width, Width, (B - A).Size() + Width * .6},
                           Finish.ToString(), false);
        Part->SetRelativeRotation(FRotationMatrix::MakeFromZ(B - A).Rotator());
    };
    for (int I = 0; I < 2; ++I)
    {
        auto *Hand = Group(Hands[I]);
        const double S = I ? 1 : -1;
        Link(Hand, {S * 11, 9, -43}, {}, 7, TEXT("nightHands"));
        Shape(Hand, Sphere, {0, 0, 5}, {11, 6, 15}, TEXT("nightHands"), false);
        for (int Digit = 0; Digit < 4; ++Digit)
        {
            const double X = S * (Digit * 2.65 - 4);
            const double H = 22 - FMath::Abs(Digit - 1) * 2.;
            const FVector Knuckle(X * 1.4, -2, H);
            const FVector Joint(X * 1.45, -8, H + 1);
            Link(Hand, {X, 0, 9}, Knuckle, 2.48, TEXT("nightHands"));
            Link(Hand, Knuckle, Joint, 2.1, TEXT("nightHands"));
            Link(Hand, Joint, {X * 1.2, -11, H - 5}, 1.6, TEXT("linen"));
        }
        Link(Hand, {-3 * S, 0, 4}, {-9 * S, -4, 11}, 3.2, TEXT("nightHands"));
        Link(Hand, {-9 * S, -4, 11}, {-8 * S, -9, 14}, 2.4, TEXT("nightHands"));
    }

    auto *Man = Group(TEXT("sleep.watcher"));
    Shape(Man, Sphere, {0, 0, 28}, {27, 25, 36}, TEXT("black"), false);
    Shape(Man, Sphere, {-2, 0, -13}, {26, 49, 55}, TEXT("black"), false);
    Shape(Man, Sphere, {12, 0, 20}, {3, 9, 1.1}, TEXT("linen"), false);
    for (double S : {-1., 1.})
    {
        Shape(Man, Sphere, {12, S * 5, 30}, {3, 5, 1.4}, TEXT("lampGlass"), false);
        Shape(Man, Sphere, {13.5, S * 5, 30}, {1, 1.2, 1.6}, TEXT("black"), false);
        Link(Man, {0, S * 17, 4}, {22, S * 38, -25}, 11, TEXT("black"));
        Link(Man, {22, S * 38, -25}, {53, S * 26, -13}, 8, TEXT("black"));
        for (int J = 0; J < 5; ++J)
            Link(Man, {53, S * (24 + J), -13}, {66. - FMath::Abs(J - 2), S * (19 + J * 3), -18. + J}, 2, TEXT("black"));
    }

    auto *Cover = Group(TEXT("sleep.lining"));
    auto *Cloth = NewObject<UProceduralMeshComponent>(Cover);
    Cloth->SetupAttachment(Cover->GetRootComponent());
    Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cloth->SetCastShadow(false);
    Cloth->RegisterComponent();
    TArray<FVector> Points, Normals;
    TArray<FVector2D> UV;
    TArray<int32> Faces;
    for (int J = 0; J <= 48; ++J)
        for (int I = 0; I <= 72; ++I)
        {
            const double Y = (I - 36) * 2.5, Z = (J - 24) * 2.5;
            const double Pleat = Y * .17 + FMath::Sin(Z * .08 + Y * .03);
            const double X = 33 + 4.3 * FMath::Cos(Pleat) + 1.7 * FMath::Sin(.23 * Z + .14 * Y);
            const int K = Points.Add({X, Y, Z});
            Normals.Add(FVector(-1, -.7 * FMath::Sin(Pleat), .35 * FMath::Cos(.23 * Z + .14 * Y)).GetSafeNormal());
            UV.Add({Y / 100, Z / 100});
            if (I && J)
                Faces.Append({K - 74, K - 73, K, K, K - 1, K - 74});
        }
    Cloth->CreateMeshSection_LinearColor(0, Points, Faces, Normals, UV, {}, {}, false);
    QuiltLining = UMaterialInstanceDynamic::Create(Surface, Cover);
    QuiltLining->CopyParameterOverrides(Materials.FindChecked(TEXT("linen")));
    Cloth->SetMaterial(0, QuiltLining);
    ClearNight();
}

bool ASAHouse::WatchesTV(const FTransform &Eye) const
{
    return (Eye.GetUnitAxis(EAxis::X) | (Screen - Eye.GetLocation()).GetSafeNormal()) > .963;
}

void ASAHouse::ClearNight()
{
    CoverLift = CatExit = Emerging = Breath = 0;
    for (const TCHAR *Id : {Hands[0], Hands[1], TEXT("sleep.cat"), TEXT("sleep.lining"), TEXT("sleep.tv"), TEXT("sleep.watcher")})
        Props.FindChecked(Id)->Visible(false);
}

void ASAHouse::ShowNight(const SA::Sleep &Sleep, const FTransform &Eye, float Delta)
{
    Breath += Delta;
    auto *Cover = Props.FindChecked(TEXT("sleep.lining")).Get();
    CoverLift = FMath::FInterpConstantTo(CoverLift, Sleep.IsCovered() ? 1. : 0., double(Delta), 3.8);
    Cover->Visible(CoverLift > 0);
    if (CoverLift > 0)
    {
        Cover->SetActorLocationAndRotation(Eye.TransformPosition({FMath::Sin(2 * Breath), 0, -99 * (1 - CoverLift)}),
                                           Eye.GetRotation());
        QuiltLining->SetVectorParameterValue(TEXT("Tint"), Sleep.IsLampOn() ? FLinearColor(.18f, .125f, .079f) :
                                               FLinearColor(.045f, .046f, .05f));
        QuiltLining->SetScalarParameterValue(TEXT("Emission"), Sleep.IsLampOn() ? .28f : .14f);
    }
    if (Sleep.HasCat())
        CatExit = 1;
    if (!Sleep.HasCat())
        CatExit = FMath::Max(0., CatExit - 2.1 * Delta);
    auto *Cat = Props.FindChecked(TEXT("sleep.cat")).Get();
    Cat->Visible(CatExit > 0);
    if (CatExit > 0)
    {
        const double Leap = 1 - CatExit;
        Cat->SetActorLocationAndRotation({1156 - Leap * 87, -474 + Leap * 20,
            407 + .45 * FMath::Sin(Breath * 3) + 27 * FMath::Sin(Leap * UE_DOUBLE_PI) - 48 * Leap * Leap},
            FRotator(0, 95 + Leap * 75, 0));
    }
    for (int I = 0; I < 2; ++I)
    {
        auto *Hand = Props.FindChecked(Hands[I]).Get();
        Hand->Visible(Sleep.Hands() > 0);
        const double S = I ? 1 : -1, H = Sleep.Hands();
        Hand->SetActorLocationAndRotation({1165 + S * (90 - 52 * H), -444 - H * 19 + I * 8,
            377 + H * 39 + FMath::Sin(Breath * 4 + I) * 2}, FRotator(0, -S * 21, -S * (36 - 28 * H)));
    }
    Props.FindChecked(TEXT("sleep.tv"))->Visible(Sleep.HasTV());
    if (Sleep.HasTV() && !bReducedSleepLighting && (StaticAge += Delta) >= .12f)
    {
        StaticAge = 0;
        TVInterference->SetScalarParameterValue(TEXT("Sequence"), StaticRandom.RandRange(1, 4096));
    }
    auto *Man = Props.FindChecked(TEXT("sleep.watcher")).Get();
    const bool Attack = Sleep.Outcome() == SA::SleepOutcome::Television;
    if (Attack)
    {
        Man->Visible(true);
        const double Distance = bReducedSleepLighting ? 123 : 68;
        Man->SetActorLocationAndRotation(Eye.TransformPosition({Distance, 0, -29}), Eye.Rotator() + FRotator(0, 180, 0));
        Man->SetActorScale3D(FVector::OneVector);
        return;
    }
    Emerging = FMath::FInterpConstantTo(Emerging, double(Sleep.TVStage()), double(Delta), 3.);
    Man->Visible(Emerging > .01 && !Sleep.Escaped());
    const double Out = FMath::Max(0., Emerging - 1.);
    Man->SetActorLocationAndRotation(Screen + TVDirection.RotateVector({-14 + Emerging * 26, 0, -23 + Emerging * 8}),
                                     FRotator(0, TVDirection.Yaw - 15 * FMath::Min(1., Out), 7 * FMath::Sin(Breath)));
    Man->SetActorScale3D(FVector(.34 + .21 * Emerging));
}
