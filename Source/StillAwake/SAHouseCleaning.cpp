#include "SAHouse.h"
#include "SAChores.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"

namespace
{
using M = ESAWork;
const TCHAR *FloorJobs[] = {TEXT("clean.spotSweep"), TEXT("clean.sweep"), TEXT("clean.spotVacuum"), TEXT("clean.vacuum")};

FVector GetBagHandle(const FTransform &View)
{
    return View.TransformPosition({47, 23, -15});
}
}

void ASAHouse::BuildCleaningProps()
{
    BuildMarks();
    auto Add = [&](const TCHAR *Id, const TCHAR *Name, const TCHAR *Source = nullptr, FVector Point = FVector::ZeroVector)
    {
        auto *Mesh = AddFurnishing(Group(Id, Point), *(FString(TEXT("Chores/SM_")) + Name), {}, false);
        for (FName Slot : Mesh->GetMaterialSlotNames())
        {
            if (Source)
            {
                auto *Original = Props.FindChecked(Source)->FindComponentByClass<UStaticMeshComponent>();
                const int Index = Original->GetMaterialIndex(Slot);
                if (Index != INDEX_NONE)
                {
                    Mesh->SetMaterialByName(Slot, Original->GetMaterial(Index));
                    continue;
                }
            }
            Mesh->SetMaterialByName(Slot, Materials.FindChecked(Slot.ToString()));
        }
    };
    const TCHAR *Bed = TEXT("upstairs.master.bed");
    Add(TEXT("clean.frame"), TEXT("BareBed"), Bed, Props.FindChecked(Bed)->GetActorLocation());
    Add(TEXT("clean.basket"), TEXT("Hamper"), nullptr, {1598, -585, 90});
    Props.FindChecked(TEXT("clean.basket"))->SetActorRotation(FRotator(0, 180, 0));
    for (int I = 0; I < 4; ++I)
        Add(*FString::Printf(TEXT("clean.pillow%d"), I), I < 2 ? TEXT("BackPillow") : TEXT("FrontPillow"), Bed);
    auto *Covers = Group(TEXT("clean.covers"));
    for (int I = 0; I < 3; ++I)
        Fabrics[I].Build(Covers, I);
    Add(TEXT("clean.bowl"), TEXT("Bowl"), TEXT("upstairs.bath.toilet"));
    Add(TEXT("clean.seat"), TEXT("SeatLid"));
    Add(TEXT("clean.shell"), TEXT("LoaderShell"), TEXT("laundry.appliance.1598"));
    Add(TEXT("clean.hatch"), TEXT("LoaderDoor"), TEXT("laundry.appliance.1598"));
    Add(TEXT("clean.cart"), TEXT("Cart"), nullptr, {-158, -147, 0});
    Add(TEXT("clean.lid"), TEXT("CartLid"), nullptr, {-158, -175, 90});
    Add(TEXT("clean.bag"), TEXT("Bag"), nullptr, {1255, -389, 1});
    Add(TEXT("clean.broom"), TEXT("Broom"));
    Add(TEXT("clean.head"), TEXT("VacuumHead"));
    Add(TEXT("clean.motor"), TEXT("VacMotor"));
    Add(TEXT("clean.nozzle"), TEXT("Nozzle"));
    Add(TEXT("clean.sponge"), TEXT("Sponge"));
    Add(TEXT("clean.cloth"), TEXT("Cloth"));
    Add(TEXT("clean.brush"), TEXT("Brush"));
    Add(TEXT("clean.duster"), TEXT("Duster"));
    Add(TEXT("clean.plate"), TEXT("Saucer"));
    Add(TEXT("clean.salad"), TEXT("Salad"));
    Add(TEXT("clean.spoon"), TEXT("Spoon"));
    auto *Foam = Group(TEXT("clean.foam"));
    for (int I = 0; I < 31; ++I)
    {
        const double R = 1. + (I % 8) * .24;
        Shape(Foam, Sphere, {FMath::Cos(2.4 * I) * I * .23, FMath::Sin(2.4 * I) * I * .26, .45},
              {R, R, R * .67}, I % 4 ? TEXT("porcelain") : TEXT("stream"), false);
    }
    auto *Extension = Group(TEXT("clean.extension"));
    Shape(Extension, Cylinder, {0, 0, 50}, {2.6, 2.6, 100}, TEXT("steel"), false);
    Box(Group(TEXT("clean.filter")), {0, 0, 0}, {1.4, 18, 11}, TEXT("steel"), false);
    for (const auto *Id : FloorJobs)
    {
        auto *Dirt = Group(Id);
        const bool Crumbs = FString(Id).Contains(TEXT("sweep"));
        for (int I = 0; I < 28; ++I)
        {
            const double R = .9 + .3 * (I % 7);
            Shape(Dirt, Sphere, {FMath::Cos(2.4 * I) * I * .76, FMath::Sin(2.4 * I) * I, .45},
                  {R * 1.45, R, R * .58}, Crumbs ? TEXT("jute") : TEXT("canvas"), false);
        }
    }
}

