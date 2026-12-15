#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAHouse.h"
#include "SAAudio.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
const FVector Counter(886, -423, 94.2);
const FVector MugSpot(971, -203, 98.4);
}

void ASAGameMode::BeginRoutines()
{
    ClockMinutes = 8 * 60;
    TimeNote.Reset();
    MugAge = TimeLeft = TimeShade = WorkSeconds = MinuteFraction = 0;
    PetAge = -1;
    VisitAge = -1;
    bLostTime = bFocusedTime = bMovedCup = false;
    for (auto &Pair : Work)
        for (auto &Step : Pair.Value.Steps)
        {
            if (House->RoomPoint(Step.Point) != Step.Point)
            {
                Step.Point = House->RoomPoint(Step.Point);
                Step.Stand = House->RoomPoint(Step.Stand);
            }
            House->Soil(Step);
        }
}

void ASAGameMode::SkipTime(int Minutes, const TCHAR *Note, bool FadeOut)
{
    bFadeTime = FadeOut;
    ClockMinutes += Minutes;
    TimeNote = FString::Printf(TEXT("%s    %02d:%02d"), Note, ClockMinutes / 60 % 24, ClockMinutes % 60);
    TimeLeft = 3;
}

void ASAGameMode::FinishRoutine(const FString &Id)
{
    WorkSeconds += TaskTime;
    if (Id == TEXT("kitchen.range"))
    {
        if (Story.Day == 2 || Story.Day == 5 || Story.Day == 8)
            SkipTime(38, TEXT("I dozed off after breakfast."));
        FSAWorkStep Step{};
        FString Repair;
        if (Story.Day == 2 || Story.Day == 7)
        {
            Repair = TEXT("clean.cup");
            Step = {ESAWork::Cup, TEXT("kitchen.island"), MugSpot, {968, -318, 90},
                    TEXT("Pick up the mug and wipe the spill on the island.")};
            House->Props.FindChecked(TEXT("story.mug"))->SetActorLocation(MugSpot);
            bMovedCup = true;
        }
        if (Story.Day == 4)
        {
            Repair = TEXT("clean.curtain");
            Step = {ESAWork::Curtain, TEXT("window.frame.760"), {688, 441, 135}, {712, 350, 90},
                    TEXT("Mend the torn living room curtain by the hearth.")};
        }
        if (Story.Day == 6)
        {
            Repair = TEXT("clean.ornament");
            Step = {ESAWork::Ornament, TEXT("foyer.table"), {322, -68, 80}, {317, 22, 90},
                    TEXT("Repair the vase on the front hall table.")};
        }
        if (!Repair.IsEmpty())
        {
            Daily.Tasks.Add(Repair);
            Story.Done.push_back(false);
            Work.Add(Repair).Steps.Add(Step);
            PetAge = 0;
        }
    }
    if (Story.Day >= 3 && Story.Day < 9 && !bFocusedTime && WorkSeconds >= 13)
    {
        bFocusedTime = true;
        SkipTime(71, TEXT("I got caught up in that. An hour went by."), false);
    }
    if ((Story.Day == 4 || Story.Day == 6 || Story.Day == 8) && !bLostTime && WorkSeconds >= 18)
    {
        bLostTime = true;
        SkipTime(104, TEXT("I don't remember the last hour and a half."));
        House->Props.FindChecked(TEXT("story.mug"))->SetActorLocation(Counter);
    }
}

void ASAGameMode::PutDownCup()
{
    if (!HasMug())
        return;
    House->ReleaseTools();
    House->Props.FindChecked(TEXT("story.mug"))->SetActorLocationAndRotation(Counter, FRotator::ZeroRotator);
    MugAge = 0;
}

