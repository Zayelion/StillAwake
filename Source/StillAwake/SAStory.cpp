#include "Core/SAStory.h"
#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAHouse.h"
#include "SAAudio.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"

namespace
{
const FString TaskList = TEXT("story.list");
const FString BedsideJournal = TEXT("story.journal");
const FString FamilyPhoto = TEXT("upstairs.master.photo");
const FString StoryPictureFrame = TEXT("painting.397");
const FString Closet = TEXT("upstairs.master.wardrobe");
const FString CopyList = TEXT("story.copy");
const FString StoryBed = TEXT("upstairs.master.bed");
}

void ASAGameMode::BeginDay(int Number)
{
    ActiveTask = INDEX_NONE;
    Interrupted.Reset();
    Delivery.Reset();
    Daily = Content.Days[Number - 1];
    Work.Reset();
    if (Number < SA::LastDay)
        for (const auto Assignment : Rotation[Number - 1])
        {
            const FString Id = GetChoreId(Assignment.Job);
            const int Dishes = Daily.Tasks.Find(TEXT("kitchen.dishes"));
            const int FirstExtra = Content.Days[Number - 1].Tasks.Num();
            const int Sink = Dishes != INDEX_NONE && Number != 5 ? Dishes : FirstExtra;
            Daily.Tasks.Insert(Id, Assignment.Job == SA::Chore::Wash ? Sink : Daily.Tasks.Num());
            Work.Add(Id, PlanWork(Assignment));
        }
    Story.Begin(Number, Daily.Tasks.Num());
    Stage = ESAStage::Day;
    View = ESAView::None;
    bFocused = bClosetOpen = bSettings = bNewspaper = bJournal = false;
    FocusTime = FeedbackRemaining = 0;
    Fade = 1;
    Feedback.Reset();
    Prompt.Reset();
    Caption.Reset();
    House->Reset();
    House->DressDay(Number, Story.HasChangedKitchen());
    BeginRoutines();
    for (const auto &Pair : Work)
    {
        House->PrepareStep(Pair.Key, Pair.Value.Current());
        if (Pair.Value.Current().Motion == ESAWork::Bag)
            House->Props.FindChecked(TEXT("clean.bag"))->Visible(true);
    }
    if (Number == 5)
        for (int Index = 0; Index < Today().Tasks.Num(); ++Index)
            Story.Done[Index] = Today().Tasks[Index] == TEXT("story.plant") || Today().Tasks[Index] == TEXT("kitchen.dishes");
    auto *Player = Character();
    // Solve the hand bones after the current frame's chore has positioned its tools.
    Player->AddTickPrerequisiteActor(this);
    Player->Place({1078, -420, 432}, -85);
    Player->Controller->SetControlRotation({-36, -85, 0});
    if (Number == SA::LastDay)
    {
        Player->Place({1259, -75, 432}, -94);
        Player->Controller->SetControlRotation({-8, -94, 0});
    }
    Audio->Pause(false);
    Audio->Dawn(false);
    Audio->SetSleepMix(false);
    ApplySettings();
    CaptureMouse(true);
}

FString ASAGameMode::GetTaskLabel(const FString &Id) const
{
    FString Name = Content.Chores.FindChecked(Id);
    if (Interrupted.Contains(Id))
        Name += TEXT("  (paused)");
    const auto *Job = Work.Find(Id);
    if (!Job || Job->Steps.Num() < 2 || Job->Index == Job->Steps.Num())
        return Name;
    return FString::Printf(TEXT("%s  (%d/%d)"), *Name, Job->Index, Job->Steps.Num());
}

FString ASAGameMode::ClueId() const
{
    switch (Story.Day)
    {
    case 1: return StoryPictureFrame;
    case 3: return FamilyPhoto;
    case 4:
    case 6: return Closet;
    case 5: return CopyList;
    default: return {};
    }
}

