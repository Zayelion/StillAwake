#include "SAHouse.h"
#include "SAChores.h"
#include "Components/StaticMeshComponent.h"
#include "Math/RotationMatrix.h"

namespace
{
using JobMotion = ESAWork;
FString GetMarkId(const FSAWorkStep &Step)
{
    return FString::Printf(TEXT("soil.%d.%s"), int(Step.Motion), *Step.Target);
}

bool LeavesMarks(JobMotion M)
{
    using enum ESAWork;
    return M == Wipe || M == Scrub || M == Mirror || M == Bowl || M == Tub || M == Trim ||
           M == Dust || M == Fixture || M == Move || M == Upholstery || M == Washer || M == Dryer || M == Fridge;
}
}

void ASAHouse::BuildMarks()
{
    for (int J = 0; J < SA::ChoreCount; ++J)
        for (int Place = 0; Place < 4; ++Place)
            for (const auto &Step : PlanWork({SA::Chore(J), Place}).Steps)
            {
                if (!LeavesMarks(Step.Motion) || Props.Contains(GetMarkId(Step)))
                    continue;
                auto *Spots = Group(GetMarkId(Step));
                FRandomStream Random(74 + J);
                for (int I = 0; I < 26; ++I)
                {
                    const double R = Random.FRandRange(.65, 3.75);
                    const double X = Random.FRandRange(-21, 21);
                    const double Y = Random.FRandRange(-8, 8);
                    auto *Spot = Shape(Spots, Sphere, {X, Y, 0}, {R * 1.64, R, .24},
                                       I % 3 ? TEXT("soil") : TEXT("jute"), false);
                    Spot->SetRelativeRotation({0, Random.FRandRange(-30, 30), 0});
                    Spot->SetCastShadow(false);
                }
            }
}

void ASAHouse::Soil(const FSAWorkStep &Step)
{
    using enum ESAWork;
    if (!LeavesMarks(Step.Motion))
        return;
    auto *Spots = Props.FindChecked(GetMarkId(Step)).Get();
    const FVector Ahead = (Step.Point - Step.Stand).GetSafeNormal2D();
    const FVector Right = FVector::UpVector ^ Ahead;
    const bool Vertical = Step.Motion == Mirror || Step.Motion == Trim;
    FVector Normal = Vertical ? -Ahead : FVector::UpVector;
    FVector Center = Step.Point;
    if (Step.Motion == Fixture)
        Normal = -FVector::UpVector;
    if (Step.Motion == Move)
        Center = FVector(Center.X, Center.Y, 2.1) + Right * 20 - Ahead * 31;
    if (Step.Motion == Washer || Step.Motion == Dryer)
        Center += Ahead * 14 - FVector::UpVector * 16;
    if (Step.Motion == Fridge)
        Center = {1148, -398, 111};
    if (Step.Motion == Bowl)
        Center.Z -= 2;
    const double Size = Step.Motion == Bowl || Step.Motion == Scrub || Step.Motion == Fixture ? .52 : 1.;
    Spots->SetActorScale3D({Size, Size, 1});
    Spots->SetActorLocationAndRotation(Center + Normal * .48, FRotationMatrix::MakeFromZX(Normal, Right).Rotator());
    for (auto *Spot : TInlineComponentArray<UStaticMeshComponent *>(Spots))
        Spot->SetVisibility(true);
    Spots->Visible(true);
}

void ASAHouse::ClearMarks(const FSAWorkStep &Step, FVector Contact, double T)
{
    if (!LeavesMarks(Step.Motion))
        return;
    auto *Spots = Props.FindChecked(GetMarkId(Step)).Get();
    if (Spots->IsHidden() || T < .2)
        return;
    const double Reach = Step.Motion == JobMotion::Wipe ? 9 : 14;
    for (auto *Spot : TInlineComponentArray<UStaticMeshComponent *>(Spots))
    {
        if (T >= .86 || FVector::DistSquared(Contact, Spot->GetComponentLocation()) <= Reach * Reach)
            Spot->SetVisibility(false);
    }
    if (T >= .86)
        Spots->Visible(false);
}
