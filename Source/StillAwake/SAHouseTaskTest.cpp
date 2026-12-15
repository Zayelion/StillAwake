#include "SAHouse.h"
#include "SAChores.h"
#include "Core/SAStory.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "ProceduralMeshComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSAHouseTaskTest, "StillAwake.Content.ChecklistAnimations",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSAHouseTaskTest::RunTest(const FString &Parameters)
{
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Checklist world"), World))
        return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    auto *House = World->SpawnActor<ASAHouse>();
    House->Build();
    auto Prop = [&](const TCHAR *Id) { return House->Props.FindChecked(Id).Get(); };
    const FTransform View(FRotator(-25, -90, 0), {1026, -310, 165});
    const TCHAR *Range = TEXT("kitchen.range");
    House->AnimateTask(Range, View, .4);
    auto *Toast = Prop(TEXT("task.toast"));
    auto *Bitten = Prop(TEXT("task.bitten"));
    TestTrue(TEXT("Breakfast starts with a whole slice"), !Toast->IsHidden() && Bitten->IsHidden());
    House->AnimateTask(Range, View, .56);
    TestTrue(TEXT("Slice reaches the mouth"), FVector::Dist(Toast->GetActorLocation(), View.GetLocation()) < 13);
    House->AnimateTask(Range, View, .73);
    TestTrue(TEXT("A bite is missing on the return"), Toast->IsHidden() && !Bitten->IsHidden());
    House->AnimateTask(Range, View, 1);
    TestTrue(TEXT("Plate and toast clear"), Bitten->IsHidden() && Prop(TEXT("task.plate"))->IsHidden());

    auto *Water = Prop(TEXT("task.water"));
    House->AnimateTask(TEXT("story.plant"), View, .2);
    TestTrue(TEXT("Can comes up before pouring"), !Prop(TEXT("task.can"))->IsHidden() && Water->IsHidden());
    House->AnimateTask(TEXT("story.plant"), View, .5);
    TestTrue(TEXT("Tilted can pours"), !Water->IsHidden() && Prop(TEXT("task.can"))->GetActorRotation().Pitch < -30);
    House->AnimateTask(TEXT("story.plant"), View, 1);
    TestTrue(TEXT("Pour stops"), Water->IsHidden() && Prop(TEXT("task.can"))->IsHidden());

    for (const TCHAR *Id : {TEXT("porch.newspaper"), TEXT("story.laundry"), TEXT("kitchen.dishes")})
    {
        House->Reset();
        House->DressDay(2, false);
        auto *Item = Prop(Id);
        const FTransform Rest = Item->GetActorTransform();
        House->AnimateTask(Id, View, .5);
        TestTrue(FString(Id) + TEXT(" moves into both hands before being put away"),
                 !Item->IsHidden() && !Item->GetActorEnableCollision() && !Rest.Equals(Item->GetActorTransform()) &&
                 House->LeftHand.Weight > .9 && House->RightHand.Weight > .9);
        House->AnimateTask(Id, View, 1);
        TestTrue(FString(Id) + TEXT(" clears after pickup"), Item->IsHidden());
        House->Reset();
        TestTrue(FString(Id) + TEXT(" returns to its original location"), Rest.Equals(Item->GetActorTransform()));
    }

    const TCHAR *Fridge = TEXT("kitchen.fridgeDoor");
    const FRotator Closed = Prop(Fridge)->GetActorRotation();
    House->AnimateTask(Fridge, View, .5);
    TestTrue(TEXT("Fridge opens for groceries"), !Prop(Fridge)->GetActorRotation().Equals(Closed) &&
             !Prop(TEXT("task.milk"))->IsHidden());
    auto *Light = Prop(TEXT("task.light"));
    TestTrue(TEXT("Open refrigerator is lit"), !Light->IsHidden() &&
             Light->FindComponentByClass<UPointLightComponent>()->Intensity > 0);
    House->AnimateTask(Fridge, View, 1);
    TestTrue(TEXT("Fridge closes and collision returns"), Prop(Fridge)->GetActorRotation().Equals(Closed) &&
             Prop(Fridge)->GetActorEnableCollision() && Prop(TEXT("task.milk"))->IsHidden() && Light->IsHidden());

    House->DressDay(9, true);
    auto *Book = Prop(TEXT("story.dresserBook"));
    const FTransform Initial = Book->GetActorTransform();
    House->AnimateTask(TEXT("upstairs.master.dresser"), View, .5);
    TestTrue(TEXT("Book lifts off the relocated dresser"), !Book->GetActorLocation().Equals(Initial.GetLocation()));
    House->AnimateTask(TEXT("upstairs.master.dresser"), View, 1);
    TestTrue(TEXT("Book returns squared with the lower volume"),
             Book->GetActorLocation().Equals(Initial.GetLocation(), .01) &&
             Book->GetRootComponent()->GetRelativeRotation().Equals(FRotator(0, -5, 0), .01));
    House->AnimateTask(Range, View, .45);
    House->Reset();
    TestTrue(TEXT("Reset during breakfast clears the food"), Toast->IsHidden() && Prop(TEXT("task.plate"))->IsHidden());
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSABeddingTest, "StillAwake.Content.Bedding",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSABeddingTest::RunTest(const FString &Parameters)
{
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Bedding world"), World))
        return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    FSABedCloth Sheet;
    Sheet.Build(World->SpawnActor<ASAProp>(), 0);
    FSABedPose Pose;
    auto Settle = [&] { Sheet.Drape(Pose, FTransform::Identity, .1, true); };
    auto Point = [&](int X, int Y)
    {
        return Sheet.Mesh->GetProcMeshSection(0)->ProcVertexBuffer[Y * 97 + X].Position;
    };
    Pose.Spread = 1;
    Settle();
    const double Raised = Point(24, 32).Z + Point(48, 32).Z + Point(72, 32).Z;
    Pose.Smooth = 1;
    Settle();
    TestTrue(TEXT("Smoothing flattens the raised center"),
             Raised > Point(24, 32).Z + Point(48, 32).Z + Point(72, 32).Z + 3);
    const FVector Left = Point(0, 32), Right = Point(96, 32), Top = Point(48, 0);
    Pose.Left = 1;
    Settle();
    TestTrue(TEXT("Left hem goes under the mattress on its own"), Point(0, 32).X > Left.X + 5 &&
             Point(0, 32).Z < -18 && Point(96, 32).Equals(Right, 1));
    Pose.Right = 1;
    Settle();
    TestTrue(TEXT("Separate right tuck"), Point(96, 32).X < Right.X - 5 && Point(96, 32).Z < -18);
    Pose.Roll = 1;
    Settle();
    TestTrue(TEXT("Top edge turns back over the sheet"), Point(48, 0).Y > Top.Y + 25 && Point(48, 0).Z > Top.Z);
    Pose.Gather = Pose.Tumble = 1;
    Sheet.Jumble(1);
    Settle();
    const FVector Bundle = Point(24, 13);
    const int Count = Sheet.Mesh->GetProcMeshSection(0)->ProcVertexBuffer.Num();
    Sheet.Drape(Pose, FTransform(FVector(11, 0, 0)), .033);
    TestFalse(TEXT("Moving the load flexes the cloth in its local frame"), Point(24, 13).Equals(Bundle, .05));
    Sheet.Jumble(2);
    Settle();
    TestFalse(TEXT("Different loads jumble the folds"), Point(24, 13).Equals(Bundle, 1));
    Sheet.Jumble(1);
    Settle();
    TestTrue(TEXT("Repeatable dryer load"), Point(24, 13).Equals(Bundle, .001));
    TestEqual(TEXT("Same grid after transport"), Sheet.Mesh->GetProcMeshSection(0)->ProcVertexBuffer.Num(), Count);
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSAWeeklyChoreTest, "StillAwake.Content.WeeklyChores",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSAWeeklyChoreTest::RunTest(const FString &Parameters)
{
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Cleaning world"), World))
        return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    auto *House = World->SpawnActor<ASAHouse>();
    House->Build();
    auto Prop = [&](const TCHAR *Id) { return House->Props.FindChecked(Id).Get(); };
    auto *Covers = Prop(TEXT("clean.covers"));
    TArray<UProceduralMeshComponent *> Layers;
    Covers->GetComponents(Layers);
    if (!TestEqual(TEXT("Independent sheet, quilt and throw"), Layers.Num(), 3))
        return false;
    const auto Bedding = PlanWork({SA::Chore::Sheets, 0});
    TestEqual(TEXT("Each laundry action takes one input"), Bedding.Steps.Num(), 32);
    for (int I = 0; I < 3; ++I)
    {
        int Step = 10 + 6 * I;
        using enum ESAWork;
        for (const auto Motion : {TakeLayer, Spread, Smooth, TuckLeft, TuckRight, Roll})
        {
            if (!TestTrue(TEXT("Layer sequence"), Bedding.Steps.IsValidIndex(Step) &&
                Bedding.Steps[Step].Motion == Motion && Bedding.Steps[Step].Item == I))
                return false;
            ++Step;
        }
    }
    House->PrepareStep(GetChoreId(SA::Chore::Sheets), Bedding.Current());
    TestTrue(TEXT("Door starts open for bedding"), House->DoorOpen(TEXT("laundry.door")));
    FHitResult Hit;
    const auto Capsule = FCollisionShape::MakeCapsule(28, 87);
    TestFalse(TEXT("Player carrying bedding can enter the laundry room"),
              World->SweepSingleByChannel(Hit, {1678, -427, 90}, {1678, -585, 90}, FQuat::Identity, ECC_Pawn, Capsule));
    for (int I = 0; I < SA::ChoreCount; ++I)
        for (int Location = 0; Location < 4; ++Location)
            for (const auto &Step : PlanWork({SA::Chore(I), Location}).Steps)
                TestFalse(Step.Hint + TEXT(" has standing room"),
                          World->OverlapBlockingTestByChannel(Step.Stand, FQuat::Identity, ECC_Pawn, Capsule));
    for (int Day = 1; Day <= SA::LastDay; ++Day)
    {
        House->Reset();
        House->DressDay(Day, Day >= 3);
        const FBox Loose = Covers->GetComponentsBoundingBox(true);
        House->ArrangeBed(true);
        TestTrue(TEXT("Wake with covers turned back"), !Covers->IsHidden() &&
                 Loose.Min.Y > Covers->GetComponentsBoundingBox(true).Min.Y + 32);
    }
    for (int I = 0; I < SA::ChoreCount; ++I)
    {
        const auto Job = SA::Chore(I);
        const FString Id = GetChoreId(Job);
        House->Reset();
        House->DressDay(1, false);
        const auto Work = PlanWork({Job, 0});
        TestFalse(Id + TEXT(" has steps"), Work.Steps.IsEmpty());
        for (int S = 0; S < Work.Steps.Num(); ++S)
        {
            const auto &Step = Work.Steps[S];
            House->PrepareStep(Id, Step);
            const FVector Eye = Step.Stand + FVector(0, 0, 77);
            const FTransform View((Step.Point - Eye).Rotation(), Eye);
            auto *Target = House->Props.FindRef(Step.Target).Get();
            TestTrue(Id + TEXT(" has a target"), Target || Step.Target.IsEmpty());
            const auto Initial = Target ? Target->GetActorTransform() : FTransform::Identity;
            House->Soil(Step);
            const auto CountSpots = [&]()
            {
                auto *Spots = Prop(*FString::Printf(TEXT("soil.%d.%s"), int(Step.Motion), *Step.Target));
                int Count = 0;
                for (auto *Spot : TInlineComponentArray<UStaticMeshComponent *>(Spots))
                    Count += Spot->IsVisible();
                return Count;
            };
            const int Before = Step.Motion == ESAWork::Wipe ? CountSpots() : 0;
            House->AnimateWork(Step, View, .3);
            const FVector Start = House->RightHand.Point;
            House->AnimateWork(Step, View, .52);
            TestTrue(Step.Hint + TEXT(" moves hands"), House->RightHand.Weight > .2 &&
                (!Start.Equals(House->RightHand.Point) || House->LeftHand.Weight > .5));
            if (Step.Motion == ESAWork::Wipe)
            {
                const int Left = CountSpots();
                TestTrue(TEXT("Contact clears only part of the dirt"), Left > 0 && Left < Before);
                House->Interrupt(Id, &Step, View);
                TestTrue(TEXT("Stopping a wipe keeps its progress"), CountSpots() == Left &&
                         Prop(TEXT("clean.cloth"))->IsHidden());
            }
            if (Step.Motion == ESAWork::Bin)
                TestTrue(TEXT("Bin opens before drop"), Prop(TEXT("clean.lid"))->GetActorRotation().Roll < -90);
            if (Step.Motion == ESAWork::Move)
            {
                TestFalse(TEXT("Furniture shifts"), Initial.Equals(Target->GetActorTransform()));
                House->Interrupt(Id, &Step, View);
                TestTrue(TEXT("Interrupted furniture remains solid"), Initial.Equals(Target->GetActorTransform()) &&
                         Target->GetActorEnableCollision());
                House->AnimateWork(Step, View, .62);
            }
            House->AnimateWork(Step, View, 1);
            if (Step.Motion == ESAWork::Wipe)
                TestEqual(TEXT("Completed wipe clears remaining dirt"), CountSpots(), 0);
            if (Step.Motion == ESAWork::LiftBasket || Step.Motion == ESAWork::Strip)
            {
                FTransform Moving = View;
                Moving.AddToTranslation({63, 46, -2});
                House->CarryLoad(Work.Steps[S + 1], Moving, .05);
                const auto Held = Covers->GetComponentsBoundingBox(true);
                TestTrue(TEXT("Cradled load moves with both hands"), !Covers->IsHidden() &&
                    FVector::Dist(Held.GetCenter(), Moving.GetLocation()) < 76 && Held.GetSize().GetMin() > 24 &&
                    House->LeftHand.Weight > .9 && House->RightHand.Weight > .9);
                for (auto *Layer : Layers)
                    TestTrue(TEXT("Full cloth grid travels at unit scale"), Layer->GetComponentScale().Equals(FVector::OneVector)
                        && Layer->GetProcMeshSection(0)->ProcVertexBuffer.Num() == 2 * 97 * 65);
            }
            if (Step.Motion == ESAWork::Move)
                TestTrue(TEXT("Furniture restored"), Initial.Equals(Target->GetActorTransform()) && Target->GetActorEnableCollision());
            if (Step.Motion == ESAWork::SetBasketDown)
                TestTrue(TEXT("Basket at the foot of the bed"), Prop(TEXT("clean.basket"))->GetActorLocation()
                         .Equals({1222, -350, 344}, 1));
            TestTrue(TEXT("Tool light clears"), Prop(TEXT("task.light"))->IsHidden());
        }
        if (Job == SA::Chore::Bed || Job == SA::Chore::Sheets)
        {
            TestTrue(TEXT("Finished bed"), !Covers->IsHidden() &&
                     Covers->GetComponentsBoundingBox(true).GetSize().Y > 140);
            for (int P = 0; P < 4; ++P)
                TestTrue(TEXT("Pillow back on mattress"), Prop(*FString::Printf(TEXT("clean.pillow%d"), P))->GetActorLocation().Z > 405);
        }
        if (Job == SA::Chore::Trash)
            TestTrue(TEXT("Bag in bin, lid shut"), Prop(TEXT("clean.bag"))->IsHidden() &&
                     Prop(TEXT("clean.lid"))->GetActorRotation().IsNearlyZero());
    }
    House->Reset();
    TestTrue(TEXT("Inspections restore the original bed"), Covers->IsHidden() && Prop(TEXT("upstairs.master.bed"))
             ->FindComponentByClass<UStaticMeshComponent>()->IsVisible());
    return !HasAnyErrors();
}
#endif
