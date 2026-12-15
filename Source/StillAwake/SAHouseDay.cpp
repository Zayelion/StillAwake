#include "SAHouse.h"
#include "SAChores.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"

FVector ASAHouse::RoomPoint(FVector Point) const
{
    if (bSwapped && Point.X > 0 && Point.X < 432 && FMath::Abs(Point.Y) > 112 && Point.Z < 342)
        return {432 - Point.X, -Point.Y, Point.Z};
    return Point;
}

void ASAHouse::ShiftRooms(int Day)
{
    // Rotate the horizon about the building in house-local space. Paths, the porch and stairs stay attached.
    const FRotator Turn(0, ((Day - 1) % 4) * 90., 0);
    const FVector Center(1100, -150, 0);
    Props.FindChecked(TEXT("exterior.horizon"))->SetActorLocationAndRotation(Center - Turn.RotateVector(Center), Turn);
    Sun->SetRelativeRotation(Turn + FRotator(-22, 54, 0));
    bSwapped = Day >= 3 && Day % 2 != 0;
    for (const auto &Pair : Props)
    {
        if (!Pair.Key.StartsWith(TEXT("study.")) && !Pair.Key.StartsWith(TEXT("dining.")) &&
            Pair.Key != TEXT("light.study") && Pair.Key != TEXT("light.dining"))
            continue;
        auto *Item = Pair.Value.Get();
        Item->SetActorLocationAndRotation(RoomPoint(Item->Baseline.GetLocation()),
            Item->Baseline.Rotator() + FRotator(0, bSwapped ? 180 : 0, 0));
    }
}

