#include "SAHouse.h"
#include "SAChores.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

namespace
{
using M = ESAWork;
const FVector Mattress(1222, -493, 396);

FTransform PlacePillow(int I, bool Aside)
{
    const double Side = I % 2 ? 1 : -1;
    if (Aside)
        return FTransform(FRotator(0, 90 + Side * 5, I < 2 ? 90 : 0),
                          Mattress + FVector(Side * 115, 4, I < 2 ? -16 : -40));
    return FTransform(FRotator(0, Side * 2, 0), Mattress + FVector(Side * 40, I < 2 ? -80 : -52, I < 2 ? 22 : 12));
}

FTransform BlendLoad(const FTransform &From, const FTransform &To, double T, double Arc = 0)
{
    FTransform Result;
    Result.Blend(From, To, T);
    Result.AddToTranslation(FVector::UpVector * (Arc * FMath::Sin(T * UE_DOUBLE_PI)));
    return Result;
}
}

void ASAHouse::ArrangeBed(bool Made)
{
    auto *Original = Props.FindChecked(TEXT("upstairs.master.bed"))->FindComponentByClass<UStaticMeshComponent>();
    Original->SetVisibility(false);
    auto *Frame = Props.FindChecked(TEXT("clean.frame")).Get();
    Frame->Visible(true);
    auto *Wood = Frame->FindComponentByClass<UStaticMeshComponent>();
    for (FName Slot : Wood->GetMaterialSlotNames())
        Wood->SetMaterialByName(Slot, Original->GetMaterial(Original->GetMaterialIndex(Slot)));
    for (int I = 0; I < 4; ++I)
    {
        auto *Pillow = Props.FindChecked(FString::Printf(TEXT("clean.pillow%d"), I)).Get();
        Pillow->Visible(true);
        Pillow->SetActorTransform(PlacePillow(I, false));
    }
    Props.FindChecked(TEXT("clean.covers"))->Visible(true);
    const FName Slots[] = {TEXT("linen"), TEXT("quilt"), TEXT("throw")};
    const double Done = Made ? 1 : 0;
    for (int I = 0; I < 3; ++I)
    {
        Fabrics[I].Mesh->SetMaterial(0, Original->GetMaterial(Original->GetMaterialIndex(Slots[I])));
        Fabrics[I].Drape({Done, Done, Done, Done, Done}, FTransform(Mattress), .1, true);
    }
}

void ASAHouse::MoveBedding(const FSABedPose &Pose, const FTransform &Frame, double Delta, int Layer)
{
    for (int I = 0; I < 3; ++I)
        if (Layer == INDEX_NONE || I == Layer)
            Fabrics[I].Drape(Pose, Frame, Delta);
}

void ASAHouse::CarryLoad(const FSAWorkStep &Step, const FTransform &View, double Delta)
{
    ReleaseTools();
    if (Step.Motion != M::Bin)
    {
        AnimateBedding(Step, View, 0, Delta);
        return;
    }
    auto *Bag = Props.FindChecked(TEXT("clean.bag")).Get();
    const FVector Hold = View.TransformPosition({47, 23, -15});
    Bag->SetActorLocationAndRotation(Hold - FVector::UpVector * 40, FRotator(0, View.Rotator().Yaw, 0));
    Bag->Visible(true);
    const FVector Right = View.GetUnitAxis(EAxis::Y);
    LeftHand = {};
    RightHand = {Hold + Right, View.GetUnitAxis(EAxis::X) - Right * .4, Right, 1, .95, Bag};
}

