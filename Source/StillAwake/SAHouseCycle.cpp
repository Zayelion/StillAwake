#include "SAHouse.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr float InspectionReach = 320.f;
constexpr float InspectionMargin = 9.f;
constexpr float ClosetFadeDuration = .8f;
constexpr float ClosetMaxAngle = 45.f;
const FName PresenceOpacityParameter(TEXT("PresenceOpacity"));
}

ASAProp *ASAHouse::FindInspectionBacking(const FString &Target) const
{
    // A screen, switch or support still gives a visible reference when an effect is absent.
    constexpr const TCHAR *Anchors[][2] = {{TEXT("foyer.raincoat"), TEXT("foyer.hooks")},
                                          {TEXT("living.static"), TEXT("living.tv")},
                                          {TEXT("living.cat"), TEXT("living.sofa")},
                                          {TEXT("kitchen.water"), TEXT("kitchen.island")},
                                          {TEXT("kitchen.dishes"), TEXT("kitchen.island")},
                                          {TEXT("story.copy"), TEXT("kitchen.island")},
                                          {TEXT("story.list"), TEXT("upstairs.master.readingStand")},
                                          {TEXT("story.journal"), TEXT("upstairs.master.nightstand")},
                                          {TEXT("upstairs.master.photo"), TEXT("upstairs.master.nightstand")},
                                          {TEXT("kitchen.magnets"), TEXT("kitchen.fridgeDoor")}};
    for (const auto &Anchor : Anchors)
        if (Target == Anchor[0])
            return Props.FindRef(Anchor[1]).Get();
    return Props.FindRef(Target).Get();
}

FString ASAHouse::FindInspectable(const FVector &Start, const FVector &Direction, const TSet<FString> &Targets,
                                  const AActor *Ignore, FVector *StickerPoint) const
{
    const FVector Aim = Direction.GetSafeNormal();
    const FVector End = Start + Aim * InspectionReach;
    FCollisionQueryParams Query;
    if (Ignore)
        Query.AddIgnoredActor(Ignore);

    FString Best;
    FVector BestPoint = FVector::ZeroVector;
    double BestCost = InspectionReach + 1;
    FHitResult Direct;
    if (GetWorld()->LineTraceSingleByChannel(Direct, Start, End, ECC_Visibility, Query))
        if (const auto *Actor = Direct.GetActor())
            for (const FName Tag : Actor->Tags)
            {
                const FString Id = Tag.ToString();
                if (!Targets.Contains(Id))
                    continue;
                Best = Id;
                BestPoint = Direct.ImpactPoint;
                BestCost = Direct.Distance;
                break;
            }

    for (const FString &Id : Targets)
    {
        const ASAProp *Prop = Props.FindRef(Id).Get();
        if (!Prop || Id == Best)
            continue;
        const ASAProp *Backing = FindInspectionBacking(Id);
        if (Prop->IsHidden() && !Prop->bBaselineVisible && (!Backing || Backing == Prop || Backing->IsHidden()))
            continue;

        const FBox Bounds = Prop->GetComponentsBoundingBox(true);
        FVector Near, Normal;
        float HitTime;
        if (!Bounds.IsValid || !FMath::LineExtentBoxIntersection(Bounds, Start, End, FVector(InspectionMargin),
                                                                 Near, Normal, HitTime))
            continue;

        FVector Point = Bounds.GetClosestPointTo(Near);
        const double Distance = FVector::DotProduct(Point - Start, Aim);
        const double Miss = FVector::Dist(Point, Start + Aim * Distance);
        const double Cost = Distance + 3 * Miss;
        if (Cost > BestCost || (Cost == BestCost && !Best.IsEmpty() && Id.Compare(Best) >= 0) ||
            Distance < 0 || Distance > InspectionReach)
            continue;

        FHitResult Obstruction;
        const FVector ThroughPoint = Point + (Point - Start).GetSafeNormal() * 3;
        if (GetWorld()->LineTraceSingleByChannel(Obstruction, Start, ThroughPoint, ECC_Visibility, Query))
        {
            if (Obstruction.GetActor() != Prop && Obstruction.GetActor() != Backing)
                continue;
            Point = Obstruction.ImpactPoint;
        }
        Best = Id;
        BestCost = Cost;
        BestPoint = Point;
    }

    if (StickerPoint && !Best.IsEmpty())
        *StickerPoint = BestPoint;
    return Best;
}