void ASAGameMode::UpdateRoutines(float Delta)
{
    if (!Story.List || Story.Day >= SA::LastDay)
        return;
    MinuteFraction += Delta / 4.;
    ClockMinutes += int(MinuteFraction);
    MinuteFraction -= int(MinuteFraction);
    TimeLeft = FMath::Max(0., TimeLeft - Delta);
    TimeShade = 0;
    if (!TimeLeft)
        TimeNote.Reset();
    if (IsDozing())
        TimeShade = FMath::SmoothStep(1.6, 2.2, TimeLeft) * (1 - FMath::SmoothStep(2.75, 3., TimeLeft));
    auto *Player = Character();
    const FVector Position = Player->GetActorLocation();
    if (PetAge >= 0)
    {
        const auto &Repair = Work.FindChecked(Daily.Tasks.Last());
        if (Repair.Index == 0 && (!IsDoingTask() || ActiveTask != Daily.Tasks.Num() - 1))
        {
            PetAge = FMath::Min(1., PetAge + Delta / 2.4);
            House->PlayCat(Repair.Current(), PetAge, Position);
        }
        if (PetAge == 1 || ActiveTask == Daily.Tasks.Num() - 1)
            PetAge = -1;
    }
    if (VisitAge < 0 && (Story.Day == 3 || Story.Day == 7) && Position.Z < 240)
    {
        VisitAge = 0;
        if (!House->DoorOpen(TEXT("front.door")))
            House->ToggleDoor(TEXT("front.door"), {-80, 0, 90});
        Audio->Door();
    }
    if (VisitAge >= 0 && VisitAge < 1)
    {
        VisitAge = FMath::Min(1., VisitAge + Delta / 8.);
        House->Visit(VisitAge);
    }
    if (IsDoingTask() || IsCarrying() || !CanMove())
        return;
    auto *Cup = House->Props.FindChecked(TEXT("story.mug")).Get();
    if (!bMovedCup && Position.Z < 200 && Position.X > 645 && Position.X < 1230 && Position.Y < -32 &&
        FVector::Dist2D(Position, Cup->GetActorLocation()) < 169)
    {
        bMovedCup = true;
        MugAge = .001;
        CupStart = Cup->GetActorLocation();
    }
    if (!HasMug())
        return;
    MugAge += Delta;
    if (MugAge >= 2.75 || Position.X < 620 || Position.Y > 10)
    {
        PutDownCup();
        return;
    }
    House->ReleaseTools();
    const FTransform Eye = Player->Camera->GetComponentTransform();
    const double Pick = FMath::SmoothStep(0., .62, MugAge);
    const double Drop = FMath::SmoothStep(2., 2.75, MugAge);
    const FVector Lift = FMath::Lerp(CupStart, Eye.TransformPosition({42, 18, -28}), Pick);
    const FVector Spot = FMath::Lerp(Lift, Counter, Drop);
    Cup->SetActorLocation(Spot);
    House->RightHand = {Spot + Eye.GetUnitAxis(EAxis::Y) * 6 + FVector(0, 0, 7), Eye.GetUnitAxis(EAxis::X),
                        Eye.GetUnitAxis(EAxis::Y), FMath::Min(Pick * 3., 1.) * (1 - Drop), .92};
    if (Pick > .5 && Drop < .32)
        House->RightHand.Tool = Cup;
}

void ASAGameMode::SecondaryAction()
{
    if (Stage == ESAStage::Sleep)
    {
        Sleep.ToggleCovers();
        Audio->Transition();
        return;
    }
    if (Stage != ESAStage::Day || View != ESAView::None)
        return;
    PutDownCup();
    if (!IsDoingTask())
        return;
    const FString Id = Today().Tasks[ActiveTask];
    Interrupted.Add(Id, TaskTime);
    auto *Camera = Character()->Camera.Get();
    const auto *Job = Work.Find(Id);
    House->Interrupt(Id, Job ? &Job->Current() : nullptr, Camera->GetComponentTransform());
    Camera->bUsePawnControlRotation = true;
    Camera->SetRelativeLocationAndRotation({0, 0, 77}, FRotator::ZeroRotator);
    ActiveTask = INDEX_NONE;
    TaskTime = 0;
}

void ASAHouse::Interrupt(const FString &Id, const FSAWorkStep *Step, const FTransform &View)
{
    ReleaseTools();
    if (Step)
    {
        const auto M = Step->Motion;
        if (M == ESAWork::Move || M == ESAWork::Bag || M == ESAWork::Bin ||
            M == ESAWork::Strip || M == ESAWork::LiftBasket || M == ESAWork::TakeLayer)
            AnimateWork(*Step, View, 0);
        if (M == ESAWork::Bowl || M == ESAWork::Washer || M == ESAWork::Dryer ||
            M == ESAWork::WashLoad || M == ESAWork::DryLoad)
            Props.FindChecked(Step->Target)->FindComponentByClass<UStaticMeshComponent>()->SetVisibility(true);
        if (M == ESAWork::Fridge)
            Props.FindChecked(Step->Target)->Reset();
        if (M == ESAWork::Bag)
            Props.FindChecked(TEXT("clean.bag"))->Visible(true);
    }
    if (!Step && Id != TEXT("story.plant") && Id != TEXT("kitchen.range"))
    {
        auto *Item = Props.FindChecked(Id == TEXT("upstairs.master.dresser") ? TEXT("story.dresserBook") : Id).Get();
        Item->Reset();
        Item->Visible(true);
    }
    for (const TCHAR *Tool : {TEXT("task.light"), TEXT("task.toast"), TEXT("task.bitten"), TEXT("task.plate"),
         TEXT("task.can"), TEXT("task.water"), TEXT("task.milk"), TEXT("kitchen.water"), TEXT("clean.sponge"),
         TEXT("clean.plate"), TEXT("clean.foam"), TEXT("clean.spoon"), TEXT("clean.head"), TEXT("clean.motor"),
         TEXT("clean.nozzle"), TEXT("clean.cloth"), TEXT("clean.broom"), TEXT("clean.duster"), TEXT("clean.extension"),
         TEXT("clean.filter"), TEXT("clean.brush"), TEXT("clean.bowl"), TEXT("clean.seat"), TEXT("clean.hatch"), TEXT("clean.shell")})
        Props.FindChecked(Tool)->Visible(false);
    if (Step && Step->Motion == ESAWork::Stir)
        Props.FindChecked(TEXT("clean.salad"))->Visible(false);
    ReleaseTools();
}
