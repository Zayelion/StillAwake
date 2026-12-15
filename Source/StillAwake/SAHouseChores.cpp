#include "SAChores.h"

const TCHAR *GetChoreId(SA::Chore Job)
{
    static constexpr const TCHAR *Ids[] = {
        TEXT("clean.wash"), TEXT("clean.wipe"), TEXT("clean.dinner"), TEXT("clean.bed"),
        TEXT("clean.spotSweep"), TEXT("clean.sweep"), TEXT("clean.spotVacuum"), TEXT("clean.vacuum"),
        TEXT("clean.bathroom"), TEXT("clean.trash"), TEXT("clean.sheets"), TEXT("clean.dust"), TEXT("clean.tub"),
        TEXT("clean.handVacuum"), TEXT("clean.fixtures"), TEXT("clean.machines"), TEXT("clean.baseboards"),
        TEXT("clean.furniture"), TEXT("clean.fridge")
    };
    static_assert(UE_ARRAY_COUNT(Ids) == SA::ChoreCount);
    return Ids[int(Job)];
}

namespace
{
void PlanBedding(FSAChore &Work, bool Laundry, int Load)
{
    using M = ESAWork;
    const TCHAR *Bed = TEXT("upstairs.master.bed");
    const TCHAR *Basket = TEXT("clean.basket");
    const FVector Foot(1222, -425, 405), Stand(1222, -293, 432);
    auto Pillow = [&](int I, bool Aside)
    {
        const int Side = I % 2 ? 1 : -1;
        const FString Name = FString(Side < 0 ? TEXT("left ") : TEXT("right ")) + (I < 2 ? TEXT("pillow") : TEXT("cushion"));
        Work.Steps.Add({Aside ? M::SetPillowAside : M::PlacePillow, Bed,
            {1222. + Side * 60, I < 2 ? -562. : -539., 416}, {1222. + Side * 161, -474, 432},
            (Aside ? TEXT("Set aside the ") : TEXT("Put back the ")) + Name + TEXT("."), 1.55f, I});
    };
    if (Laundry)
    {
        for (int I : {2, 0, 3, 1})
            Pillow(I, true);
        Work.Steps.Add({M::Strip, Bed, Foot, Stand, TEXT("Gather the bedding at the foot of the bed."), 2.4f});
        Work.Steps.Add({M::WashLoad, TEXT("laundry.appliance.1598"), {1632, -585, 43}, {1690, -585, 90},
                        TEXT("Wash the bedding by the garage."), 3.8f});
        Work.Steps.Add({M::DryLoad, TEXT("laundry.appliance.1810"), {1776, -585, 43}, {1695, -585, 90},
                        TEXT("Dry the bedding in the opposite machine."), 3.8f, Load});
        Work.Steps.Add({M::FillBasket, Basket, {1606, -585, 113}, {1690, -585, 90},
                        TEXT("Put the bedding in the basket on the washer."), 1.7f});
        Work.Steps.Add({M::LiftBasket, Basket, {1606, -585, 113}, {1690, -585, 90},
                        TEXT("Lift the laundry basket."), 1.4f});
        Work.Steps.Add({M::SetBasketDown, Bed, Foot, Stand, TEXT("Set the basket at the foot of the bed."), 1.7f});
    }
    const TCHAR *Names[] = {TEXT("sheet"), TEXT("quilt"), TEXT("throw")};
    for (int I = 0; I < (Laundry ? 3 : 1); ++I)
    {
        const int Layer = Laundry ? I : INDEX_NONE;
        const FString Name = Laundry ? Names[I] : TEXT("covers");
        if (Laundry)
            Work.Steps.Add({M::TakeLayer, Basket, {1222, -350, 368}, {1222, -265, 432},
                            TEXT("Take the ") + Name + TEXT(" from the basket."), 1.6f, I});
        Work.Steps.Add({M::Spread, Bed, Foot, Stand, TEXT("Spread the ") + Name + TEXT(" from the foot of the bed."), 2.f, Layer});
        Work.Steps.Add({M::Smooth, Bed, {1222, -461, 405}, Stand, TEXT("Smooth the ") + Name + TEXT(" from the foot of the bed."), 1.9f, Layer});
        for (int Side : {-1, 1})
            Work.Steps.Add({Side < 0 ? M::TuckLeft : M::TuckRight, Bed, {1222. + Side * 86, -455, 390},
                {1222. + Side * 161, -455, 432}, TEXT("Tuck the ") + Name +
                (Side < 0 ? TEXT(" under the left side.") : TEXT(" under the right side.")), 1.7f, Layer});
        const double Top = I == 2 ? -464 : -536 + I * 18;
        Work.Steps.Add({M::Roll, Bed, {1280, Top, 405}, {1383, -475, 432},
                        TEXT("Roll down the ") + Name + TEXT(" from the top right."), 1.8f, Layer});
    }
    if (Laundry)
        for (int I : {0, 2, 1, 3})
            Pillow(I, false);
}
}

