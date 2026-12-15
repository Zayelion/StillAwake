#include "SAHouse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSAHouseLayoutTest, "StillAwake.Content.HouseLayout",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSAHouseLayoutTest::RunTest(const FString &Parameters)
{
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("House layout test world created"), World))
        return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };
    auto *House = World->SpawnActor<ASAHouse>();
    House->Build();

    auto *Yard = House->Props.FindRef(TEXT("exterior.grounds")).Get();
    if (!TestNotNull(TEXT("The house has a shared exterior"), Yard))
        return false;
    TInlineComponentArray<UStaticMeshComponent *> Scenery(Yard);
    auto *Horizon = House->Props.FindChecked(TEXT("exterior.horizon")).Get();
    TInlineComponentArray<UStaticMeshComponent *> Distant(Horizon);
    Scenery.Append(Distant);
    int Trees = 0;
    for (auto *Mesh : Scenery)
    {
        TestFalse(TEXT("Outdoor scenery cannot obstruct a porch or balcony"), Mesh->IsCollisionEnabled());
        auto *Instances = Cast<UInstancedStaticMeshComponent>(Mesh);
        if (Instances && Instances->GetStaticMesh() && Instances->GetStaticMesh()->GetBounds().BoxExtent.Z > 500)
            Trees += Instances->GetInstanceCount();
    }
    TestTrue(TEXT("The woods contain full-height instanced trees"), Trees > 40);
    auto *Table = House->Props.FindChecked(TEXT("dining.table")).Get();
    FVector Home = Table->GetActorLocation();
    House->DressDay(3, true);
    TestTrue(TEXT("The dining room trades places with the study"), !Table->GetActorLocation().Equals(Home) &&
             House->RoomPoint(Home).Equals(Table->GetActorLocation()));
    TestTrue(TEXT("The view beyond the porch turns on waking"), FMath::Abs(Horizon->GetActorRotation().Yaw) > 179);
    House->Reset();
    TestTrue(TEXT("Returning home restores the room"), Table->GetActorLocation().Equals(Home));
    auto CheckLight = [&](float Expected)
    {
        int Count = 0;
        for (auto *Mesh : Scenery)
        {
            float Daylight = -1;
            auto *Material = Mesh->GetMaterial(0);
            if (Material && Material->GetScalarParameterValue(FName(TEXT("Daylight")), Daylight) && Daylight == Expected)
                ++Count;
        }
        TestEqual(TEXT("The sky and landscape share the story lighting"), Count, Scenery.Num());
    };
    int Panes = 0;
    for (const auto &Prop : House->Groups)
    {
        TInlineComponentArray<UStaticMeshComponent *> Parts(Prop.Get());
        for (auto *Part : Parts)
        {
            auto *Material = Part->GetMaterial(0);
            if (!Material)
                continue;
            TestFalse(TEXT("No pine prints on the windows or around the house"), Material->GetName().EndsWith(TEXT("Pines")));
            if (Material->GetFName() == TEXT("M_WindowGlass") && IsTranslucentBlendMode(Material->GetBlendMode()) &&
                Part->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && Part->IsCollisionEnabled())
                ++Panes;
        }
    }
    TestEqual(TEXT("Both floors keep solid windows with a clear view"), Panes, 16);
    FHitResult View;
    TestTrue(TEXT("The view from the kitchen reaches the window without hitting a cabinet"),
             World->LineTraceSingleByChannel(View, {541, -351, 174}, {541, -510, 174}, ECC_Visibility) &&
                 View.GetComponent()->GetMaterial(0)->GetFName() == TEXT("M_WindowGlass"));
    CheckLight(0);

    const auto CheckSurface = [this, World](const FVector &Position, const TCHAR *Label)
    {
        const FVector Offset(0, 0, 12);
        FHitResult Hit;
        const bool bHit = World->SweepSingleByChannel(Hit, Position + Offset, Position - Offset, FQuat::Identity,
                                                     ECC_Visibility, FCollisionShape::MakeSphere(.5f));
        TestTrue(FString::Printf(TEXT("%s at %s (collision height %.2f)"), Label, *Position.ToString(), Hit.ImpactPoint.Z),
                 bHit && FMath::IsNearlyEqual(Hit.ImpactPoint.Z, Position.Z, 2.0));
    };
    const auto CheckSpan = [this, World](const FVector &Position, const FVector &Axis, double Nominal, const TCHAR *Label)
    {
        FHitResult Near, Far;
        const bool bNear = World->LineTraceSingleByChannel(Near, Position, Position - Nominal * Axis, ECC_Visibility);
        const bool bFar = World->LineTraceSingleByChannel(Far, Position, Position + Nominal * Axis, ECC_Visibility);
        const double Span = FVector::Dist(Near.ImpactPoint, Far.ImpactPoint);
        // Nominal dimensions include the wall faces used to lay out the plan.
        TestTrue(FString::Printf(TEXT("%s measures %.1f cm against %.1f cm nominal"), Label, Span, Nominal),
                 bNear && bFar && FMath::IsNearlyEqual(Span, Nominal, 28.0));
    };

    CheckSpan({225, -265, 230}, FVector::RightVector, 358, TEXT("Dining room width"));
    CheckSpan({170, 280, 230}, FVector::RightVector, 358, TEXT("Study width"));
    CheckSpan({1435, -250, 230}, FVector::RightVector, 435, TEXT("Breakfast room width"));
    CheckSpan({2260, -330, 230}, FVector::RightVector, 596, TEXT("Garage bay width between storage and the exterior"));
    CheckSpan({1220, -390, 570}, FVector::ForwardVector, 584, TEXT("Primary bedroom depth"));

    House->ToggleDoor(TEXT("garage.entry.door"), {1810, -479, 88});
    House->UpdateDoors(2.f);
    TestTrue(TEXT("Garage entry door completes its swing before floor probes"), House->DoorOpen(TEXT("garage.entry.door")));
    for (double Offset : {-2., 0., 2.})
    {
        CheckSurface({432 + Offset, 0, 0}, TEXT("Foyer opens onto the downstairs circulation"));
        CheckSurface({1122 + Offset, -185, 0}, TEXT("Kitchen floor meets the breakfast floor"));
        CheckSurface({1554 + Offset, -402, 0}, TEXT("Breakfast floor meets the rear entry"));
        CheckSurface({1860 + Offset, -479, 0}, TEXT("Rear entry meets the garage floor"));
    }
    CheckSurface({1345, 215, 0}, TEXT("The exterior deck has a walking surface"));
    CheckSurface({1678, -573, 0}, TEXT("The laundry is supported off the rear entry"));
    CheckSurface({2200, -572, 0}, TEXT("The rear garage bay has a walking surface"));
    CheckSurface({365, -5, 342}, TEXT("Front upstairs hall has a walking surface"));
    CheckSurface({365, -135, 342}, TEXT("Landing extends to the writing desk"));
    for (const TCHAR *Id : {TEXT("upstairs.child.bed"), TEXT("upstairs.third.bed"), TEXT("upstairs.media.bed"),
                            TEXT("upstairs.child.door"), TEXT("upstairs.third.door"), TEXT("house.service.stairs")})
        TestFalse(FString::Printf(TEXT("Removed from the floor plan: %s"), Id), House->Props.Contains(Id));
    CheckSurface({800, 0, 342}, TEXT("Gallery overlooks the family room from a supported edge"));
    CheckSurface({1280, -70, 342}, TEXT("The primary bedroom is supported"));
    CheckSurface({1000, -590, 342}, TEXT("The extended headboard wall has a continuous floor"));
    CheckSpan({1222, -270, 570}, FVector::RightVector, 724, TEXT("Primary bedroom length"));
    CheckSurface({1378, 175, 342}, TEXT("The primary balcony has a walking surface"));

    const auto CheckAisle = [this, World](const FVector &Start, const FVector &End, const TCHAR *Label)
    {
        FHitResult Hit;
        TestFalse(Label, World->SweepSingleByProfile(Hit, Start, End, FQuat::Identity, TEXT("Pawn"),
                                                     FCollisionShape::MakeCapsule(28, 88)));
    };
    CheckAisle({1045, -85, 432}, {1045, -500, 432}, TEXT("Left bedside aisle is walkable"));
    CheckAisle({1400, -85, 432}, {1400, -500, 432}, TEXT("Right bedside aisle is walkable"));
    CheckAisle({1045, -282, 432}, {1448, -282, 432}, TEXT("The foot of the bed clears the rear passage"));
    House->ToggleDoor(TEXT("upstairs.balcony.door"), {1378, -30, 430});
    House->UpdateDoors(2.f);
    TestTrue(TEXT("The balcony door swings clear of the wardrobe"), House->DoorOpen(TEXT("upstairs.balcony.door")));
    CheckAisle({1378, -100, 432}, {1378, 175, 432}, TEXT("The wardrobe leaves the balcony accessible"));
    CheckSurface({1590, -282, 342}, TEXT("Primary rear passage connects to the media wing"));
    CheckSurface({2170, -500, 342}, TEXT("The media room floor sits over the garage"));
    CheckSurface({1950, -704, 342}, TEXT("A bathroom adjoins the media wing"));

    for (const FVector &At : {FVector(700, 195, 0), FVector(935, 235, 0), FVector(1060, 355, 0)})
    {
        FHitResult Hit;
        TestFalse(FString::Printf(TEXT("Family room is open through the upper deck at %s"), *At.ToString()),
                  World->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 367), At + FVector(0, 0, 315), ECC_Visibility));
        CheckSurface(At, TEXT("The family room still has a ground floor below the void"));
    }

    const auto CheckStairs = [&](const FVector &Start, const FVector &End, const TCHAR *Label)
    {
        for (double Fraction : {.2, .5, .8})
            CheckSurface(FMath::Lerp(Start, End, Fraction), Label);
    };
    CheckSurface({493, 8, 0}, TEXT("Main stair entrance has a floor"));
    CheckStairs({493, 32, 0}, {493, 323, 171}, TEXT("Main stairs climb to the half landing"));
    CheckSurface({550, 379, 171}, TEXT("Main stair runs share a half landing"));
    CheckStairs({603, 323, 171}, {603, 32, 342}, TEXT("Main stairs return toward the upper gallery"));
    CheckSurface({603, 5, 342}, TEXT("Main stairs meet the upper gallery"));
    CheckSurface({1700, -200, 342}, TEXT("Rear hall covers the old stair opening"));
    CheckSurface({1808, -400, 342}, TEXT("Rear hall covers the old return flight"));
    CheckAisle({1730, -150, 432}, {1730, -500, 432}, TEXT("Rear hall has no stray guards"));
    CheckAisle({1230, -310, 90}, {1770, -310, 90}, TEXT("Breakfast seating leaves a path to the rear entry"));

    House->ToggleDoor(TEXT("upstairs.master.rear.door"), {1590, -282, 432});
    House->UpdateDoors(2.f);
    TestTrue(TEXT("Primary rear door completes its swing before the gallery sweep"),
             House->DoorOpen(TEXT("upstairs.master.rear.door")));
    FHitResult RearObstruction;
    TestFalse(TEXT("Open primary rear door leaves the gallery clear for the player capsule"),
              World->SweepSingleByProfile(RearObstruction, {1590, -282, 432.15}, {1590, -500, 432.15},
                                          FQuat::Identity, TEXT("Pawn"), FCollisionShape::MakeCapsule(28, 88)));

    auto *Door = House->Props.FindChecked(TEXT("upstairs.master.door")).Get();
    const FTransform Baseline = Door->GetActorTransform();
    House->ToggleDoor(TEXT("upstairs.master.door"), {850, -63, 430});
    House->UpdateDoors(2.f);
    TestTrue(TEXT("Primary door is open before reset"), House->DoorOpen(TEXT("upstairs.master.door")));
    House->Reset();
    TestTrue(TEXT("Hunt reset returns the primary door to the new plan's authored transform"),
             Door->GetActorTransform().Equals(Baseline));
    CheckSurface({603, 5, 342}, TEXT("Main stair remains connected after reset"));
    // A 120 cm wide sweep reserves 32 cm on each side of the 56 cm player, including at the turns.
    const FVector Loop[] = {{780, -60, 90}, {733, -78, 90}, {714, -126, 90}, {714, -244, 90},
                            {733, -292, 90}, {780, -310, 90}, {1000, -310, 90}, {1047, -292, 90},
                            {1066, -244, 90}, {1066, -126, 90}, {1047, -78, 90}, {1000, -60, 90}};
    for (int Day : {1, 2, 5})
    {
        House->Reset();
        House->DressDay(Day, Day == 5);
        CheckLight(1);
        for (int I = 0; I < UE_ARRAY_COUNT(Loop); ++I)
        {
            FHitResult Hit;
            const FVector End = Loop[(I + 1) % UE_ARRAY_COUNT(Loop)];
            if (World->SweepSingleByProfile(Hit, Loop[I], End, FQuat::Identity, TEXT("Pawn"),
                                            FCollisionShape::MakeCapsule(60, 88)))
                AddError(FString::Printf(TEXT("Day %d kitchen aisle blocked between %s and %s by %s"), Day,
                                         *Loop[I].ToString(), *End.ToString(), *GetNameSafe(Hit.GetActor())));
        }
    }
    House->SetSleepScene(true, false, 0);
    CheckLight(0);
    return !HasAnyErrors();
}
#endif