void ASAHouse::BuildDayProps()
{
    auto *Mara = Group(TEXT("day.mara"));
    Visitor = NewObject<UPoseableMeshComponent>(Mara);
    Visitor->SetupAttachment(Mara->GetRootComponent());
    Visitor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visitor->SetSkinnedAssetAndUpdate(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/StillAwake/Player/SK_Player.SK_Player")));
    Visitor->SetRelativeScale3D(FVector(.94));
    Visitor->RegisterComponent();
    for (int I = 0; I < 9; ++I)
    {
        auto *Lock = Shape(Mara, Sphere, {-5, (I - 4.) * 2.1, 155}, {15, 5, 35. - FMath::Abs(I - 4)}, TEXT("walnut"), false);
        Lock->SetRelativeRotation({-8, 0, 0});
    }
    auto *Cat = Group(TEXT("day.cat"));
    Shape(Cat, Sphere, {0, 0, 15}, {34, 13, 15}, TEXT("black"), false);
    Shape(Cat, Sphere, {10, 0, 18}, {13, 13, 20}, TEXT("black"), false);
    Shape(Cat, Sphere, {14, 0, 23}, {13, 14, 13}, TEXT("black"), false);
    Shape(Cat, Sphere, {20, 0, 21}, {5, 7, 5}, TEXT("slate"), false);
    for (double S : {-1., 1.})
    {
        Shape(Cat, Cone, {14, 4 * S, 30}, {6, 6, 8}, TEXT("black"), false);
        Shape(Cat, Sphere, {19, 3 * S, 24}, {2, 2, 2}, TEXT("lampGlass"), false);
        for (double X : {-10., 11.})
        {
            Shape(Cat, Sphere, {X, 4 * S, 9}, {6, 4.5, 18}, TEXT("black"), false);
            Shape(Cat, Sphere, {X + 1, 4 * S, 1.5}, {7.5, 4.5, 3}, TEXT("black"), false);
        }
    }
    Shape(Cat, Sphere, {-20, 0, 24}, {4.4, 4, 28}, TEXT("black"), false)->SetRelativeRotation({27, 0, 0});
    Shape(Cat, Sphere, {-28, 0, 35}, {12, 4, 4.1}, TEXT("black"), false);
    auto *Pool = Group(TEXT("day.spill"), {969, -203, 98.65});
    for (int I = 0; I < 10; ++I)
        Shape(Pool, Sphere, {-1.8 * I, 4 * FMath::Sin(I * 2.), 0}, {16. - I, 12. - I, .24}, TEXT("leather"), false);
    auto *Tears = Group(TEXT("day.tears"), {688, 441, 135});
    for (int I = -2; I <= 2; ++I)
        Box(Tears, {I * 3., 0, FMath::Sin(I * 3.) * 6}, {.85, 1, 25. + 2 * I}, TEXT("black"), false)
            ->SetRelativeRotation({0, 0, 8});
    auto *Vase = Group(TEXT("day.vase"), {322, -68, 80});
    Shape(Vase, Sphere, {0, 0, 11}, {18, 18, 23}, TEXT("blue"), false);
    Shape(Vase, Cylinder, {0, 0, 22}, {10, 10, 9}, TEXT("blue"), false);
    Shape(Vase, Cylinder, {0, 0, 26.6}, {8, 8, .25}, TEXT("night"), false);
    auto *Pieces = Group(TEXT("day.shards"), {322, -68, 80.8});
    for (int I = 0; I < 10; ++I)
        Box(Pieces, {13 * FMath::Sin(I * 2.), 9 * FMath::Cos(I * 3.), 0}, {5, 3, 1.5}, TEXT("blue"), false)
            ->SetRelativeRotation({0, 41. * I, 0});
}

void ASAHouse::PlayCat(const FSAWorkStep &Step, double T, FVector Observer)
{
    auto *Cat = Props.FindChecked(TEXT("day.cat")).Get();
    const bool Cup = Step.Motion == ESAWork::Cup, Curtain = Step.Motion == ESAWork::Curtain;
    const double Approach = FMath::SmoothStep(0., .32, T);
    const double Flee = FMath::SmoothStep(.43, .99, T);
    const FVector Contact = Step.Point + (Curtain ? FVector(0, -20, -23) : FVector(-21, 0, 0));
    const FVector Away = Curtain ? FVector(0, -1, 0) : FVector(-1, 0, 0);
    FVector Spot = Contact + Away * (65 * (1 - Approach) + 78 * Flee);
    Spot.Z += 1.2 * FMath::Sin(29 * T) + 23 * FMath::Sin(UE_DOUBLE_PI * Flee) - Contact.Z * Flee;
    if (Curtain)
        Spot.Z -= 105 * (1 - Approach);
    Cat->SetActorLocationAndRotation(Spot, FRotator(Curtain ? 34. : 0., Away.Rotation().Yaw + 180 * (1 - Flee), 0));
    Cat->Visible(T < .96 && FVector::Dist2D(Observer, Spot) > 116);
    if (T < .34)
        return;
    const double Hit = FMath::SmoothStep(.34, .52, T);
    if (Cup)
    {
        auto *Mug = Props.FindChecked(TEXT("story.mug")).Get();
        Mug->SetActorLocationAndRotation(Step.Point + FVector(4 * Hit, 8 * Hit, 5 * Hit), {0, 0, Hit * 90});
        auto *Spill = Props.FindChecked(TEXT("day.spill")).Get();
        Spill->Visible(true);
        Spill->SetActorScale3D(FVector(Hit));
        return;
    }
    if (Curtain)
    {
        auto *Tears = Props.FindChecked(TEXT("day.tears")).Get();
        Tears->SetActorScale3D({1, 1, Hit});
        Tears->Visible(true);
        return;
    }
    Props.FindChecked(TEXT("day.vase"))->Visible(false);
    Props.FindChecked(TEXT("day.shards"))->Visible(true);
}

void ASAHouse::Repair(const FSAWorkStep &Step, double T)
{
    const double Grip = FMath::SmoothStep(0., .16, T) * (1 - FMath::SmoothStep(.81, 1., T));
    const double Fix = FMath::SmoothStep(.18, .79, T), Stroke = FMath::Sin(5 * UE_DOUBLE_PI * Fix);
    const FVector Facing = (Step.Point - Step.Stand).GetSafeNormal2D();
    const FVector Right = FVector::UpVector ^ Facing;
    const bool Cup = Step.Motion == ESAWork::Cup, Curtain = Step.Motion == ESAWork::Curtain;
    auto *Damage = Props.FindChecked(Cup ? TEXT("day.spill") : Curtain ? TEXT("day.tears") : TEXT("day.shards")).Get();
    Damage->Visible(T < .79);
    Damage->SetActorScale3D({1 - Fix, 1 - Fix, 1 - Fix});
    const FVector Palm = Step.Point + Right * (Stroke * 13) + FVector::UpVector * (Curtain ? 19 - Fix * 38 : 5);
    RightHand = {Palm, Facing, FVector::UpVector, Grip, Curtain ? .63 : .26};
    LeftHand = {Step.Point - Right * 12 + FVector::UpVector * 8, Facing, -Right, Grip, .66};
    if (Cup)
    {
        auto *Mug = Props.FindChecked(TEXT("story.mug")).Get();
        const double Raise = FMath::SmoothStep(.04, .37, T);
        const FVector CupPosition = FMath::Lerp(Step.Point + FVector(4, 8, 5), Step.Point - Right * 20, Raise) +
                                    FVector::UpVector * (16 * FMath::Sin(Raise * UE_DOUBLE_PI));
        Mug->SetActorLocationAndRotation(CupPosition, {0, 0, 90 * (1 - Raise)});
        LeftHand.Point = CupPosition + FVector::UpVector * 6;
        if (T > .1 && T < .37)
            LeftHand.Tool = Mug;
        auto *Rag = Props.FindChecked(TEXT("clean.cloth")).Get();
        Rag->SetActorLocationAndRotation(Palm - FVector::UpVector * 4, Facing.Rotation());
        Rag->Visible(T < 1);
        RightHand.Tool = Rag;
    }
    if (Step.Motion == ESAWork::Ornament)
    {
        auto *Vase = Props.FindChecked(TEXT("day.vase")).Get();
        Vase->Visible(Fix > 0);
        Vase->SetActorScale3D(FVector(Fix));
    }
}