ASAProp *ASAHouse::AddSticker(const FString &Target, const FVector &Position, const FVector &ViewLocation)
{
    auto *Prop = Props.FindRef(Target).Get();
    if (!Prop)
        return nullptr;
    FVector AttachmentPoint = Position;
    bool bFlat = false;
    if (Prop->IsHidden())
    {
        const FVector MissingItemLocation = Prop->GetActorLocation();
        Prop = FindInspectionBacking(Target);
        if (Prop && (Target == TEXT("kitchen.dishes") || Target == TEXT("upstairs.master.photo")))
        {
            const double SurfaceHeight = Target == TEXT("kitchen.dishes") ? 81.5 : 68.5;
            AttachmentPoint = {MissingItemLocation.X, MissingItemLocation.Y, Prop->GetActorLocation().Z + SurfaceHeight};
            bFlat = true;
        }
    }
    if (!Prop)
        return nullptr;

    const FVector Normal = bFlat ? FVector::UpVector : (ViewLocation - AttachmentPoint).GetSafeNormal();
    const FVector Up = (AttachmentPoint - ViewLocation).GetSafeNormal2D();
    const FRotator Rotation = bFlat ? FRotationMatrix::MakeFromXZ(Normal, Up).Rotator() : Normal.Rotation();
    auto *Sticker = GetWorld()->SpawnActor<ASAProp>(AttachmentPoint + (bFlat ? 0.3f : 3.f) * Normal, Rotation);
    Sticker->AttachToActor(Prop, FAttachmentTransformRules::KeepWorldTransform);
    Sticker->Tags.Add(TEXT("FixItSticker"));
    Box(Sticker, FVector::ZeroVector, {0.35f, 16.f, 7.f}, TEXT("stickerPaper"), false)->SetCastShadow(false);
    Label(Sticker, TEXT("FIX IT"), {.23f, 0, 0}, 4.2f)->SetTextRenderColor(FColor(31, 25, 19));
    Stickers.Add(Sticker);
    return Sticker;
}

void ASAHouse::ClearStickers()
{
    for (const auto &Sticker : Stickers)
        if (IsValid(Sticker.Get()))
            Sticker->Destroy();
    Stickers.Reset();
}

FVector ASAHouse::BedInteractionLocation() const
{
    return Props.FindChecked(TEXT("upstairs.master.bed"))->GetActorTransform().TransformPosition({3, 106, 68});
}

FVector ASAHouse::BedViewLocation() const
{
    return Props.FindChecked(TEXT("upstairs.master.bed"))->GetActorTransform().TransformPosition({-86, -59, 87});
}

FRotator ASAHouse::BedViewRotation()
{
    return {-2, 79, 0};
}

