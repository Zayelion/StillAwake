#include "SAHouse.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::BuildTaskProps()
{
    auto AddItem = [&](const TCHAR *Id, const TCHAR *Asset)
    {
        auto *Item = AddFurnishing(Group(Id), Asset, {}, false);
        for (const FName Slot : Item->GetMaterialSlotNames())
            Item->SetMaterialByName(Slot, Materials.FindChecked(Slot.ToString()));
    };
    AddItem(TEXT("task.plate"), TEXT("Chores/SM_Breakfast"));
    AddItem(TEXT("task.toast"), TEXT("Chores/SM_Toast"));
    AddItem(TEXT("task.bitten"), TEXT("Chores/SM_BittenToast"));
    AddItem(TEXT("task.can"), TEXT("Chores/SM_WateringCan"));
    AddItem(TEXT("task.milk"), TEXT("Chores/SM_MilkCarton"));
    auto *Fill = Group(TEXT("task.light"));
    TaskLight = NewObject<UPointLightComponent>(Fill);
    Fill->AddInstanceComponent(TaskLight);
    TaskLight->SetupAttachment(Fill->GetRootComponent());
    TaskLight->SetMobility(EComponentMobility::Movable);
    TaskLight->SetIntensityUnits(ELightUnits::Lumens);
    TaskLight->SetSourceRadius(16);
    TaskLight->SetAttenuationRadius(145);
    TaskLight->SetCastShadows(false);
    TaskLight->RegisterComponent();
    auto *Stream = Group(TEXT("task.water"));
    for (int I = 0; I < 10; ++I)
    {
        auto *Section = Shape(Stream, Cylinder, {}, FVector(1), TEXT("stream"), false);
        Section->SetCastShadow(false);
        WaterStream.Add(Section);
    }
}

void ASAHouse::ReleaseTools()
{
    for (auto *Tool : {LeftHand.Tool, LeftHand.Part, RightHand.Tool, RightHand.Part})
        if (Tool && Tool->GetAttachParentActor() != this)
            Tool->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
    LeftHand = RightHand = {};
}