void ASAHouse::PrepareStep(const FString &Id, const FSAWorkStep &Step)
{
    if (Step.Motion == M::DryLoad)
        for (auto &Fabric : Fabrics)
            Fabric.Jumble(Step.Item + 1);
    const bool Laundry = Step.Motion == M::SetPillowAside && Step.Item == 2;
    if (Laundry)
    {
        Props.FindChecked(TEXT("laundry.linens"))->Visible(false);
        Props.FindChecked(TEXT("clean.basket"))->Visible(true);
    }
    if (Laundry || Step.Motion == M::Washer)
    {
        // Leave the door open on laundry days so the player can enter with both hands full.
        Doors.FindChecked(TEXT("laundry.door")).Target = 1;
        UpdateDoors(2);
    }
    if (Step.Motion != M::Sweep && Step.Motion != M::Vacuum)
        return;
    auto *Pile = Props.FindChecked(Id).Get();
    Pile->SetActorLocation(Step.Point);
    Pile->SetActorScale3D(FVector::OneVector);
    Pile->Visible(true);
}

void ASAHouse::AnimateWork(const FSAWorkStep &Step, const FTransform &View, double T, double Delta)
{
    const auto Ease = [T](double A, double B) { return FMath::SmoothStep(A, B, T); };
    const auto Prop = [&](const TCHAR *Id) { return Props.FindChecked(Id).Get(); };
    const auto Put = [&](const TCHAR *Id, FVector Position, FRotator Angle, bool Show = true)
    {
        auto *Item = Prop(Id);
        Item->SetActorLocationAndRotation(Position, Angle);
        Item->Visible(Show && T < 1);
        return Item;
    };
    const M Motion = Step.Motion;
    const FVector Point = Step.Point;
    const FRotator Facing(0, View.Rotator().Yaw, 0);
    const FVector Ahead = Facing.Vector();
    const FVector Right = View.GetUnitAxis(EAxis::Y);
    const FVector Up = FVector::UpVector;
    const double Grip = Ease(0, .18) * (1 - Ease(.82, 1));
    const double Reach = Ease(.05, .26) * (1 - Ease(.74, .96));
    const double Phase = Ease(.2, .82) * 4 * UE_DOUBLE_PI;
    const double Across = FMath::Sin(Phase);
    const double Along = FMath::Cos(Phase);
    const FVector Ready = View.TransformPosition({36, 17, -37});
    ReleaseTools();
    const bool Fridge = Motion == M::Fridge;
    TaskLight->GetOwner()->SetActorLocation(Fridge ? FVector(1147, -390, 145) : View.TransformPosition({5, -13, 18}));
    TaskLight->SetIntensity((Fridge || Motion == M::Bag ? 9.f : 2.7f) * BrightnessScale * Grip);
    TaskLight->GetOwner()->SetActorHiddenInGame(T >= 1);
    auto Wipe = [&](FVector Center, FVector Normal, FVector Side, double Amount, bool Sponge)
    {
        const FRotator Angle = FRotationMatrix::MakeFromZY(Normal, Side).Rotator();
        const FVector Contact = FMath::Lerp(Ready, Center, Amount);
        auto *Pad = Put(Sponge ? TEXT("clean.sponge") : TEXT("clean.cloth"), Contact, Angle, Amount > 0);
        RightHand = {Contact + Normal * 4.3, Angle.Vector(), Normal, Grip, .26, Pad};
        ClearMarks(Step, Contact, T);
    };
    auto Lather = [&](FVector Center)
    {
        auto *Foam = Put(TEXT("clean.foam"), Center, Facing, T > .22 && T < .84);
        Foam->SetActorScale3D(FVector(.05 + Ease(.22, .45) * (1 - Ease(.66, .84))));
    };
    if (Motion == M::Cup || Motion == M::Curtain || Motion == M::Ornament)
    {
        Repair(Step, T);
        return;
    }
    if (Motion >= M::SetPillowAside && Motion != M::WashLoad && Motion != M::DryLoad)
    {
        AnimateBedding(Step, View, T, Delta);
        return;
    }
    if (Motion == M::Bag || Motion == M::Bin)
    {
        const bool Drop = Motion == M::Bin;
        const double Open = Ease(.05, .35) * (1 - Ease(.72, .98));
        const FVector Hold = GetBagHandle(View) - Up * 40;
        FVector Base = FMath::Lerp(Prop(TEXT("clean.bag"))->Baseline.GetLocation(), Hold, Ease(.15, .84));
        if (Drop)
        {
            auto *Lid = Prop(TEXT("clean.lid"));
            Lid->SetActorRotation(FRotator(0, 0, -106 * Open));
            const FVector Handle = Lid->GetActorTransform().TransformPosition({0, 56, 2});
            LeftHand = {Handle, Ahead, Up, Grip, .79};
            Base = FMath::Lerp(Hold, Point + Up * 7, Ease(.18, .55)) + Up * (15 * Ease(.16, .35) - 83 * Ease(.55, .74));
        }
        Put(TEXT("clean.bag"), Base, Facing, !Drop || T < .74);
        RightHand = {Base + Up * 40, Ahead, Right, Drop ? 1 - Ease(.53, .71) : Grip, .98};
        if (!Drop || T < .4)
            RightHand.Tool = Prop(TEXT("clean.bag"));
        return;
    }
    if (Motion == M::Wash || Motion == M::Stir)
    {
        const bool Dish = Motion == M::Wash;
        const FVector Center = FMath::Lerp(View.TransformPosition({34, -4, -40}), Point + Up * (Dish ? 13 : 0), Reach);
        Put(Dish ? TEXT("clean.plate") : TEXT("clean.salad"), Center, Facing);
        LeftHand = {Center - Right * 13 + Up * (Dish ? -.9 : 4), Ahead, -Right, Grip, .54};
        if (Dish)
            LeftHand.Tool = Prop(TEXT("clean.plate"));
        const FVector Stir = Center + Right * (7 * Across) + Ahead * (6 * Along);
        if (Dish)
        {
            Prop(TEXT("kitchen.water"))->Visible(T > .13 && T < .89);
            Wipe(Stir + Up, Up, Right, Reach, true);
            Lather(Center + Up * 1.5);
            return;
        }
        const FRotator Angle(18 + 12 * Along, Facing.Yaw, 29 + 12 * Across);
        Put(TEXT("clean.spoon"), Stir + Up * 9, Angle);
        RightHand = {Stir + Up * 9 + Angle.RotateVector({0, 0, 23}), Ahead, Right, Grip, .98, Prop(TEXT("clean.spoon"))};
        if (T >= 1)
        {
            auto *Dinner = Prop(TEXT("clean.salad"));
            Dinner->SetActorLocation(Point + FVector(21, 52, 1));
            Dinner->Visible(true);
        }
        return;
    }
    if (Motion == M::Sweep || Motion == M::Vacuum || Motion == M::Move)
    {
        const bool Broom = Motion == M::Sweep;
        const bool Move = Motion == M::Move;
        const double Shift = Ease(.02, .27) * (1 - Ease(.73, .99));
        FVector Floor = Point;
        if (Move)
        {
            Floor.Z = 1.9;
            const bool Free = Step.Target == TEXT("living.sofa") || Step.Target == TEXT("dining.table") ||
                              Step.Target == TEXT("kitchen.table");
            const FVector Slide = (Free ? Ahead * 59 : -Right * 44) * Shift + Up * (4 * FMath::Sin(Shift * UE_DOUBLE_PI));
            auto SlideItem = [&](const FString &Id)
            {
                auto *Item = Props.FindChecked(Id).Get();
                Item->SetActorEnableCollision((T <= 0 || T >= 1) && Item->bBaselineVisible);
                Item->SetActorLocation(RoomPoint(Item->Baseline.GetLocation()) + Slide);
            };
            if (Step.Target == TEXT("foyer.table"))
            {
                auto *Table = Prop(TEXT("foyer.table"));
                const FVector DeltaPosition = Table->Baseline.GetLocation() + Slide - Table->GetActorLocation();
                for (auto *Object : {TEXT("foyer.book"), TEXT("day.vase"), TEXT("day.shards")})
                    Prop(Object)->AddActorWorldOffset(DeltaPosition);
            }
            SlideItem(Step.Target);
            if (Step.Target == TEXT("living.mediaConsole"))
                SlideItem(TEXT("living.tv"));
            if (Step.Target == TEXT("kitchen.table"))
                for (const TCHAR *Chair : {TEXT("chair.1476"), TEXT("chair.1632")})
                    SlideItem(Chair);
            if (Step.Target == TEXT("dining.table"))
                for (const auto &Pair : Props)
                    if (Pair.Key.StartsWith(TEXT("dining.chair.")))
                        SlideItem(Pair.Key);
            LeftHand = {Point + Slide - Ahead * 25, Ahead, -Right, Grip, .59};
        }
        const double Pass = Ease(.18, .4) * (1 - Ease(.65, .87));
        const FVector Stroke = Broom ? Right * (34 * Across) + Ahead * (11 * Along)
                                     : Right * (21 * Across) + Ahead * (27 * Along);
        const FVector Head = Floor + Stroke + Right * (Move ? 22 : 0) - Ahead * (Move ? 33 : 0) +
                             Right * (88 * (1 - (Move ? Pass : Grip)));
        const FVector Handle = View.GetLocation() + Ahead * (36 + 6 * Along) +
                               Right * (22 + 7 * Across) - Up * (Broom ? 25 : 36);
        const FVector Shaft = (Handle - Head).GetSafeNormal();
        const FRotator Angle = FRotationMatrix::MakeFromZY(Shaft, Right).Rotator();
        const bool Show = !Move || Pass > 0;
        auto *Tool = Put(Broom ? TEXT("clean.broom") : TEXT("clean.head"), Head, Angle, Show);
        Tool->SetActorScale3D({1, 1, (Handle - Head).Size() / (Broom ? 144 : 98)});
        if (!Broom)
            Put(TEXT("clean.motor"), Handle, Angle, Show);
        RightHand = {Handle + Angle.RotateVector(Broom ? FVector(0, 1, -5) : FVector(-12, 2, 10)), Ahead - Up * .45, Right,
                     Move ? Pass : Grip, 1.14, Tool, Broom ? nullptr : Prop(TEXT("clean.motor"))};
        ClearMarks(Step, Head, T);
        if (!Move)
        {
            LeftHand = {Handle - Shaft * 28, Ahead, -Right, Grip, 1.08};
            for (const TCHAR *Id : FloorJobs)
            {
                auto *Dirt = Prop(Id);
                if (Dirt->IsHidden() || FVector::Dist2D(Dirt->GetActorLocation(), Point) > 33)
                    continue;
                Dirt->SetActorScale3D(FVector(1 - Ease(.27, .78)));
                if (Broom)
                    Dirt->SetActorLocation(Point + Ahead * (31 * Ease(.23, .8)));
                if (T >= .8)
                    Dirt->Visible(false);
            }
        }
        return;
    }
    if (Motion == M::Dust || Motion == M::Fixture)
    {
        const bool Ceiling = Motion == M::Fixture;
        const FVector Head = FMath::Lerp(Ready, Point + Right * (24 * Across) + Ahead * (10 * Along) +
                                         Up * (Ceiling ? -12 : 6), Reach);
        const FVector Handle = Ceiling ? View.TransformPosition({42 + 4 * Along, 15 + 9 * Across, -8})
                                       : Head - Ahead * 19 + Up * 10 + Right * 14;
        const FRotator Angle = FRotationMatrix::MakeFromZ(Handle - Head).Rotator();
        Put(TEXT("clean.duster"), Head, Angle);
        if (Ceiling)
        {
            auto *Pole = Put(TEXT("clean.extension"), Head, Angle);
            Pole->SetActorScale3D({1, 1, (Handle - Head).Size() / 100});
        }
        RightHand = {Handle + Right * 2, Ahead - Up * .55, Right, Grip, 1.11, Prop(TEXT("clean.duster")),
                     Ceiling ? Prop(TEXT("clean.extension")) : nullptr};
        ClearMarks(Step, Head, T);
        return;
    }
    if (Motion == M::Upholstery)
    {
        const FVector Base = FMath::Lerp(Ready, Point + Right * (20 * Across) + Ahead * (9 * Along), Reach);
        const FRotator Angle(29, Facing.Yaw, 34);
        const FVector Motor = Base + Angle.RotateVector({2, 0, 34});
        Put(TEXT("clean.motor"), Motor, Angle);
        Put(TEXT("clean.nozzle"), Motor, Angle);
        RightHand = {Motor + Angle.RotateVector({-13, 0, 8}), Ahead, Right, Grip, 1, Prop(TEXT("clean.motor")), Prop(TEXT("clean.nozzle"))};
        ClearMarks(Step, Base, T);
        return;
    }
    if (Motion == M::Bowl)
    {
        const double Open = Ease(.03, .26) * (1 - Ease(.75, .98));
        auto *Toilet = Prop(TEXT("upstairs.bath.toilet"));
        Toilet->FindComponentByClass<UStaticMeshComponent>()->SetVisibility(T >= 1);
        Put(TEXT("clean.bowl"), Toilet->GetActorLocation(), Toilet->GetActorRotation());
        auto *Seat = Put(TEXT("clean.seat"), {63, -113, 386}, {87 * Open, 90, 0});
        LeftHand = {Seat->GetActorTransform().TransformPosition({39, 0, 2}), Ahead, Up, Grip * (1 - Open), .48};
        const FVector Brush = FMath::Lerp(Ready, Point + FVector(7 * Across, 9 * Along, 6 - 4 * Along), Reach);
        const FRotator Angle(23, Facing.Yaw, 25 + 9 * Across);
        Put(TEXT("clean.brush"), Brush, Angle);
        RightHand = {Brush + Angle.RotateVector({0, 2, 42}), Ahead - Up * .7, Right, Grip, 1.08, Prop(TEXT("clean.brush"))};
        ClearMarks(Step, Brush, T);
        Lather(Point - Up * 5);
        return;
    }
    if (Motion == M::Washer || Motion == M::Dryer || Motion == M::WashLoad || Motion == M::DryLoad)
    {
        auto *Machine = Props.FindChecked(Step.Target).Get();
        Machine->FindComponentByClass<UStaticMeshComponent>()->SetVisibility(T >= 1);
        const bool Load = Motion == M::WashLoad || Motion == M::DryLoad;
        const FTransform Base = Machine->GetActorTransform();
        const auto At = [&](double X, double Y, double Z) { return Base.TransformPosition({X, Y, Z}); };
        const double Open = Ease(0, .16) * (1 - Ease(.26, .39)) + Ease(.62, .74) * (1 - Ease(.88, 1));
        const double Swing = Load ? Open : Ease(0, .18) * (1 - Ease(.84, 1));
        const FRotator Door = Machine->GetActorRotation() + FRotator(0, Swing * 102, 0);
        const FVector Hinge(-21, 32, 43);
        Put(TEXT("clean.shell"), Base.GetLocation(), Machine->GetActorRotation());
        auto *Hatch = Put(TEXT("clean.hatch"), Base.TransformPosition(Hinge) - Door.RotateVector(Hinge), Door);
        LeftHand = {Hatch->GetActorTransform().TransformPosition({20, 34, 43}), Ahead, -Right, Grip, .7};
        if (Load)
        {
            AnimateBedding(Step, View, T, Delta);
            return;
        }
        // Work from the drum to the rubber seal, then pull out and wipe the drawer or filter.
        const double Rim = Ease(.32, .52);
        const double Radius = 10 + 8 * Rim;
        const FVector Drum = At(Across * Radius, 8 + Rim * 24, 43 + Along * Radius);
        const bool Dryer = Motion == M::Dryer;
        const double Pull = Ease(.6, .7) * (1 - Ease(.8, .91));
        const FVector Filter = At(20, 30 + 17 * Pull, Dryer ? 17 : 77);
        Put(TEXT("clean.filter"), Filter, Facing, Pull > 0);
        const FVector Cleaning = FMath::Lerp(Drum, Filter + Right * (Across * 6), Ease(.56, .68));
        Wipe(Cleaning, -Ahead, Right, Reach, false);
        return;
    }
    if (Fridge)
    {
        auto *Door = Prop(TEXT("kitchen.fridgeDoor"));
        Door->SetActorEnableCollision(false);
        Door->SetActorRelativeRotation(Door->Baseline.Rotator() + FRotator(0, 78 * Ease(0, .21) * (1 - Ease(.8, 1)), 0));
        const FVector Handle = Door->GetActorTransform().TransformPosition({12, -92, 118});
        LeftHand = {Handle, Ahead, -Right, Grip, .88};
        const double Remove = Ease(.19, .4);
        const FVector Old = FMath::Lerp(FVector(1148, -402, 121), View.TransformPosition({36, 26, -39}), Remove);
        Put(TEXT("task.milk"), Old, Facing, T < .41);
        const FVector Shelf(1148 + Across * 19, -398 + Along * 6, 111 - 31 * Ease(.57, .64));
        Wipe(Shelf, Up, Right, Ease(.39, .5) * (1 - Ease(.77, .87)), false);
        if (T < .4)
            RightHand = {Old + Right * 5, Ahead, Right, Grip, .91, Prop(TEXT("task.milk"))};
        if (T >= 1)
            Door->Reset();
        return;
    }
    const bool Vertical = Motion == M::Mirror || Motion == M::Trim;
    const bool Tub = Motion == M::Tub;
    const FVector Normal = Vertical ? -Ahead : Up;
    const FVector Travel = Vertical ? Up : Ahead;
    const double Width = Motion == M::Scrub ? 11 : (Motion == M::Trim ? 32 : 21);
    const FVector Center = Point + Right * (Width * Across) + Travel * (Along * (Motion == M::Trim ? 2 : 9));
    if (Tub)
    {
        const FVector Pad = FMath::Lerp(Ready, Center, Reach);
        const FVector Palm = Pad - Ahead * 13 + Up * 46 + Right * 16;
        Put(TEXT("clean.sponge"), Pad, Facing);
        auto *Stick = Put(TEXT("clean.extension"), Pad, FRotationMatrix::MakeFromZ(Palm - Pad).Rotator());
        Stick->SetActorScale3D({1, 1, .56});
        RightHand = {Palm, Ahead - Up * .7, Right, Grip, 1.05, Stick, Prop(TEXT("clean.sponge"))};
        ClearMarks(Step, Pad, T);
        Lather(Point);
        return;
    }
    Wipe(Center, Normal, Right, Reach, false);
}