void ASAHouse::BuildClosetMonster(ASAProp *Wardrobe)
{
    ClosetPresence = Group(TEXT("upstairs.master.wardrobe.presence"), Wardrobe->GetActorLocation());
    ClosetPresence->AttachToActor(Wardrobe, FAttachmentTransformRules::KeepWorldTransform);
    auto *FadeParent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/M_ClosetPresence.M_ClosetPresence"));
    if (FadeParent)
    {
        ClosetPresenceMaterial = UMaterialInstanceDynamic::Create(FadeParent, ClosetPresence);
        ClosetPresenceMaterial->SetScalarParameterValue(PresenceOpacityParameter, 0.f);
    }
    ClosetBoneMaterial = UMaterialInstanceDynamic::Create(Surface, ClosetPresence);
    ClosetBoneMaterial->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.67f, .52f, .36f));
    ClosetBoneMaterial->SetScalarParameterValue(TEXT("SurfaceDetail"), .25f);
    auto AddJoint = [&](FName Name, FVector Position, USceneComponent *Parent = nullptr)
    {
        auto *Pivot = NewObject<USceneComponent>(ClosetPresence, Name);
        ClosetPresence->AddInstanceComponent(Pivot);
        Pivot->SetupAttachment(Parent ? Parent : ClosetPresence->GetRootComponent());
        Pivot->SetRelativeLocation(Position);
        Pivot->RegisterComponent();
        return Pivot;
    };
    USceneComponent *Joint = nullptr;
    auto AddBodyPart = [&](const FVector &Position, const FVector &Size, bool bTaper = false)
    {
        auto *Part = Shape(ClosetPresence, bTaper ? Cone : Sphere, Position, Size, TEXT("black"), false);
        if (Joint)
            Part->AttachToComponent(Joint, FAttachmentTransformRules::KeepRelativeTransform);
        if (ClosetPresenceMaterial)
            Part->SetMaterial(0, ClosetPresenceMaterial);
        Part->SetLightingChannels(false, false, false);
        Part->SetCastShadow(false);
        return Part;
    };
    auto AddLimb = [&](FVector Start, FVector End, float Width, bool bTaper = false)
    {
        const FVector Axis = End - Start;
        auto *Part = AddBodyPart((Start + End) * .5, {Width, Width, Axis.Size() + Width * .8}, bTaper);
        Part->SetRelativeRotation(FRotationMatrix::MakeFromZ(Axis).Rotator());
        return Part;
    };

    // The tall, one-eyed figure from PeripheralHorrors folds under the wardrobe roof.
    AddBodyPart({6, 5, 125}, {26, 20, 69})->SetRelativeRotation({-9, 0, 0});
    AddBodyPart({3, 4, 92}, {19, 15, 41});
    AddLimb({15, 5, 143}, {8, 4, 166}, 14);
    AddLimb({8, 4, 166}, {-9, -4, 152}, 11);
    AddLimb({14, 6, 154}, {25, 3, 129}, 6, true);
    AddLimb({12, 5, 146}, {19, 8, 106}, 7, true);

    for (float Side : {-1.f, 1.f})
    {
        const FVector Knee(3 + Side * 11, -6, 57 + Side * 4);
        AddLimb({3 + Side * 5, 4, 88}, Knee, 10);
        AddLimb(Knee, {Side * 12, 4, 14}, 6);
        AddBodyPart({Side * 12, -2, 13}, {8, 19, 7});
    }
    AddLimb({14, 4, 145}, {22, 1, 112}, 8);
    AddLimb({22, 1, 112}, {20, -11, 66}, 5);
    AddBodyPart({20, -11, 66}, {7, 5, 10});
    for (int Finger = -1; Finger <= 1; ++Finger)
    {
        const FVector Tip(20 + 4 * Finger, -14, 47 + FMath::Abs(Finger) * 4);
        AddLimb({20. + 2 * Finger, -11, 64}, Tip, 1.6f);
        AddLimb(Tip, Tip + FVector(-3, 2, -5), 1.5f, true);
    }

    // The other forearm folds back up, with the knuckles just behind the jamb.
    AddLimb({0, 4, 145}, {-20, 1, 74}, 7);
    AddLimb({-20, 1, 74}, {-15, -12, 104}, 5);
    ClosetHand = AddJoint(TEXT("ClosetHand"), {-15, -12, 104});
    Joint = ClosetHand;
    AddBodyPart({0, 0, 0}, {9, 5, 13});
    for (int I = 0; I < 4; ++I)
    {
        const double Z = 6. - I * 3.5;
        const FVector Knuckle(-9. + FMath::Abs(1 - I), -2, Z + 3);
        const FVector Tip(-13., -4, Z);
        AddLimb({-1, 0, Z * .65}, Knuckle, 2.2f);
        AddLimb(Knuckle, Tip, 1.9f)->SetMaterial(0, ClosetBoneMaterial);
        AddLimb(Tip, Tip + FVector(.5, -.5, -3), 1.5f, true)->SetMaterial(0, ClosetBoneMaterial);
    }

    ClosetHead = AddJoint(TEXT("ClosetHead"), {-17, 5, 149});
    Joint = ClosetHead;
    AddBodyPart({0, 0, 0}, {23, 17, 31});
    for (int I = 0; I < 6; ++I)
        AddLimb({-7. + I * 3, -2, 1}, {-8. + I * 3, -4, -15. - (I % 3) * 4}, 3.2f, true);
    AddLimb({-6, 0, 8}, {-11, 0, -4}, 4, true);
    AddLimb({4, 0, 10}, {15, 1, 4}, 4, true);
    ClosetEye = AddBodyPart({-3, -8, 4}, {6, 2, 4});
    ClosetEye->SetMaterial(0, Materials.FindChecked(TEXT("lampGlass")));
    AddBodyPart({-3.4, -9, 3.6}, {1.8, 1, 2.1});

    ClosetJaw = AddJoint(TEXT("ClosetJaw"), {0, 0, -10}, ClosetHead);
    Joint = ClosetJaw;
    AddBodyPart({0, -2, 2}, {14, 12, 11});
    for (int I = -5; I <= 5; ++I)
    {
        const double X = I * 1.45;
        const double Arch = .035 * X * X;
        const double Length = FMath::Abs(I) == 4 ? 6.7 : 2.4 + FMath::Abs(I % 3) * .9;
        Joint = ClosetHead;
        AddLimb({X - 1, -8.5, -3 - Arch}, {X * .83 - 1, -9, -3 - Arch - Length}, 1.3f, true)
            ->SetMaterial(0, ClosetBoneMaterial);
        Joint = ClosetJaw;
        AddLimb({X * .85 - 1, -8, Arch}, {X * .7 - .5, -8.6, Arch + Length * .75}, 1.1f, true)
            ->SetMaterial(0, ClosetBoneMaterial);
    }
    ClosetPresence->Visible(false);
}