void ASAHouse::AnimateTask(const FString &Id, const FTransform &View, double T)
{
    const auto Ease = [T](double A, double B) { return FMath::SmoothStep(A, B, T); };
    const double Grip = Ease(0, .19) * (1 - Ease(.81, 1));
    const double Raise = Ease(.08, .34) * (1 - Ease(.72, .96));
    const FRotator Facing(0, View.Rotator().Yaw, 0);
    const FVector Forward = Facing.Vector();
    const FVector Right = View.GetUnitAxis(EAxis::Y);
    const FVector Up = FVector::UpVector;
    ReleaseTools();
    auto *Target = Props.FindChecked(Id).Get();
    const bool Fridge = Id == TEXT("kitchen.fridgeDoor");
    const FVector Light = Fridge ? Target->GetActorLocation() + FVector(52, -6, 150)
                                  : View.TransformPosition({8, -10, 24});
    TaskLight->GetOwner()->SetActorLocation(Light);
    TaskLight->SetIntensity((Fridge ? 5.5f : 1.8f) * BrightnessScale * Grip);
    TaskLight->GetOwner()->SetActorHiddenInGame(T >= 1);

    if (Id == TEXT("kitchen.range"))
    {
        auto *Plate = Props.FindChecked(TEXT("task.plate")).Get();
        auto *Slice = Props.FindChecked(TEXT("task.toast")).Get();
        auto *Bitten = Props.FindChecked(TEXT("task.bitten")).Get();
        const FVector Meal = View.TransformPosition({39, -6, -7 - 35 * (1 - Raise)});
        const FRotator Tilt(11, Facing.Yaw, 0);
        Plate->SetActorLocationAndRotation(Meal, Tilt);
        Plate->Visible(T < 1);
        LeftHand = {Meal + Tilt.RotateVector({-4, -11, -3.7}), Forward + Right * .42, -Up, Grip, .12};

        const double Lift = Ease(.27, .48) * (1 - Ease(.68, .83));
        const double Bite = Ease(.46, .555) * (1 - Ease(.59, .7));
        const FVector Rest = Meal + Tilt.RotateVector({0, 4.5, 1.65});
        const FVector Offered = View.TransformPosition({27, 6, 1.7});
        const FVector Mouth = View.GetLocation() + Forward * 4 - Up * 10;
        const FVector Toast = FMath::Lerp(FMath::Lerp(Rest, Offered, Lift), Mouth, Bite);
        const FRotator Rotation(11 + 29 * Lift - 38 * Bite, Facing.Yaw - 14 * Lift, -8 * Lift);
        Slice->SetActorLocationAndRotation(Toast, Rotation);
        Bitten->SetActorLocationAndRotation(Toast, Rotation);
        Slice->Visible(T < .57);
        Bitten->Visible(T >= .57 && T < 1);
        RightHand = {Toast + Rotation.RotateVector({-1, 6, -.85}), Forward - Right * .56, Right,
                     Ease(.12, .3) * (1 - Ease(.81, .98)), .76};
        LeftHand.Tool = Plate;
        if (T > .19 && T < .85)
            RightHand.Tool = T < .57 ? Slice : Bitten;
        return;
    }

    if (Id == TEXT("story.plant"))
    {
        auto *Can = Props.FindChecked(TEXT("task.can")).Get();
        auto *Water = Props.FindChecked(TEXT("task.water")).Get();
        const double Pour = Ease(.22, .4) * (1 - Ease(.66, .8));
        const FRotator Tilt(-47 * Pour, Facing.Yaw - 43, 0);
        const FVector Center = View.TransformPosition({46, 13 + 12 * (1 - Raise), 3 - 46 * (1 - Raise)});
        Can->SetActorLocationAndRotation(Center, Tilt);
        Can->Visible(T < 1);
        RightHand = {Center + Tilt.RotateVector({-14, 2.6, 0}), Tilt.Vector(), Right, Grip, 1.23};
        RightHand.Tool = Can;
        LeftHand = {Center + Tilt.RotateVector({1, -5, -7}), Forward + Right * .54, -Up, Grip, .34};

        // Let the stream reach the soil after the spout dips, and drain as the can tips back.
        Water->Visible(T > .33 && T < .82);
        if (Water->IsHidden())
            return;
        const FVector Lip = Center + Tilt.RotateVector({24, 0, 7.74});
        const FVector Soil = Target->GetActorLocation() + Up * 25 - Forward * 12 + Right * 4;
        auto StreamPoint = [&](double Fraction)
        {
            const double U = FMath::Lerp(Ease(.7, .82), Ease(.33, .46), Fraction);
            FVector Point = FMath::Lerp(Lip, Soil, U);
            Point.Z = FMath::Lerp(Lip.Z, Soil.Z, U * (.52 + .48 * U));
            return Point;
        };
        for (int I = 0; I < WaterStream.Num(); ++I)
        {
            const FVector A = StreamPoint(double(I) / WaterStream.Num());
            const FVector B = StreamPoint(double(I + 1) / WaterStream.Num());
            auto *Section = WaterStream[I].Get();
            Section->SetWorldLocationAndRotation((A + B) * .5, FRotationMatrix::MakeFromZ(B - A).Rotator());
            const double Radius = .016 * (1 + .14 * FMath::Sin(75 * T - I));
            Section->SetWorldScale3D({Radius, Radius, ((B - A).Size() + .24) / 100});
        }
        return;
    }

    if (Fridge)
    {
        auto *Carton = Props.FindChecked(TEXT("task.milk")).Get();
        const double Open = Ease(.11, .39) * (1 - Ease(.73, .96));
        Target->SetActorEnableCollision(false);
        Target->SetActorRelativeRotation(Target->Baseline.Rotator() + FRotator(0, 78 * Open, 0));
        const FVector Handle = Target->GetActorTransform().TransformPosition({12, -92, 118});
        LeftHand = {Handle, Forward + Right * .42, -Right, Grip, .9};
        const FVector Carry = View.TransformPosition({38, 12, -4 - 38 * (1 - Ease(0, .32))});
        const FVector Shelf = Target->GetActorLocation() + FVector(58, -24, 121.3);
        const double Store = Ease(.5, .73);
        const FVector Milk = FMath::Lerp(Carry, Shelf, Store) + Up * (13 * FMath::Sin(UE_DOUBLE_PI * Store));
        Carton->SetActorLocationAndRotation(Milk, {0, Facing.Yaw + 16 * (1 - Store), 0});
        Carton->Visible(T < .96);
        RightHand = {Milk + Right * 5, Forward - Right * .33, Right, Ease(0, .18) * (1 - Ease(.67, .85)), .85};
        if (T < .67)
            RightHand.Tool = Carton;
        if (T >= 1)
            Target->Reset();
        return;
    }

    const bool Mail = Id == TEXT("porch.newspaper");
    const bool Laundry = Id == TEXT("story.laundry");
    const bool Dresser = Id == TEXT("upstairs.master.dresser");
    auto *Item = Dresser ? Props.FindChecked(TEXT("story.dresserBook")).Get() : Target;
    const FTransform Start = Item->Baseline * Item->GetAttachParentActor()->GetActorTransform();
    FVector Origin = Start.GetLocation();
    FRotator Angle = Start.Rotator();
    const double Pickup = Ease(.16, .5);
    const double Stow = Ease(.61, .9);
    const auto Hold = [&](double Pitch, double Roll = 0)
    {
        const FQuat Held = FRotator(Pitch, Facing.Yaw, Roll).Quaternion() * FRotator(0, -90, 0).Quaternion();
        return FQuat::Slerp(Start.GetRotation(), Held, Pickup);
    };
    double Span = 17;
    double Bottom = -2;

    if (Mail)
    {
        // Hold the paper by its near corners, then tuck it under the left arm.
        Origin = FMath::Lerp(Origin, View.TransformPosition({58, 0, -3}), Pickup);
        Origin += View.TransformVector({-26, -34, -66}) * Stow;
        Angle = Hold(24 + 25 * Stow, -18 * Stow).Rotator();
        Span = 30;
    }
    if (Id == TEXT("kitchen.dishes"))
    {
        Origin = FMath::Lerp(Origin, View.TransformPosition({43, -2, -9}), Pickup);
        Origin += View.TransformVector({7, 75, 27}) * Stow;
        Angle = Hold(6).Rotator();
        Bottom = -3;
    }
    if (Laundry)
    {
        Origin = FMath::Lerp(Origin, View.TransformPosition({55, -2, -17}), Pickup);
        Origin += View.TransformVector({13, 3, -47}) * Ease(.67, .91);
        Angle = Hold(4).Rotator();
        Span = 22;
        Bottom = 5;
    }
    if (Dresser)
    {
        // Square the top book with the volume underneath, including in the relocated bedroom.
        Origin = FMath::Lerp(Origin, View.TransformPosition({43, 0, -5}), Pickup * (1 - Stow));
        const FQuat Aligned = Target->GetActorQuat() * FRotator(0, -5, 0).Quaternion();
        Angle = FQuat::Slerp(Hold(14), Aligned, Stow).Rotator();
        Span = 15.5;
        Bottom = -4;
    }
    Origin += Up * (13 * FMath::Sin(UE_DOUBLE_PI * Pickup));
    Item->SetActorEnableCollision(false);
    Item->SetActorLocationAndRotation(Origin, Angle);
    if (!Dresser && T >= .92)
        Item->Visible(false);
    const FVector Near = Origin + Angle.RotateVector({0, Mail ? -15. : -6., Bottom});
    const double Curl = Dresser ? .25 : .46;
    LeftHand = {Near - Right * Span, Forward + Right * .46, -Right - Up * .67, Grip, Curl};
    RightHand = {Near + Right * Span, Forward - Right * .46, Right - Up * .67, Grip, Curl};
    if (!Dresser && T >= .29 && T < .76 && Item->GetAttachParentActor() == this)
        LeftHand.Tool = Item;
    if (Laundry)
    {
        const double Press = Ease(.42, .53) * (1 - Ease(.6, .69));
        const FVector Edge = Origin - Forward * 10 + Right * (16 - 16 * Ease(.45, .61)) + Up * 21;
        RightHand.Point = FMath::Lerp(RightHand.Point, Edge, Press);
        RightHand.Fingers = FMath::Lerp(RightHand.Fingers, Forward - Right * .57 - Up * .55, Press);
        RightHand.Back = FMath::Lerp(Right, Up, Press);
        RightHand.Curl *= 1 - Press;
    }
}
