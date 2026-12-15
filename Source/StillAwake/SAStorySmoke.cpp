#include "SASmokeTest.h"
#include "SAGameMode.h"
#include "SACharacter.h"
#include "SAHouse.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool ASASmokeTest::UseStoryProp(const TCHAR *Id, FVector Position, FVector Point)
{
    Game->Character()->Place(Position, 0);
    AimAt(Point);
    Game->Tick(.6f);
    AimAt(Point);
    const FString Found = Game->InteractionTarget();
    if (Id != Found || !Game->CanMove())
    {
        Finish(false, FString::Printf(TEXT("Day %d expected %s at %s, found '%s'"), Game->Story.Day, Id,
                                      *Point.ToString(), *Found));
        return false;
    }
    Game->Interact();
    ++Checks;
    return true;
}

void ASASmokeTest::CheckStory()
{
    if (Game->Stage == ESAStage::Menu)
    {
        Game->Save->EndingSeen = false;
        Game->NewGame();
        if (Game->Story.Day != 1 || Game->Stage != ESAStage::Day || Game->Character()->GetActorLocation().Z < 420)
            Finish(false, TEXT("Story did not start in the bedroom"));
        return;
    }
    const int Day = Game->Story.Day;
    const auto &Props = Game->House->Props;
    const auto Check = [&](bool Valid, const TCHAR *Detail)
    {
        if (Valid)
            ++Checks;
        if (!Valid)
            Finish(false, FString::Printf(TEXT("Day %d / %s"), Day, Detail));
        return Valid;
    };
    const auto Picture = [&](const TCHAR *Label)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("nullrhi")))
            return;
        PendingImage = Label;
        Wait = .24f;
    };
    const FVector BesideBed(1222, -272, 432);
    const FVector Bed = Game->House->BedInteractionLocation();
    if (StoryTask != INDEX_NONE)
    {
        const auto &Id = Game->Today().Tasks[StoryTask];
        const auto *Job = Game->Work.Find(Id);
        if (Game->IsDoingTask())
        {
            const float Time = Game->GetTaskTime();
            const float Duration = Job ? Job->Current().Duration : 2.4f;
            if (Age - TaskStart > Duration + .6f || Game->Story.Done[StoryTask] || Game->CanMove())
            {
                Finish(false, TEXT("Chore stalled or unlocked during the animation: ") + Id);
                return;
            }
            const bool Bite = Id == TEXT("kitchen.range") && Time > 1.7f;
            FString Shot = Bite ? TEXT("task-bite") : TEXT("task-") + Id;
            if (WorkStep)
                Shot += FString::Printf(TEXT("-%d"), WorkStep + 1);
            if (Time > (Job ? Duration * .46f : (Id == TEXT("kitchen.range") ? 1.05f : .94f)) &&
                !TaskCaptures.Contains(Shot))
            {
                if (!Check(Game->House->RightHand.Weight > .2, TEXT("Chore has no hand motion")))
                    return;
                if (Job && Job->Current().Motion == ESAWork::Tub &&
                    !Check(Game->Character()->Body->Bounds.GetBox().IsInsideOrOn(Game->House->RightHand.Point),
                           TEXT("Tub scrubber grip is outside the player mesh bounds")))
                    return;
                if (Job && Job->Current().Motion == ESAWork::Wipe)
                {
                    auto *Root = Props.FindChecked(TEXT("clean.cloth"))->GetRootComponent();
                    if (!Check(Root->GetAttachParent() == Game->Character()->Body && !Root->GetAttachSocketName().IsNone(),
                               TEXT("Cloth is detached from the player hand")))
                        return;
                }
                TaskCaptures.Add(Shot);
                Capture(*Shot);
            }
            if (Job && FParse::Param(FCommandLine::Get(), TEXT("nullrhi")))
                Game->Tick(.12f);
            return;
        }
        if (Game->IsDozing())
        {
            if (!Check(Game->ClockMinutes > 8 * 60 + 37 && !Game->CanMove(), TEXT("Drowsiness failed to take time")))
                return;
            Game->Tick(1.55f);
        }
        const bool Last = !Job || WorkStep + 1 == Job->Steps.Num();
        if (Game->Story.CanInvestigate() && !Game->CanMove())
            Game->Tick(.6f);
        if (!Check(Game->Story.Done[StoryTask] == Last && Game->CanMove() && (!Job || Job->Index == WorkStep + 1),
                   *FString::Printf(TEXT("Incorrect chore step %s %d / complete %d / can move %d"), *Id, WorkStep,
                                    int(Game->Story.Done[StoryTask]), Game->CanMove())))
            return;
        StoryTask = INDEX_NONE;
        if (Id == TEXT("clean.sheets"))
        {
            if (!Check(Game->IsCarrying() == (!Last && Job->Current().NeedsHands()), TEXT("Incorrect bedding carry state")))
                return;
            const auto Motion = Job->Steps[WorkStep].Motion;
            if (Motion == ESAWork::DryLoad || Motion == ESAWork::LiftBasket || Last)
            {
                if (Last)
                {
                    Game->Character()->Place(BesideBed, 0);
                    AimAt(Bed);
                }
                Picture(Last ? TEXT("bedding-made") : (Motion == ESAWork::DryLoad ? TEXT("bedding-bundle") :
                        TEXT("bedding-basket")));
                return;
            }
        }
    }
    switch (StoryStep++)
    {
    case 0:
    {
        Game->Tick(1.1f);
        const FString PhotoName = Day == 9 ? TEXT("T_FamilyMorning") : Day >= 3 && Day <= 6 ? TEXT("T_FamilyLake") : TEXT("T_Family");
        if (!Check(Game->Stage == ESAStage::Day && !Game->Story.CanSleep() && Game->House->CurrentPhoto &&
                   Game->House->CurrentPhoto->GetName() == PhotoName &&
                   Props.FindChecked(TEXT("story.tiles"))->IsHidden() != Game->Story.HasChangedKitchen(),
                   TEXT("House, photograph or progression reset failed")))
            return;
        if (Day == 1)
        {
            Game->TogglePhone();
            Game->ChangeTab();
            Game->ChangeTab();
            if (!Check(Game->View == ESAView::Email && !Game->Story.Messages && !Game->CanMove(), TEXT("Phone bypassed story")))
                return;
            Game->Escape();
            if (!UseStoryProp(TEXT("story.journal"), {1373, -415, 432}, {1370, -551, 413}))
                return;
            Game->JournalPage(-1);
            if (!Check(Game->JournalIndex == -1 && !Game->Story.Entry, TEXT("Unwritten journal entry was visible")))
                return;
            Game->Escape();
            if (!UseStoryProp(TEXT("upstairs.master.bed"), BesideBed, Bed) ||
                !Check(Game->Stage == ESAStage::Day, TEXT("Early bedtime allowed")))
                return;
        }
        if (Day == 9)
        {
            StoryStep = 3;
            Picture(TEXT("story-09-wake"));
            return;
        }
        if (!UseStoryProp(TEXT("story.list"), {1078, -420, 432}, {1090, -550, 411}) ||
            !Check(Game->View == ESAView::List && !Game->CanMove(), TEXT("List did not open")))
            return;
        if (Day == 1)
            Picture(TEXT("story-01-list"));
        if (Day == 5)
            Picture(TEXT("story-05-list"));
        return;
    }
    case 1:
    {
        if (Game->View == ESAView::List)
        {
            Game->Escape();
            if (Day == 1 && (!UseStoryProp(TEXT("painting.397"), {380, 5, 90}, {397, -101, 145}) ||
                !Check(Game->Story.Clue && !Game->Story.HasMessage(), TEXT("Picture did not gate the day"))))
                return;
            if (Day == 1)
            {
                auto *Mug = Props.FindChecked(TEXT("story.mug")).Get();
                const FVector Start = Mug->GetActorLocation();
                Game->Character()->Place({812, -96, 90}, -90);
                Game->Tick(.82f);
                if (!Check(Game->HasMug() && Game->House->RightHand.Tool == Mug, TEXT("Kitchen habit did not pick up the cup")))
                    return;
                Game->SecondaryAction();
                if (!Check(!Game->HasMug() && !Start.Equals(Mug->GetActorLocation()), TEXT("Cup stayed in hand or returned to the island")))
                    return;
            }
            if (Day == 5 && !Check(Game->Story.Done[1] && Game->Story.Done[2] && Props.FindChecked(TEXT("kitchen.dishes"))->IsHidden(),
                                  TEXT("Unperformed chores were not crossed out")))
                return;
        }
        for (int I = 0; I < Game->Today().Tasks.Num(); ++I)
        {
            if (Game->Story.Done[I])
                continue;
            const auto &Id = Game->Today().Tasks[I];
            const auto *Job = Game->Work.Find(Id);
            WorkStep = Job ? Job->Index : 0;
            FVector Point = Job ? Job->Current().Point : Props.FindChecked(Id)->GetComponentsBoundingBox(true).GetCenter();
            FVector Position = Job ? Job->Current().Stand : FVector(Point.X, Point.Y + 130, 90);
            if (Id == TEXT("story.plant")) Position = {363, -40, 90};
            if (Id == TEXT("porch.newspaper")) Position = {-95, 0, 90};
            if (Id == TEXT("story.laundry") || Id == TEXT("upstairs.master.dresser")) Position = {1071, -89, 432};
            if (!UseStoryProp(*Id, Position, Point) ||
                !Check(Game->IsDoingTask() && !Game->Story.Done[I], TEXT("Chore skipped its animation")))
                return;
            if (Day == 1 && I == 0)
            {
                Game->Interact();
                Game->TogglePhone();
                Game->Escape();
                Game->Tick(3);
                if (!Check(Game->Stage == ESAStage::Paused && Game->IsDoingTask() && !Game->Story.Done[I] &&
                           Game->View == ESAView::None, TEXT("Chore advanced while paused or opened the phone")))
                    return;
                Game->Escape();
                Game->Tick(.42f);
                Game->SecondaryAction();
                if (!Check(!Game->IsDoingTask() && Game->CanMove() && !Game->Story.Done[I],
                           TEXT("Interrupted chore was completed or blocked movement")) ||
                    !UseStoryProp(*Id, Position, Point) ||
                    !Check(Game->IsDoingTask() && Game->GetTaskTime() >= .41f, TEXT("Chore lost partial progress")))
                    return;
            }
            if (Id == TEXT("clean.cup"))
            {
                Game->Tick(.65f);
                Game->SecondaryAction();
                if (!Check(!Game->Story.Done[I] && !Props.FindChecked(TEXT("day.spill"))->IsHidden(),
                           TEXT("Stopping the repair erased the spill")) ||
                    !UseStoryProp(*Id, Position, Point))
                    return;
            }
            StoryTask = I;
            TaskStart = Age;
            StoryStep = 1;
            return;
        }
        if ((Day == 3 || Day == 7) &&
            !Check(Props.FindChecked(TEXT("day.mara"))->IsHidden() &&
                   Props.FindChecked(TEXT("foyer.book"))->GetActorLocation().X < 280,
                   TEXT("Mara did not move the book and leave")))
            return;
        if (Day == 1 || Day == 3 || Day == 5)
        {
            Game->Character()->Place(Day == 5 ? FVector(1250, -133, 90) : FVector(936, 84, 90), -90);
            AimAt({900, -238, 105});
            Picture(Day == 1 ? TEXT("story-01-kitchen") : Day == 3 ? TEXT("story-03-kitchen") : TEXT("story-05-kitchen"));
        }
        if (Day == 2)
        {
            Game->Character()->Place(ASAHouse::PorchStart(), 180);
            AimAt({-1500, 0, 140});
            Picture(TEXT("outside-morning"));
        }
        if (Day == 4)
        {
            Game->Character()->Place({1320, 173, 432}, 90);
            AimAt({1460, 1740, 290});
            Picture(TEXT("outside-balcony"));
        }
        if (Day == 6)
        {
            Game->Character()->Place({541, -351, 90}, -90);
            AimAt({761, -1500, 184});
            Picture(TEXT("outside-window"));
        }
        return;
    }
    case 2:
    {
        if (Day == 3 && !UseStoryProp(TEXT("upstairs.master.photo"), {1350, -405, 432}, {1342, -550, 422}))
            return;
        if (Day == 4 || Day == 6)
        {
            if (!UseStoryProp(TEXT("upstairs.master.wardrobe"), {1259, -123, 432}, {1259, 52, 471}) ||
                !Check(!Game->Story.HasMessage() && Game->CanMove(), TEXT("Opening the closet skipped the inspection")) ||
                !UseStoryProp(TEXT("upstairs.master.wardrobe"), {1259, -123, 432}, {1259, 52, 471}))
                return;
        }
        if (Day == 5 && !UseStoryProp(TEXT("story.copy"), {824, -56, 90}, Props.FindChecked(TEXT("story.copy"))->GetActorLocation()))
            return;
        if (!Check(Game->Story.HasMessage() && !Game->Story.CanSleep(), TEXT("Clue did not unlock Mara")))
            return;
        if (Day == 3) Picture(TEXT("story-03-photo"));
        if (Day == 4) Picture(TEXT("story-04-marks"));
        if (Day == 5) Picture(TEXT("story-05-copy"));
        if (Day == 6) Picture(TEXT("story-06-room"));
        return;
    }
    case 3:
        if ((Day == 4 || Day == 6) &&
            !Check(Game->IsInspectingCloset() && Game->Character()->Camera->GetForwardVector().Y *
                   (Day == 4 ? 1 : -1) > .95, TEXT("Inspection camera turned away from the closet evidence")))
            return;
        if (Game->View != ESAView::None)
            Game->Escape();
        Game->TogglePhone();
        if (!Check(Game->View == ESAView::Messages && Game->MessageIndex == Day - 1 && Game->Story.Messages,
                   TEXT("Latest message unavailable")))
            return;
        if (Day == 3) Picture(TEXT("story-03-phone"));
        if (Day == 9) Picture(TEXT("story-09-phone"));
        return;
    case 4:
        Game->Escape();
        if (!UseStoryProp(TEXT("story.journal"), {1373, -415, 432}, {1370, -551, 413}) ||
            !Check(Game->View == ESAView::Journal && Game->JournalIndex == Day - 1, TEXT("Bedside entry unavailable")))
            return;
        Game->JournalPage(-1);
        if (!Check(Game->JournalIndex == FMath::Max(0, Day - 2), TEXT("Could not revisit previous entry")))
            return;
        Game->JournalPage(1);
        if (Day == 6) Picture(TEXT("story-06-entry"));
        if (Day == 9) Picture(TEXT("story-09-entry"));
        return;
    case 5:
        Game->Escape();
        if (Day == SA::LastDay)
        {
            if (!Check(Game->Stage == ESAStage::Ending && Game->Save->EndingSeen, TEXT("Missing fixed ending")))
                return;
            Picture(TEXT("story-09-ending"));
            return;
        }
        if (!UseStoryProp(TEXT("upstairs.master.bed"), BesideBed, Bed))
            return;
        Game->Tick(2);
        if (!Check(Game->Stage == ESAStage::Sleep, TEXT("Bedtime did not start")))
            return;
        if (Day == 2)
        {
            Game->Tick(30);
            if (!Check(Game->Stage == ESAStage::SleepFailed, TEXT("Missed first challenge did not fail")))
                return;
            Game->RetrySleep();
            if (!Check(Game->Stage == ESAStage::Sleep && Game->Story.CanSleep() && Game->Story.Day == Day,
                       TEXT("Retry lost daily progress")))
                return;
        }
        if (Day == 1 || Day == 8)
            Game->Interact();
        if (Day == 8)
        {
            Picture(TEXT("story-08-lamp"));
            return;
        }
        Game->Tick(Day == 3 ? 3.f : .64f / Game->Today().Profile.ClosetAdvanceRate);
        if (Day == 1) Picture(TEXT("story-01-lesson"));
        if (Day == 3) Picture(TEXT("story-03-reflection"));
        if (Day == 7) Picture(TEXT("story-07-closet"));
        return;
    case 6:
    {
        if (Day == SA::LastDay)
        {
            for (const auto &Chore : Game->Content.Chores)
                if (!Chore.Key.StartsWith(TEXT("clean.")) &&
                    !Check(TaskCaptures.Contains(TEXT("task-") + Chore.Key), TEXT("Missing checklist animation")))
                    return;
            for (int I = 0; I < SA::RegularCount; ++I)
                if (!Check(TaskCaptures.Contains(FString(TEXT("task-")) + GetChoreId(SA::Chore(I))),
                           TEXT("Missing weekly chore")))
                    return;
            const auto *Saved = Cast<USASaveGame>(UGameplayStatics::LoadGameFromSlot(Game->SaveSlot(), 0));
            if (!Check(Saved && Saved->EndingSeen && Saved->Unlocked.Contains(TEXT("story_day_9")),
                       TEXT("Ending or journal did not persist")))
                return;
            bStoryChecked = true;
            Game->Title();
            if (FParse::Param(FCommandLine::Get(), TEXT("StoryOnly")))
                Finish(true, TEXT("Nine mornings, eight sleeps, retry, phone, journal, fixed ending and save reload"));
            return;
        }
        for (int I = 0; I < 3000 && Game->Stage == ESAStage::Sleep; ++I)
        {
            auto &Sleep = Game->Sleep;
            auto CaptureOnce = [&](const TCHAR *Label)
            {
                if (TaskCaptures.Contains(Label))
                    return false;
                TaskCaptures.Add(Label);
                StoryStep = 6;
                Picture(Label);
                return true;
            };
            if (Sleep.Hands() > .52 && !Sleep.IsCovered() && CaptureOnce(TEXT("night-hands")))
                return;
            if (Sleep.HasCat() && Sleep.IsCovered())
                Game->SecondaryAction();
            if (Sleep.HasCat())
            {
                if (CaptureOnce(TEXT("night-cat")))
                    return;
                Game->Interact();
            }
            if (Sleep.IsCovered() && (Sleep.Anxiety() < .12 || Sleep.TVStage() >= 2))
                Game->SecondaryAction();
            if (!Sleep.IsCovered() && Sleep.Anxiety() > .62 && !Sleep.TVStage())
                Game->SecondaryAction();
            if ((!Sleep.IsLampOn() && Sleep.Closet() >= .7) || (Sleep.IsLampOn() && Sleep.Closet() <= .08))
                Game->Interact();
            if (Sleep.HasTV())
            {
                const bool Inspect = Sleep.TVStage() > 0 && (Day != 5 || Sleep.TVStage() >= 2 ||
                                     TaskCaptures.Contains(TEXT("night-tv")));
                AimAt(Props.FindChecked(Inspect ? TEXT("sleep.tv") : TEXT("upstairs.master.wardrobe"))->GetActorLocation());
                if (Inspect && Day == 5 && CaptureOnce(TEXT("night-tv")))
                    return;
            }
            Game->Tick(.05f);
            if (Sleep.IsCovered() && CaptureOnce(Sleep.IsLampOn() ? TEXT("night-covered-lit") : TEXT("night-covered-dark")))
                return;
        }
        if (!Check(Game->Stage == ESAStage::Dawn, TEXT("Lamp response failed to reach dawn")))
            return;
        Game->Tick(3);
        if (!Check(Game->Stage == ESAStage::Day && Game->Story.Day == Day + 1, TEXT("Dawn skipped a day")))
            return;
        StoryStep = 0;
        return;
    }
    }
}