void ASAHouse::BuildSleepScene()
{
    BuildNightProps();
    const FVector ClosetPosition(1259, 55, 342);
    auto *Wardrobe = Group(TEXT("upstairs.master.wardrobe"), ClosetPosition);
    AddFurnishing(Wardrobe, TEXT("Bedroom/SM_Armoire"));
    auto *Lining = Box(Wardrobe, {0, 17.5f, 91}, {61, .6f, 170}, TEXT("slate"), false);
    Lining->SetLightingChannels(true, true, false);

    ClosetLeaf = Group(TEXT("upstairs.master.wardrobe.leaf"), ClosetPosition + FVector(32, -22, 0));
    ClosetLeaf->AttachToActor(Wardrobe, FAttachmentTransformRules::KeepWorldTransform);
    AddFurnishing(ClosetLeaf, TEXT("Bedroom/SM_ArmoireDoor"));
    BuildClosetMonster(Wardrobe);
    Wardrobe->SetActorScale3D(FVector(1.15));

    auto AddLight = [this](const TCHAR *Id, const FVector &Position, const FLinearColor &Color, float Radius)
    {
        auto *Fixture = Group(Id, Position);
        auto *Light = NewObject<UPointLightComponent>(Fixture);
        Fixture->AddInstanceComponent(Light);
        Light->SetupAttachment(Fixture->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetLightColor(Color);
        Light->SetAttenuationRadius(Radius);
        Light->SetSourceRadius(6);
        Light->SetVisibility(false);
        Light->RegisterComponent();
        return Light;
    };
    const FLinearColor Tungsten(1, .66f, .36f);
    const FVector Bulb(0, 0, 40);
    const FVector Bedside = Props.FindChecked(TEXT("upstairs.master.lamp"))->GetActorLocation();
    const FVector Reading = Props.FindChecked(TEXT("upstairs.master.readingLamp"))->GetActorLocation();
    BedsideLight = AddLight(TEXT("sleep.bedsideLight"), Bedside + Bulb, Tungsten, 730);
    ReadingLight = AddLight(TEXT("upstairs.master.readingLight"), Reading + Bulb, Tungsten, 260);
    ReadingLight->SetCastShadows(false);
    WindowLight = AddLight(TEXT("upstairs.master.windowLight"), {1415, -472, 514}, {.42f, .64f, 1}, 305);
    WindowLight->SetCastShadows(false);
    WindowLight->SetVisibility(true);
    SleepFill = AddLight(TEXT("sleep.fill"), {1240, -164, 484}, {.42f, .62f, 1}, 470);
    SleepFill->SetVisibility(true);
    SleepFill->SetCastShadows(false);
    ReadingLight->SetVisibility(true);
    ReadingShade->SetScalarParameterValue(TEXT("Glow"), .85f);
    // Only the lining catches this light, keeping the silhouette readable through the crack.
    const FVector Interior = Wardrobe->GetActorTransform().TransformPosition({-7, -19, 128});
    ClosetBacklight = AddLight(TEXT("sleep.closet"), Interior, {.36f, .58f, 1}, 104);
    ClosetBacklight->SetLightingChannels(false, true, false);
    ClosetBacklight->SetCastShadows(false);
    ClosetBacklight->SetSpecularScale(0);
    ApplySleepBrightness();
}

void ASAHouse::ApplySleepBrightness()
{
    if (!BedsideLight || !SleepFill)
        return;
    ReadingLight->SetIntensity(17.f * BrightnessScale);
    BedsideLight->SetIntensity((bReducedSleepLighting ? 60.f : 95.f) * BrightnessScale);
    WindowLight->SetIntensity(8.f * BrightnessScale);
    SleepFill->SetIntensity((bReducedSleepLighting ? 42.f : 32.f) * BrightnessScale);
    ClosetBacklight->SetIntensity(.95f * BrightnessScale);
}

void ASAHouse::SetSleepScene(bool bActive, bool bLampOn, float ClosetProgress, bool bReducedIntensity, float DeltaSeconds)
{
    if (!ClosetLeaf)
        return;

    const bool bLampLit = bActive && bLampOn;
    if (bSleepSceneActive != bActive || bBedsideLampOn != bLampLit || bReducedSleepLighting != bReducedIntensity)
    {
        if (bActive && !bSleepSceneActive)
        {
            SetDaylight(false);
            Doors.FindChecked(TEXT("upstairs.master.door")) = {};
            Props.FindChecked(TEXT("upstairs.master.door"))->Reset();
        }
        bSleepSceneActive = bActive;
        bBedsideLampOn = bLampLit;
        bReducedSleepLighting = bReducedIntensity;
        BedroomCeilingLight->SetVisibility(!bActive);
        BedsideLight->SetVisibility(bLampLit);
        SleepFill->SetLightColor(bLampLit ? FLinearColor(1.f, .77f, .54f) : FLinearColor(.42f, .62f, 1.f));
        ClosetBacklight->SetVisibility(bActive && !bLampLit);
        ReadingLight->SetVisibility(!bActive);
        ReadingShade->SetScalarParameterValue(TEXT("Glow"), bActive ? 0.f : .85f);
        BedsideShade->SetScalarParameterValue(TEXT("Glow"), bLampLit ? 1.35f : 0.f);
        ApplySleepBrightness();
    }

    const float Progress = bActive ? FMath::Clamp(ClosetProgress, 0.f, 1.f) : 0.f;
    const float Angle = StoryNight >= 4 ? 85.f : ClosetMaxAngle;
    ClosetLeaf->SetActorRelativeRotation(FRotator(0, Angle * FMath::SmoothStep(0.f, 1.f, Progress), 0));
    if (StoryNight == 3)
    {
        const bool Reflection = !bLampLit && Progress > .22f && Progress < .57f;
        Props.FindChecked(TEXT("story.reflection"))->Visible(Reflection);
    }
    if (StoryNight >= 4)
    {
        const double Distance = StoryNight == 4 ? 13 : StoryNight == 5 ? 63 : StoryNight == 6 ? 132 : 205;
        const float Emerge = FMath::SmoothStep(.43f, .84f, Progress);
        ClosetPresence->SetActorRelativeLocation({-7. * Emerge, -Distance * Emerge, 0});
    }
    // Keep the eye in the narrow gap, then rush the door just before the warning.
    const float Reach = bReducedIntensity ? 0.f : FMath::SmoothStep(.26f, .67f, Progress);
    const float Lunge = bReducedIntensity ? 0.f : FMath::SmoothStep(ClosetLungeStart, ClosetLungeStart + .022f, Progress);
    const float Gape = bReducedIntensity ? 0.f : FMath::SmoothStep(.69f, .81f, Progress);
    ClosetHand->SetRelativeRotation(FRotator(-34.f * (1.f - Reach), 0, 0));
    ClosetHead->SetRelativeLocationAndRotation({-17. + 5 * Lunge, 5. - 15 * Lunge, 149. - 17 * Lunge},
                                               FRotator(-26.f * Lunge, 0, 0));
    ClosetJaw->SetRelativeLocation({0, 0, -10. - 11 * Gape});

    const bool Reflected = StoryNight == 3 && Progress < .57f;
    const float TargetOpacity = bLampLit || Reflected ? 0.f : StoryNight == 1 ? .55f : 1.f;
    const float Opacity = Progress > 0.f ? FMath::FInterpConstantTo(ClosetOpacity, TargetOpacity,
                                                                    FMath::Max(0.f, DeltaSeconds), 1.f / ClosetFadeDuration)
                                         : 0.f;
    if (Opacity != ClosetOpacity)
    {
        ClosetOpacity = Opacity;
        if (ClosetPresenceMaterial)
            ClosetPresenceMaterial->SetScalarParameterValue(PresenceOpacityParameter, ClosetOpacity);
    }
    ClosetEye->SetRelativeScale3D(FVector(.06 + .012 * Lunge, .02, (.04 + .04 * Lunge) * ClosetOpacity));
    ClosetBoneMaterial->SetScalarParameterValue(TEXT("Emission"),
        .21f * FMath::SmoothStep(.52f, .76f, Progress) * ClosetOpacity * ClosetOpacity);
    const bool bShowPresence = ClosetOpacity > 0.f;
    if (ClosetPresence->IsHidden() == bShowPresence)
        ClosetPresence->SetActorHiddenInGame(!bShowPresence);
}