void ASAGameMode::UpdateDay(float Delta)
{
    Fade = FMath::Max(0.f, Fade - Delta);
    Prompt.Reset();
    auto *Player = Character();
    if (!Player || View != ESAView::None)
        return;
    UpdateRoutines(Delta);
    if (IsDoingTask())
    {
        const FString Id = Today().Tasks[ActiveTask];
        auto *Job = Work.Find(Id);
        const float Duration = Job ? Job->Current().Duration : (Id == TEXT("kitchen.range") ? 2.4f : 1.8f);
        TaskTime = FMath::Min(TaskTime + Delta, Duration);
        if (Job)
        {
            const auto &Step = Job->Current();
            const double T = TaskTime / Duration;
            const double Reach = FMath::SmoothStep(0., .22, T) * (1 - FMath::SmoothStep(.78, 1., T));
            const FVector Eye = Player->GetActorLocation() + FVector(0, 0, 77);
            FVector To = Step.Point - Eye;
            if (Step.Motion == ESAWork::SetBasketDown)
                To += FVector(0, 75, -40);
            const bool Pillow = Step.Motion == ESAWork::SetPillowAside || Step.Motion == ESAWork::PlacePillow;
            if (Pillow)
                To += FVector(Step.Item % 2 ? 28 : -28, 51, -5);
            const bool LongTool = Step.Motion == ESAWork::Vacuum || Step.Motion == ESAWork::Sweep ||
                                  Step.Motion == ESAWork::Move || Step.Motion == ESAWork::Fixture;
            const bool OverBed = Step.Target == StoryBed;
            const bool Hem = Step.Motion == ESAWork::TuckLeft || Step.Motion == ESAWork::TuckRight || Step.Motion == ESAWork::Roll;
            const bool Wiping = Step.Motion == ESAWork::Wipe || Step.Motion == ESAWork::Scrub ||
                                Step.Motion == ESAWork::Mirror || Step.Motion == ESAWork::Trim;
            const double Space = Step.Motion == ESAWork::Bowl || Hem || Wiping ? 32 : (OverBed ? 68 : 52);
            const bool Raised = Step.Motion == ESAWork::Bowl || (OverBed && !Hem) || Step.Motion == ESAWork::Bin;
            const double Height = Step.Motion == ESAWork::Tub ? 98 : (Raised ? 78 : 55);
            const double Advance = FMath::Clamp(To.Size2D() - (LongTool ? 104 : Space), 0., 70.);
            const double Lower = LongTool ? 0. : FMath::Clamp(-To.Z - Height, 0., 88.);
            const double Focus = Step.Motion == ESAWork::Bin ? 33 : (Step.Motion == ESAWork::Move ? -35 : 0);
            const FVector Lean = (To.GetSafeNormal2D() * Advance - FVector::UpVector * Lower) * Reach;
            auto *Camera = Player->Camera.Get();
            Camera->bUsePawnControlRotation = T >= 1;
            Camera->SetWorldLocationAndRotation(Eye + Lean, FQuat::Slerp(Player->Controller->GetControlRotation().Quaternion(),
                (To - Lean + FVector::UpVector * Focus).Rotation().Quaternion(), Reach));
            House->AnimateWork(Step, Camera->GetComponentTransform(), T, Delta);
        }
        if (!Job)
            House->AnimateTask(Id, Player->Camera->GetComponentTransform(), TaskTime / Duration);
        if (TaskTime < Duration)
            return;
        Story.Done[ActiveTask] = !Job || ++Job->Index == Job->Steps.Num();
        FinishRoutine(Id);
        Delivery.Reset();
        if (Job && !Story.Done[ActiveTask])
        {
            House->PrepareStep(Id, Job->Current());
            if (Job->Current().NeedsHands())
                Delivery = Id;
        }
        ActiveTask = INDEX_NONE;
        Audio->Transition();
        return;
    }
    if (IsCarrying())
        House->CarryLoad(Work.FindChecked(Delivery).Current(), Player->Camera->GetComponentTransform(), Delta);
    if (Story.CanInvestigate() && (!bFocused || FocusTime > 0))
    {
        const FString Id = ClueId();
        const auto *Prop = House->Props.FindChecked(Id).Get();
        const FVector Eye = Player->Camera->GetComponentLocation();
        const FVector Target = Prop->GetComponentsBoundingBox(true).GetCenter();
        if (!bFocused && (FVector::Dist(Eye, Target) < 191 || InteractionTarget() == Id))
        {
            FHitResult Hit;
            FCollisionQueryParams Query;
            Query.AddIgnoredActor(Player);
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Target, ECC_Visibility, Query) ||
                Hit.GetActor() == Prop || Hit.GetActor() == House->Props.FindChecked(Closet + TEXT(".leaf")) ||
                (Id == CopyList && Hit.GetActor() == House->Props.FindChecked(TEXT("kitchen.island"))) ||
                InteractionTarget() == Id)
            {
                bFocused = true;
                FocusTime = .55f;
                Feedback = Today().Thought;
                FeedbackRemaining = 6;
            }
        }
        if (FocusTime > 0)
        {
            auto *Control = Player->Controller.Get();
            Control->SetControlRotation(FMath::RInterpTo(Control->GetControlRotation(), (Target - Eye).Rotation(), Delta, 10));
            FocusTime = FMath::Max(0.f, FocusTime - Delta);
        }
    }
    if (!CanMove())
        return;
    const FString Id = InteractionTarget();
    if (Id == StoryBed && !Story.CanSleep())
        return;
    if (!Id.IsEmpty())
        Prompt = TEXT("E / Click    ") + DayAction(Id);
}