FSAChore PlanWork(SA::Assignment Assignment)
{
    using enum SA::Chore;
    using M = ESAWork;
    FSAChore Work;
    const int Place = Assignment.Location;
    auto Add = [&](M Motion, const TCHAR *Target, FVector Point, FVector Stand, const TCHAR *Hint, float Duration = 2.2f)
    {
        Work.Steps.Add(FSAWorkStep{Motion, Target, Point, Stand, Hint, Duration});
    };
    auto Floor = [&](M Motion, FVector Point, FVector Stand, const TCHAR *Hint)
    {
        Add(Motion, TEXT(""), Point, Stand, Hint);
    };
    switch (Assignment.Job)
    {
    case Wash:
        Add(M::Wash, TEXT("kitchen.island"), {890, -176, 98}, {890, -69, 90}, TEXT("Wash the dishes at the island sink."), 3);
        break;
    case Wipe:
        Add(M::Wipe, TEXT("kitchen.wallCounter"), {840, -409, 94}, {840, -318, 90}, TEXT("Wipe the counter beside the stove."));
        Add(M::Wipe, TEXT("kitchen.island"), {950, -218, 98}, {950, -304, 90}, TEXT("Wipe the counter on the kitchen island."));
        Add(M::Wipe, TEXT("kitchen.table"), {1554, -204, 80}, {1554, -294, 90}, TEXT("Wipe the breakfast table."));
        Add(M::Wipe, TEXT("dining.table"), {165, -339, 80}, {83, -326, 90}, TEXT("Wipe the dining table."));
        break;
    case Dinner:
        Add(M::Stir, TEXT("kitchen.island"), {951, -206, 98}, {951, -304, 90}, TEXT("Prep dinner at the kitchen island."), 2.7f);
        break;
    case Bed:
        PlanBedding(Work, false, Place);
        break;
    case SpotSweep:
        if (Place == 0) Floor(M::Sweep, {100, -203, 1}, {82, -294, 90}, TEXT("Sweep the crumbs by the dining room window."));
        if (Place == 1) Floor(M::Sweep, {286, 211, 1}, {286, 310, 90}, TEXT("Sweep the crumbs in the study."));
        if (Place == 2) Floor(M::Sweep, {1342, -300, 1}, {1342, -190, 90}, TEXT("Sweep beside the breakfast nook."));
        if (Place == 3) Floor(M::Sweep, {1715, -373, 1}, {1715, -266, 90}, TEXT("Sweep by the laundry room door."));
        break;
    case Sweep:
        Floor(M::Sweep, {78, 12, 2}, {188, 12, 90}, TEXT("Sweep inside the front door."));
        Floor(M::Sweep, {1298, -120, 1}, {1298, -228, 90}, TEXT("Sweep inside the breakfast deck door."));
        break;
    case SpotVacuum:
        if (Place == 0) Floor(M::Vacuum, {365, -307, 2}, {363, -202, 90}, TEXT("Vacuum the dining rug by the sideboard."));
        if (Place == 1) Floor(M::Vacuum, {191, 191, 1}, {300, 187, 90}, TEXT("Vacuum beside the study chair."));
        if (Place == 2) Floor(M::Vacuum, {1110, -230, 345}, {1220, -230, 432}, TEXT("Vacuum beside the bed."));
        if (Place == 3) Floor(M::Vacuum, {358, -85, 344}, {350, 17, 432}, TEXT("Vacuum by the upstairs desk."));
        break;
    case Vacuum:
        Floor(M::Vacuum, {299, 1, 2}, {200, 0, 90}, TEXT("Vacuum the hall runner near the stairs."));
        Floor(M::Vacuum, {928, 216, 2}, {928, 110, 90}, TEXT("Vacuum the rug in front of the sofa."));
        break;
    case Bathroom:
        Add(M::Mirror, TEXT("upstairs.bath.vanity"), {153, -86, 483}, {153, 12, 432}, TEXT("Wipe the mirror in the upstairs hall bath."));
        Add(M::Wipe, TEXT("upstairs.bath.vanity"), {153, -90, 429}, {153, 12, 432}, TEXT("Wipe the sink and vanity."));
        Add(M::Scrub, TEXT("upstairs.bath.toilet"), {63, -89, 389}, {138, -23, 432}, TEXT("Wipe the toilet lid and seat."));
        Add(M::Bowl, TEXT("upstairs.bath.toilet"), {63, -89, 380}, {138, -23, 432}, TEXT("Lift the lid and scrub the toilet bowl."), 3.2f);
        break;
    case Trash:
        Add(M::Bag, TEXT("clean.bag"), {1255, -389, 34}, {1255, -287, 90}, TEXT("Pick up the trash bag next to the fridge."));
        Add(M::Bin, TEXT("clean.cart"), {-158, -147, 90}, {-140, -33, 90}, TEXT("Drop the bag in the rolling bin on the front porch."), 2.8f);
        break;
    case Sheets:
        PlanBedding(Work, true, Place);
        break;
    case Dust:
        if (Place == 0) Add(M::Dust, TEXT("foyer.table"), {274, -65, 81}, {274, 17, 90}, TEXT("Dust the front hall table."));
        if (Place == 1) Add(M::Dust, TEXT("study.desk"), {259, 395, 81}, {259, 310, 90}, TEXT("Dust the study desk."));
        if (Place == 2) Add(M::Dust, TEXT("upstairs.child.desk"), {355, -198, 416}, {355, -104, 432}, TEXT("Dust the upstairs desk."));
        if (Place == 3) Add(M::Dust, TEXT("dining.sideboard"), {344, -417, 89}, {355, -310, 90}, TEXT("Dust the dining room sideboard."));
        break;
    case Tub:
        Add(M::Tub, TEXT("upstairs.bath.tub"), {48, 36, 362}, {147, 36, 432}, TEXT("Scrub the tub in the upstairs hall bath."), 3.2f);
        break;
    case HandVacuum:
        Add(M::Upholstery, TEXT("living.sofa"), {807, 239, 54}, {909, 239, 90}, TEXT("Hand vacuum the sofa cushions."));
        Add(M::Upholstery, TEXT("study.chair"), {152, 310, 49}, {248, 310, 90}, TEXT("Hand vacuum the study chair."));
        break;
    case Fixtures:
        Add(M::Fixture, TEXT("light.foyer"), {170, 0, 282}, {254, 0, 90}, TEXT("Dust the front hall ceiling light."));
        Add(M::Fixture, TEXT("light.living"), {946, 50, 282}, {946, 143, 90}, TEXT("Dust the living room ceiling light."));
        break;
    case Machines:
        Add(M::Washer, TEXT("laundry.appliance.1598"), {1632, -585, 43}, {1690, -585, 90},
            TEXT("Clean the washer drum, seal and drawer."), 3.8f);
        Add(M::Dryer, TEXT("laundry.appliance.1810"), {1776, -585, 43}, {1695, -585, 90},
            TEXT("Wipe the dryer drum and clear the lint filter."), 3.8f);
        break;
    case Baseboards:
        Floor(M::Trim, {112, 95, 7}, {112, 0, 90}, TEXT("Wipe the hall baseboard under the coat hooks."));
        Floor(M::Trim, {1305, -454, 7}, {1305, -357, 90}, TEXT("Wipe the baseboard by the breakfast window."));
        break;
    case Furniture:
        Add(M::Move, TEXT("foyer.table"), {280, -67, 51}, {280, 31, 90}, TEXT("Move and vacuum under the hall table."));
        Add(M::Move, TEXT("study.chair"), {135, 310, 53}, {250, 310, 90}, TEXT("Vacuum under the study chair."));
        Add(M::Move, TEXT("study.desk"), {279, 401, 61}, {279, 298, 90}, TEXT("Vacuum under the study desk."));
        Add(M::Move, TEXT("study.books"), {378, 303, 77}, {277, 303, 90}, TEXT("Vacuum under the bookcase."));
        Add(M::Move, TEXT("dining.table"), {227, -310, 62}, {97, -310, 90}, TEXT("Move the dining set and vacuum beneath it."));
        Add(M::Move, TEXT("dining.sideboard"), {352, -419, 67}, {365, -306, 90}, TEXT("Vacuum under the dining sideboard."));
        Add(M::Move, TEXT("living.sofa"), {786, 231, 50}, {929, 231, 90}, TEXT("Move the sofa and vacuum underneath."));
        Add(M::Move, TEXT("living.mediaConsole"), {1032, 236, 41}, {932, 236, 90}, TEXT("Vacuum under the TV cabinet."));
        Add(M::Move, TEXT("kitchen.table"), {1554, -175, 58}, {1554, -291, 90}, TEXT("Vacuum under the breakfast set."));
        break;
    case Fridge:
        Add(M::Fridge, TEXT("kitchen.fridgeDoor"), {1148, -380, 117}, {1148, -254, 90}, TEXT("Clear out the fridge and wipe the shelves."), 4);
        break;
    default: break;
    }
    return Work;
}
