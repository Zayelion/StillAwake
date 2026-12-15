#include "SAHouse.h"
#include "SAGameMode.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSAHouseCycleTest, "StillAwake.Content.HuntAndSleepScene",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSAHouseCycleTest::RunTest(const FString &Parameters)
{
    UWorld *World = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestNotNull(TEXT("Test world created"), World))
        return false;
    ON_SCOPE_EXIT { World->DestroyWorld(false); };

    auto *House = World->SpawnActor<ASAHouse>();
    House->Build();

    auto *Game = World->SpawnActor<ASAGameMode>();
    Game->House = House;
    FString LoadError;
    if (!TestTrue(TEXT("Load the house's authored anomalies"), Game->Content.Load(LoadError)))
        return false;

    const FString PortraitId = TEXT("foyer.whitecat");
    const auto *Portrait = House->Props.FindChecked(PortraitId)->FindComponentByClass<UStaticMeshComponent>();
    auto *Original = Portrait->GetMaterial(0);
    const FVector HallView(225, 36, 154);
    TestEqual(TEXT("The white cat can be marked from the hall"),
              House->FindInspectable(HallView, Portrait->GetComponentLocation() - HallView,
                                     {PortraitId, TEXT("foyer.blackcat"), TEXT("foyer.clock")}, nullptr), PortraitId);
    const int32 CatIndex = Game->Content.Anomalies.IndexOfByPredicate(
        [&](const FSAAnomaly &Anomaly) { return Anomaly.Target == PortraitId; });
    if (!TestTrue(TEXT("The portrait has a recolor anomaly"), CatIndex != INDEX_NONE))
        return false;
    Game->ApplyAnomaly(CatIndex);
    FLinearColor Tint;
    TestTrue(TEXT("The changed painting selects the dark cat"),
             Portrait->GetMaterial(0)->GetVectorParameterValue(FName(TEXT("Tint")), Tint) && Tint.R < .02f);
    House->Reset();
    TestTrue(TEXT("Reset restores the original portrait"), Portrait->GetMaterial(0) == Original);

    const FString Dishes = TEXT("kitchen.dishes");
    auto *Stack = House->Props.FindChecked(Dishes).Get();
    const FVector SinkView(900, -85, 165);
    const FVector SinkAim = Stack->GetActorLocation() - SinkView;
    TestEqual(TEXT("The dishes are visible over the island rim"),
              House->FindInspectable(SinkView, SinkAim, {Dishes, TEXT("kitchen.water")}, nullptr), Dishes);
    Stack->Visible(false);
    TestEqual(TEXT("The empty basin can be marked from the same spot"),
              House->FindInspectable(SinkView, SinkAim, {Dishes, TEXT("kitchen.water")}, nullptr), Dishes);
    House->Reset();

    const FString DrawingId = TEXT("upstairs.child.drawing");
    const int32 DrawingIndex = Game->Content.Anomalies.IndexOfByPredicate(
        [&](const FSAAnomaly &Anomaly) { return Anomaly.Target == DrawingId; });
    if (!TestTrue(TEXT("The drawing has a relocation anomaly"), DrawingIndex != INDEX_NONE))
        return false;
    auto *Drawing = House->Props.FindChecked(DrawingId).Get();
    const FVector DeskWall = Drawing->GetActorLocation();
    const FVector DeskView(385, -127, 505);
    const FString DollId = TEXT("upstairs.child.doll");
    const FString DeskId = TEXT("upstairs.child.desk");
    const TSet<FString> LandingTargets{DollId, DeskId, DrawingId};
    const FVector Doll = House->Props.FindChecked(DollId)->GetComponentsBoundingBox(true).GetCenter();
    TestEqual(TEXT("Aiming at the doll selects it above the desk"),
              House->FindInspectable(DeskView, Doll - DeskView, LandingTargets, nullptr), DollId);
    TestEqual(TEXT("The desk remains independently inspectable"),
              House->FindInspectable(DeskView, FVector(355, -200, 400) - DeskView, LandingTargets, nullptr), DeskId);
    TestEqual(TEXT("The drawing can be marked beside the landing desk"),
              House->FindInspectable(DeskView, DeskWall - DeskView, LandingTargets, nullptr), DrawingId);
    Game->ApplyAnomaly(DrawingIndex);
    const FVector KitchenWall = Drawing->GetActorLocation();
    TestTrue(TEXT("The missing drawing reappears on the kitchen face of the powder room wall"),
             KitchenWall.Equals(FVector(648, -195, 157), .1));
    const FVector KitchenView(720, -170, 162);
    TestEqual(TEXT("The kitchen drawing can be marked from the aisle"),
              House->FindInspectable(KitchenView, KitchenWall - KitchenView, {DrawingId}, nullptr), DrawingId);
    House->Reset();
    TestTrue(TEXT("A new hunt puts the drawing back beside the landing desk"),
             Drawing->GetActorLocation().Equals(DeskWall));

    const FString Screen = TEXT("living.static");
    const TSet<FString> ScreenTargets{Screen};
    auto *TV = House->Props.FindChecked(TEXT("living.tv")).Get();
    const FVector Facing = TV->GetActorForwardVector();
    const FVector View = TV->GetActorLocation() + Facing * 225;
    const FVector Aim = -Facing;
    FVector StickerPoint;
    TestEqual(TEXT("The normal TV screen is a valid judgment target"),
              House->FindInspectable(View, Aim, ScreenTargets, nullptr, &StickerPoint), Screen);
    TestTrue(TEXT("The family room wall blocks judgment of the screen from the deck"),
             House->FindInspectable(TV->GetActorLocation() + Aim * 100, -Aim, ScreenTargets, nullptr).IsEmpty());
    const FVector DistantView = View - Aim * 140;
    FHitResult DistantHit;
    World->LineTraceSingleByChannel(DistantHit, DistantView, DistantView + Aim * 430, ECC_Visibility);
    TestTrue(TEXT("The unobstructed screen remains out of reach beyond the world-space inspection distance"),
             DistantHit.GetActor() == TV && House->FindInspectable(DistantView, Aim, ScreenTargets, nullptr).IsEmpty());

    House->AddSticker(Screen, StickerPoint, View);
    ASAProp *Sticker = nullptr;
    for (TActorIterator<ASAProp> It(World); It; ++It)
        if (It->ActorHasTag(TEXT("FixItSticker")))
        {
            Sticker = *It;
            break;
        }
    if (TestNotNull(TEXT("Marking the normal screen creates a world sticker"), Sticker))
    {
        TestTrue(TEXT("Sticker is attached to the visible TV housing"), Sticker->GetAttachParentActor() == TV);
        const FVector InitialPosition = Sticker->GetActorLocation();
        const FVector Offset(20, 0, 0);
        TV->AddActorWorldOffset(Offset);
        TestTrue(TEXT("Sticker follows its parent"), Sticker->GetActorLocation().Equals(InitialPosition + Offset));
    }
    House->Reset();
    for (TActorIterator<ASAProp> It(World); It; ++It)
        TestFalse(TEXT("Hunt reset clears the judgment sticker"), It->ActorHasTag(TEXT("FixItSticker")));

    auto *Static = House->Props.FindChecked(Screen).Get();
    Static->Visible(true);
    TestEqual(TEXT("The active static uses the same judgment target"),
              House->FindInspectable(View, Aim, ScreenTargets, nullptr), Screen);
    auto *Signal = Static->FindComponentByClass<UStaticMeshComponent>()->GetMaterial(0);
    float FirstSample = 0, NextSample = 0;
    TestTrue(TEXT("The TV material exposes an interference sequence"),
             Signal->GetScalarParameterValue(FName(TEXT("Sequence")), FirstSample));
    House->Animate(.13f);
    TestTrue(TEXT("The signal changes while the message is hidden"),
             Signal->GetScalarParameterValue(FName(TEXT("Sequence")), NextSample) &&
                 NextSample != FirstSample && !Static->Words->IsVisible());
    House->Animate(3.6f);
    TestTrue(TEXT("The message appears over the interference"), Static->Words->IsVisible());
    House->Reset();
    TestTrue(TEXT("Reset clears the TV clue"), Static->IsHidden() && !Static->Words->IsVisible());

    const FString Photo = TEXT("upstairs.master.photo");
    const FVector PhotoView(1310, -288, 507);
    const auto PhotoAim = House->Props.FindChecked(Photo)->GetActorLocation() - PhotoView;
    const TSet<FString> BedroomTargets{Photo, TEXT("upstairs.master.dresser")};
    TestEqual(TEXT("The photo is visible from the foot of the king bed"),
              House->FindInspectable(PhotoView, PhotoAim, BedroomTargets, nullptr), Photo);
    House->Props.FindChecked(Photo)->Visible(false);
    TestEqual(TEXT("The missing photo can be marked from the same approach"),
              House->FindInspectable(PhotoView, PhotoAim, BedroomTargets, nullptr), Photo);
    const FVector PhotoPosition = House->Props.FindChecked(Photo)->GetActorLocation();
    House->AddSticker(Photo, PhotoPosition, PhotoPosition + FVector(-90, 180, 83));
    auto *Nightstand = House->Props.FindChecked(TEXT("upstairs.master.nightstand")).Get();
    const FVector PhotoMark(PhotoPosition.X, PhotoPosition.Y, Nightstand->GetActorLocation().Z + 68.8);
    bool bMarkedNightstand = false;
    for (TActorIterator<ASAProp> It(World); It; ++It)
        if (It->ActorHasTag(TEXT("FixItSticker")))
            bMarkedNightstand = It->GetAttachParentActor() == Nightstand && It->GetActorLocation().Equals(PhotoMark, .2);
    TestTrue(TEXT("Missing photo leaves a sticker on the nightstand"), bMarkedNightstand);

    auto *Leaf = House->Props.FindChecked(TEXT("upstairs.master.wardrobe.leaf")).Get();
    auto *Presence = House->Props.FindChecked(TEXT("upstairs.master.wardrobe.presence")).Get();
    auto *Head = FindObject<USceneComponent>(Presence, TEXT("ClosetHead"));
    auto *Jaw = FindObject<USceneComponent>(Presence, TEXT("ClosetJaw"));
    auto *Hand = FindObject<USceneComponent>(Presence, TEXT("ClosetHand"));
    if (!TestNotNull(TEXT("Monster head pivot"), Head) || !TestNotNull(TEXT("Monster jaw pivot"), Jaw) ||
        !TestNotNull(TEXT("Monster hand pivot"), Hand))
        return false;
    UStaticMeshComponent *Eye = nullptr;
    const auto *EyeMaterial = House->Materials.FindChecked(TEXT("lampGlass")).Get();
    for (USceneComponent *Part : Head->GetAttachChildren())
        if (auto *Mesh = Cast<UStaticMeshComponent>(Part); Mesh && Mesh->GetMaterial(0) == EyeMaterial)
            Eye = Mesh;
    if (!TestNotNull(TEXT("The head has an eye"), Eye))
        return false;
    auto *Lamp = House->Props.FindChecked(TEXT("sleep.bedsideLight"))->FindComponentByClass<UPointLightComponent>();
    auto *Backlight = House->Props.FindChecked(TEXT("sleep.closet"))->FindComponentByClass<UPointLightComponent>();
    auto *Ceiling = House->Props.FindChecked(TEXT("upstairs.master.light"))->FindComponentByClass<UPointLightComponent>();
    auto *Reading = House->Props.FindChecked(TEXT("upstairs.master.readingLight"))->FindComponentByClass<UPointLightComponent>();
    auto *Window = House->Props.FindChecked(TEXT("upstairs.master.windowLight"))->FindComponentByClass<UPointLightComponent>();
    if (!TestNotNull(TEXT("Reading light"), Reading) || !TestNotNull(TEXT("Window light"), Window))
        return false;
    const float WindowBrightness = Window->Intensity;
    House->ApplyBrightness(.6f);
    TestTrue(TEXT("Window light respects brightness"), WindowBrightness > 0 &&
             FMath::IsNearlyEqual(Window->Intensity, WindowBrightness * .6f));
    House->ApplyBrightness(1.f);
    auto *Body = Presence->FindComponentByClass<UStaticMeshComponent>();
    if (!TestNotNull(TEXT("Closet presence has a body mesh"), Body))
        return false;
    auto *BodyMaterial = Body->GetMaterial(0);
    if (!TestNotNull(TEXT("Closet presence has a fade material"), BodyMaterial))
        return false;
    TestTrue(TEXT("Closet body fades with a masked material"), BodyMaterial->GetBlendMode() == BLEND_Masked);
    const auto ReadOpacity = [this, BodyMaterial]
    {
        float Opacity = -1.f;
        TestTrue(TEXT("Closet body exposes its opacity"),
                 BodyMaterial->GetScalarParameterValue(FName(TEXT("PresenceOpacity")), Opacity));
        return Opacity;
    };
    const FVector BedView = House->BedViewLocation();
    FHitResult Hit;
    World->LineTraceSingleByChannel(Hit, BedView, BedView + ASAHouse::BedViewRotation().Vector() * 680, ECC_Visibility);
    TestTrue(TEXT("Resting view can see the closet door"), Hit.GetActor() == Leaf);

    House->SetSleepScene(true, false, 0.f);
    TestTrue(TEXT("Reading light goes out but window light remains"), !Reading->IsVisible() && Window->IsVisible());
    TestFalse(TEXT("The relocated bedroom ceiling light switches off for sleep"), Ceiling->IsVisible());
    TestTrue(TEXT("Sleep starts with a closed closet"), FMath::IsNearlyZero(Leaf->GetActorRotation().Yaw));
    House->SetSleepScene(true, false, .25f, false, 2.f);
    const double EarlyYaw = Leaf->GetActorRotation().Yaw;
    const FRotator RestingHead = Head->GetRelativeRotation();
    const FRotator RestingHand = Hand->GetRelativeRotation();
    const FVector RestingPosition = Head->GetRelativeLocation();
    const double RestingJaw = Jaw->GetRelativeLocation().Z;
    House->SetSleepScene(true, false, .55f, false, 2.f);
    TestTrue(TEXT("The eye is visible through the crack before the head moves"),
             Head->GetRelativeLocation().Equals(RestingPosition) &&
             !World->LineTraceTestByChannel(BedView, Eye->GetComponentLocation(), ECC_Visibility));
    House->SetSleepScene(true, false, .75f, false, 4.f);
    TestTrue(TEXT("The head turns and the hand reaches as the gap widens"),
             !Head->GetRelativeRotation().Equals(RestingHead) && !Hand->GetRelativeRotation().Equals(RestingHand));
    const double OpenYaw = Leaf->GetActorRotation().Yaw;
    TestTrue(TEXT("The head rushes forward and the jaw opens in view of the bed"),
             Head->GetRelativeLocation().Y < RestingPosition.Y && Jaw->GetRelativeLocation().Z < RestingJaw &&
             !World->LineTraceTestByChannel(BedView, Eye->GetComponentLocation(), ECC_Visibility));
    TestTrue(TEXT("Closet opens gradually in darkness"), EarlyYaw > 0 && EarlyYaw < OpenYaw && OpenYaw < 45);
    TestFalse(TEXT("Bedside lamp starts dark"), Lamp->IsVisible());
    TestTrue(TEXT("Darkness reveals the monster"), !Presence->IsHidden() && ReadOpacity() == 1.f && Backlight->IsVisible());
    TestFalse(TEXT("Closet body does not block collisions"), Presence->GetActorEnableCollision());
    const auto CheckInside = [&]
    {
        const auto &Wardrobe = Presence->GetAttachParentActor()->GetActorTransform();
        const FBox Interior = FBox(FVector(-31, -20.5, 8), FVector(31, 17.2, 181)).TransformBy(Wardrobe);
        TestTrue(TEXT("The entire monster stays inside the wardrobe"),
                 Interior.IsInsideOrOn(Presence->GetComponentsBoundingBox(true)));
    };
    CheckInside();

    House->SetSleepScene(true, true, .75f);
    TestTrue(TEXT("Lamp turns on without snapping the monster away"),
             Lamp->IsVisible() && !Backlight->IsVisible() && !Presence->IsHidden() && ReadOpacity() == 1.f);
    TestTrue(TEXT("Lamp switch keeps existing closet progress"),
             FMath::IsNearlyEqual(Leaf->GetActorRotation().Yaw, OpenYaw));

    House->SetSleepScene(true, true, .65f, false, .18f);
    const float Partial = ReadOpacity();
    TestTrue(TEXT("Body gradually fades out while the door retreats"),
             Partial > 0.f && Partial < 1.f && !Presence->IsHidden() && Leaf->GetActorRotation().Yaw < OpenYaw);

    House->SetSleepScene(true, false, .65f);
    TestTrue(TEXT("Switching off mid-fade keeps opacity"), ReadOpacity() == Partial && !Lamp->IsVisible());
    House->SetSleepScene(true, false, .67f, false, .09f);
    TestTrue(TEXT("Darkness reverses the fade"), ReadOpacity() > Partial && ReadOpacity() < 1.f);
    House->SetSleepScene(true, false, 1.f, false, 3.f);
    TestTrue(TEXT("The closet stops at 45 degrees"), FMath::IsNearlyEqual(Leaf->GetActorRotation().Yaw, 45.));
    CheckInside();
    House->SetSleepScene(true, true, .7f, false, 1.5f);
    TestTrue(TEXT("Light clears the monster before the door shuts"), Presence->IsHidden() && ReadOpacity() == 0.f);
    House->SetSleepScene(true, true, 0.f, false, 4.f);
    TestTrue(TEXT("Keeping the lamp on closes the door"), FMath::IsNearlyZero(Leaf->GetActorRotation().Yaw));
    House->SetSleepScene(true, false, .9f, true, 5.f);
    TestTrue(TEXT("Reduced intensity reveals the monster without the sudden movement"),
             !Presence->IsHidden() && ReadOpacity() == 1.f && Head->GetRelativeRotation().Equals(RestingHead) &&
                 Hand->GetRelativeRotation().Equals(RestingHand) && Head->GetRelativeLocation().Equals(RestingPosition) &&
                 FMath::IsNearlyEqual(Jaw->GetRelativeLocation().Z, RestingJaw));
    CheckInside();
    double PreviousYaw = 0;
    for (int Step = 0; Step <= 100; ++Step)
    {
        House->SetSleepScene(true, false, Step / 100.f, false, .08f);
        const double Yaw = Leaf->GetActorRotation().Yaw;
        TestTrue(TEXT("The closet opens steadily up to 45 degrees"), Yaw >= PreviousYaw && Yaw <= 45.001);
        PreviousYaw = Yaw;
        CheckInside();
    }
    House->Reset();
    TestTrue(TEXT("The bedroom ceiling light comes back on for inspection"), Ceiling->IsVisible());
    TestTrue(TEXT("The reading lamp is restored after sleep"), Reading->IsVisible());
    TestTrue(TEXT("Hunt reset returns the bedroom to its baseline"),
             FMath::IsNearlyZero(Leaf->GetActorRotation().Yaw) && Presence->IsHidden() && !Lamp->IsVisible() &&
                 !Backlight->IsVisible() && ReadOpacity() == 0.f);
    return !HasAnyErrors();
}
#endif