FString ASAGameMode::FindStoryTarget(const FVector &Eye, const FVector &Forward) const
{
    TSet<FString> Targets = {TaskList, BedsideJournal, FamilyPhoto};
    TMap<FString, FString> Actions;
    const auto *Wash = Work.Find(TEXT("clean.wash"));
    const bool NeedsWash = Wash && Wash->Index == 0;
    const int Dishes = Daily.Tasks.Find(TEXT("kitchen.dishes"));
    const bool NeedsStorage = Dishes != INDEX_NONE && !Story.Done[Dishes];
    if (Story.List)
        for (int I = 0; I < Today().Tasks.Num(); ++I)
        {
            const FString &Id = Today().Tasks[I];
            if (Story.Done[I] || (IsCarrying() && Delivery != Id) || (NeedsWash && Id == TEXT("kitchen.dishes")))
                continue;
            const auto *Job = Work.Find(Id);
            if (!Job)
            {
                Targets.Add(Id);
                continue;
            }
            const auto &Step = Job->Current();
            if (Step.Target == StoryBed && FVector::Dist2D(Eye, Step.Stand) > 97)
                continue;
            if (Step.Target == TEXT("kitchen.island") && Step.Motion != ESAWork::Wash && (NeedsWash || NeedsStorage))
                continue;
            const FVector Offset = Step.Point - Eye;
            const double Along = Offset | Forward;
            if (Along <= 0 || Offset.Size() > 270)
                continue;
            if (Step.Target.IsEmpty())
            {
                if ((Offset - Forward * Along).Size() > 40)
                    continue;
                FHitResult Block;
                FCollisionQueryParams Trace;
                Trace.AddIgnoredActor(Character());
                if (!GetWorld()->LineTraceSingleByChannel(Block, Eye, Step.Point - Offset.GetSafeNormal() * 10,
                                                           ECC_Visibility, Trace))
                    return Id;
                continue;
            }
            Targets.Add(Step.Target);
            const int Original = Daily.Tasks.Find(Step.Target);
            if (!Actions.Contains(Step.Target) && (Original == INDEX_NONE || Story.Done[Original]))
                Actions.Add(Step.Target, Id);
        }
    if (Story.CanInvestigate())
    {
        Targets.Add(ClueId());
        if (ClueId() == Closet)
            Targets.Add(Closet + TEXT(".leaf"));
    }
    const FString Found = House->FindInspectable(Eye, Forward, Targets, Character());
    if (const auto *Id = Actions.Find(Found))
        return *Id;
    if (Found == Closet + TEXT(".leaf"))
        return Closet;
    if (!Found.IsEmpty())
        return Found;

    FHitResult Hit;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Character());
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Forward * 320, ECC_Visibility, Query) || !Hit.GetActor())
        return {};
    for (FName Tag : Hit.GetActor()->Tags)
    {
        const FString Id = Tag.ToString();
        if (Id == StoryBed || (Id.EndsWith(TEXT(".door")) && House->Props.Contains(Id)))
            return Id;
    }
    return {};
}