void ASAHouse::AnimateBedding(const FSAWorkStep &Step, const FTransform &View, double T, double Delta)
{
    const FVector Up = FVector::UpVector;
    const auto Motion = Step.Motion;
    const auto Ease = [T](double A, double B) { return FMath::SmoothStep(A, B, T); };
    const double Pull = Ease(.12, .86), Lift = FMath::Sin(Pull * UE_DOUBLE_PI);
    const bool Holding = Motion == M::Strip || Motion == M::WashLoad || Motion == M::DryLoad ||
                         Motion == M::LiftBasket || Motion == M::TakeLayer;
    const double Grasp = (Step.NeedsHands() ? 1 : Ease(0, .16)) * (Holding ? 1 : 1 - Ease(.84, 1));
    const FRotator Facing(0, View.Rotator().Yaw, 0);
    const FVector Right = View.GetUnitAxis(EAxis::Y), Ahead = Facing.Vector();
    const FTransform Arms(Facing, View.TransformPosition({51, 0, -25}));
    const auto Hold = [&](FVector Center, double Width, double Curl)
    {
        LeftHand = {Center - Right * Width, Ahead, -Right, Grasp, Curl};
        RightHand = {Center + Right * Width, Ahead, Right, Grasp, Curl};
    };
    if (Motion == M::SetPillowAside || Motion == M::PlacePillow)
    {
        const bool Aside = Motion == M::SetPillowAside;
        auto *Pillow = Props.FindChecked(FString::Printf(TEXT("clean.pillow%d"), Step.Item)).Get();
        const auto Frame = BlendLoad(PlacePillow(Step.Item, !Aside), PlacePillow(Step.Item, Aside), Pull, 42);
        Pillow->SetActorTransform(Frame);
        Hold(Frame.GetLocation() - 11 * Ahead, 18, .48);
        return;
    }
    FSABedPose Pose;
    Pose.Gather = 1;
    const FTransform Bed(Mattress);
    if (Motion == M::Strip)
    {
        Pose.Gather = Ease(.09, .78);
        const auto Frame = BlendLoad(Bed, Arms, Pose.Gather, 25);
        MoveBedding(Pose, Frame, Delta);
        Hold(FMath::Lerp(Step.Point + Up * 13, Arms.GetLocation(), Pose.Gather) + Up * (Lift * 15),
             32 - Pull * 12, .63);
        return;
    }
    if (Motion == M::WashLoad || Motion == M::DryLoad)
    {
        const double Insert = Ease(.12, .32) * (1 - Ease(.69, .91));
        Pose.Drum = Insert;
        const double Spin = Ease(.37, .66);
        Pose.Tumble = Motion == M::DryLoad ? Spin : 0;
        const auto Machine = Props.FindChecked(Step.Target)->GetActorTransform();
        const FVector Center = Machine.TransformPosition({0, 16, 43});
        const auto Frame = BlendLoad(Arms, FTransform(FRotator(0, Facing.Yaw, Spin * 720), Center), Insert);
        MoveBedding(Pose, Frame, Delta);
        RightHand = {Frame.GetLocation() + Right * (19 - 10 * Insert) - Ahead * (Insert * 25),
                     Ahead, Right, 1 - .7 * Insert, .59};
        if (Insert == 0)
            LeftHand = {Frame.GetLocation() - Right * 19, Ahead, -Right, 1, .56};
        return;
    }

    Pose.Tumble = 1;
    auto *Basket = Props.FindChecked(TEXT("clean.basket")).Get();
    const auto Inside = [&](FTransform Base)
    {
        Base.AddToTranslation(Up * 20);
        return Base;
    };
    if (Motion == M::FillBasket || Motion == M::TakeLayer)
    {
        const bool Take = Motion == M::TakeLayer;
        const double Away = Take ? Pull : 1 - Pull;
        Pose.Basket = Away < .18;
        Pose.Separate = Take ? Pull : 0;
        const auto Frame = BlendLoad(Inside(Basket->GetActorTransform()), Arms, Away, 29);
        MoveBedding(Pose, Frame, Delta, Step.Item);
        Hold(Frame.GetLocation(), Take ? 12 : 18, .66);
        return;
    }
    if (Motion == M::LiftBasket || Motion == M::SetBasketDown)
    {
        const FVector Rug(1222, -350, 344);
        const bool LiftBasket = Motion == M::LiftBasket;
        const FTransform Carry(Facing, Arms.GetLocation() + Ahead * 8 - Up * 23);
        const auto Base = BlendLoad(LiftBasket ? Basket->Baseline : FTransform(FRotator(0, -90, 0), Rug),
                                    Carry, LiftBasket ? Pull : 1 - Pull, 11);
        Basket->SetActorTransform(Base);
        Pose.Basket = true;
        MoveBedding(Pose, Inside(Base), Delta);
        const FVector Handle = Base.GetUnitAxis(EAxis::Y) * 28;
        const FVector Center = Base.GetLocation() + Up * 32;
        const FVector Side = (Handle | Right) < 0 ? -Handle : Handle;
        LeftHand = {Center - Side, Ahead, -Right, Grasp, 1.05};
        RightHand = {Center + Side, Ahead, Right, Grasp, 1.05};
        return;
    }

    const bool Single = Step.Item != INDEX_NONE;
    const auto Progress = [&](M Stage) { return Motion == Stage ? Pull : double(Motion > Stage); };
    Pose.Gather = Single ? 1 - Progress(M::Spread) : 0;
    Pose.Separate = 1;
    Pose.Spread = Progress(M::Spread);
    Pose.Smooth = Progress(M::Smooth);
    Pose.Left = Progress(M::TuckLeft);
    Pose.Right = Progress(M::TuckRight);
    Pose.Roll = Progress(M::Roll);
    const auto Frame = Single ? BlendLoad(Arms, Bed, Pose.Spread, 19) : Bed;
    MoveBedding(Pose, Frame, Delta, Step.Item);
    if (Motion == M::Spread)
    {
        const FVector Start = Single ? Arms.GetLocation() : Step.Point + Up * 8;
        Hold(FMath::Lerp(Start, Step.Point + Ahead * 26, Pull) + Up * (31 * Lift), 13 + Pull * 25, .6 - Pull * .44);
        return;
    }
    const auto Press = [&](FVector Point, FVector Direction, double Curl)
    {
        LeftHand = {Point - Right * 18, Direction, Up, Grasp, Curl};
        RightHand = {Point + Right * 18, Direction, Up, Grasp, Curl};
    };
    if (Motion == M::Smooth)
    {
        const double Pass = FMath::Sin(Pull * 4 * UE_DOUBLE_PI);
        Press(Step.Point + Ahead * (Pull * 42 - 36) + Right * (Pass * 15) + Up * (4 + 2 * Pass), Ahead, .09);
        return;
    }
    if (Motion == M::Roll)
    {
        Press(Step.Point + FVector(8 - 18 * Pull, 37 * Pull - 17, 3 + Lift * 13), Ahead - Up * .3, .21 + .64 * Lift);
        return;
    }
    const double Dip = FMath::Square(FMath::Sin(3 * UE_DOUBLE_PI * Pull));
    const FVector Edge = Step.Point + FVector(0, 83 * Pull - 44, 6 - 17 * Dip);
    Press(Edge + Ahead * (14 * Dip - 12), Ahead - Up * .62, .23 + .44 * Dip);
}