FString ASAGameMode::DayAction(const FString &Id) const
{
    if (Interrupted.Contains(Id)) return TEXT("Resume    ") + Content.Chores.FindChecked(Id);
    if (const auto *Job = Work.Find(Id)) return Job->Current().Hint;
    if (Id == TaskList) return TEXT("Read today's list");
    if (Id == BedsideJournal) return TEXT("Open the journal");
    if (Id == StoryPictureFrame) return TEXT("Straighten the picture");
    if (Id == FamilyPhoto) return TEXT("Look at the photograph");
    if (Id == Closet) return bClosetOpen ? TEXT("Look inside") : TEXT("Open the closet");
    if (Id == CopyList) return TEXT("Read the list");
    if (Id == StoryBed) return TEXT("Get into bed");
    if (Id.EndsWith(TEXT(".door")))
        return House->ShouldCloseDoor(Id) ? TEXT("Close door") : TEXT("Open door");
    return Content.Chores.FindRef(Id);
}

FString ASAGameMode::DayGuidance() const
{
    if (IsCarrying())
        return Work.FindChecked(Delivery).Current().Hint;
    if (Story.Day != SA::LastDay && !Story.List)
        return TEXT("Read the list on the bedside table.");
    if (!Story.HasMessage())
    {
        for (int I = 0; I < Today().Tasks.Num(); ++I)
        {
            if (Story.Done[I])
                continue;
            const FString &Id = Today().Tasks[I];
            if (Id == TEXT("kitchen.dishes") && Work.Contains(TEXT("clean.wash")) &&
                Work.FindChecked(TEXT("clean.wash")).Index == 0)
                return TEXT("Wash the dishes at the island sink.");
            if (const auto *Job = Work.Find(Id)) return Job->Current().Hint;
            if (Id == TEXT("kitchen.range")) return TEXT("Make breakfast at the stove downstairs.");
            if (Id == TEXT("porch.newspaper")) return TEXT("Bring in the mail from the front porch.");
            if (Id == TEXT("kitchen.dishes")) return TEXT("Put away the dishes in the kitchen sink.");
            if (Id == TEXT("kitchen.fridgeDoor")) return TEXT("Put away the groceries in the fridge.");
            return Content.Chores.FindChecked(Id);
        }
        if (bClosetOpen)
            return TEXT("Look inside the closet.");
        switch (Story.Day)
        {
        case 1: return TEXT("Straighten the picture in the front hall.");
        case 3: return TEXT("Look at the photograph beside the bed.");
        case 4: return TEXT("Check inside the bedroom closet.");
        case 5: return TEXT("Read the paper on the kitchen island.");
        case 6: return TEXT("Look for my train in the bedroom closet.");
        }
    }
    if (!Story.Messages)
        return TEXT("P    New message from Mara");
    if (!Story.Entry)
        return TEXT("Open the journal beside the family photograph.");
    return TEXT("Get into bed.");
}

void ASAGameMode::InteractDay(const FString &Id)
{
    if (Id.IsEmpty())
        return;
    auto *Player = Character();
    if (Id.EndsWith(TEXT(".door")))
    {
        House->ToggleDoor(Id, Player->GetActorLocation());
        Audio->Door();
        return;
    }
    if (Id == StoryBed)
    {
        if (!Story.CanSleep())
            return;
        Player->Reach(ESAAction::LieDown, House->BedInteractionLocation());
        Stage = ESAStage::HuntResult;
        PhaseRemaining = 1.8f;
        SleepProfile = Today().Profile;
        Persist();
        return;
    }
    if (Id == TaskList)
    {
        Story.List = true;
        View = ESAView::List;
        return;
    }
    if (Id == BedsideJournal)
    {
        if (Story.Messages)
        {
            Story.Entry = true;
            Save->Unlocked.AddUnique(FString::Printf(TEXT("story_day_%d"), Story.Day));
        }
        JournalIndex = Story.Day - 2 + int(Story.Entry);
        View = ESAView::Journal;
        return;
    }
    if (Story.CanInvestigate() && Id == ClueId())
    {
        if (!bFocused)
            return;
        if (Id == Closet && !bClosetOpen)
        {
            House->OpenCloset(Story.Day);
            Audio->Door();
            bClosetOpen = true;
            Feedback.Reset();
            return;
        }
        Story.Clue = true;
        Feedback.Reset();
        if (Id == FamilyPhoto)
            View = ESAView::Photo;
        if (Id == StoryPictureFrame)
        {
            House->StraightenPicture();
            Player->Reach(ESAAction::Switch, House->Props.FindChecked(Id)->GetActorLocation());
        }
        if (Id == CopyList)
            View = ESAView::Copy;
        if (Id == Closet)
        {
            View = Story.Day == 4 ? ESAView::Marks : ESAView::Room;
            Player->Camera->bUsePawnControlRotation = false;
            Player->Camera->SetAbsolute(true, true, false);
            if (View == ESAView::Marks)
            {
                Player->Camera->SetWorldLocationAndRotation({1259, -9, 474}, FRotator(-1, 90, 0));
                return;
            }
            // Looking through the opening uses the same dressed room as the final morning.
            House->DressReplacement();
            Player->Camera->SetWorldLocationAndRotation({1259, 3, 485}, FRotator(-4, -94, 0));
        }
        return;
    }
    if (Id == FamilyPhoto)
    {
        View = ESAView::Photo;
        return;
    }
    const int Index = Today().Tasks.Find(Id);
    if (!Story.List || Index == INDEX_NONE || Story.Done[Index])
        return;
    PutDownCup();
    if (PetAge >= 0 && Index == Daily.Tasks.Num() - 1)
    {
        House->PlayCat(Work.FindChecked(Id).Current(), 1, Player->GetActorLocation());
        PetAge = -1;
    }
    ActiveTask = Index;
    TaskTime = Interrupted.FindRef(Id);
    Interrupted.Remove(Id);
    Prompt.Reset();
    Player->Reach(ESAAction::Idle, {});
}

void ASAGameMode::CloseView()
{
    const ESAView Previous = View;
    if (IsInspectingCloset())
    {
        auto *Camera = Character()->Camera.Get();
        Camera->SetAbsolute(false, false, false);
        Camera->bUsePawnControlRotation = true;
        Camera->SetRelativeLocationAndRotation({0, 0, 77}, FRotator::ZeroRotator);
        House->Reset();
        House->DressDay(Story.Day, Story.HasChangedKitchen());
        if (Work.Contains(TEXT("clean.bed")) || Work.Contains(TEXT("clean.sheets")))
            House->ArrangeBed(true);
        for (int I = 0; I < Today().Tasks.Num(); ++I)
        {
            const FString &Id = Today().Tasks[I];
            if (Id == TEXT("kitchen.dishes") || Id == TEXT("porch.newspaper") || Id == TEXT("story.laundry"))
                House->Props.FindChecked(Id)->Visible(false);
        }
    }
    View = ESAView::None;
    if (Previous == ESAView::Journal && Story.Day == SA::LastDay && Story.Entry)
        BeginEnding();
}

void ASAGameMode::TogglePhone()
{
    if (Stage != ESAStage::Day)
        return;
    if (View == ESAView::Messages || View == ESAView::Calendar || View == ESAView::Email)
    {
        CloseView();
        return;
    }
    if (!CanMove())
        return;
    View = ESAView::Messages;
    MessageIndex = MessageCount() - 1;
    Story.Messages = Story.HasMessage();
    Audio->Transition();
}

void ASAGameMode::ChangeTab()
{
    if (Stage != ESAStage::Day)
        return;
    switch (View)
    {
    case ESAView::Messages: View = ESAView::Calendar; return;
    case ESAView::Calendar: View = ESAView::Email; return;
    case ESAView::Email: View = ESAView::Messages; return;
    default: return;
    }
}
