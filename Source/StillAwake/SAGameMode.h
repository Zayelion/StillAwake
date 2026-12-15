#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SAData.h"
#include "SABuildInfo.h"
#include "Core/SACycleRules.h"
#include "Core/SAStory.h"
#include "SAChores.h"
#include "SAGameMode.generated.h"
class ASAHouse;
class ASACharacter;
class ASAProp;
class ASAShadowEyes;
class USAAudio;
enum class ESAStage
{
    PlayerNote,
    Menu,
    Day,
    Dawn,
    Hunt,
    HuntResult,
    Sleep,
    SleepFailed,
    Paused,
    Ending,
    Error
};
enum class ESAView { None, List, Messages, Calendar, Email, Journal, Photo, Copy, Marks, Room };
UCLASS()
class STILLAWAKE_API ASAGameMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ASAGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TObjectPtr<ASAHouse> House;
    UPROPERTY() TObjectPtr<USASaveGame> Save;
    UPROPERTY() TObjectPtr<USAAudio> Audio;
    FSAContent Content;
    FSABuildInfo BuildInfo;
    SA::Hunt Hunt;
    SA::Sleep Sleep;
    SA::HuntResult HuntResult;
    SA::Story Story;
    ESAView View = ESAView::None;
    int MessageIndex = 0;
    int MessageCount() const { return Story.Day - 1 + int(Story.HasMessage()); }
    const FSADay &Today() const { return Daily; }
    TMap<FString, FSAChore> Work;
    FString GetTaskLabel(const FString &Id) const;
    bool IsCarrying() const { return !Delivery.IsEmpty(); }
    bool IsInspectingCloset() const { return View == ESAView::Marks || View == ESAView::Room; }
    void TogglePhone();
    void ChangeTab();
    void StartInspections();
    float Fade = 0;
    ESAStage Stage = ESAStage::PlayerNote, BeforePause = ESAStage::Hunt;
    bool bSettings = false, bJournal = false, bNewspaper = false;
    float EndingAge = 0;
    int JournalIndex = 0, Cycle = 0;
    FString Feedback, Failure, Prompt, Caption;
    bool IsDoingTask() const { return ActiveTask != INDEX_NONE; }
    float GetTaskTime() const { return TaskTime; }
    bool CanMove() const
    {
        return (Stage == ESAStage::Hunt || Stage == ESAStage::Day) && !bJournal && !bNewspaper && !bSettings &&
               View == ESAView::None && FocusTime <= 0 && !IsDoingTask() && (Stage != ESAStage::Day || !IsDozing());
    }
    bool CanLook() const { return CanMove() || Stage == ESAStage::Sleep; }
    bool RouteComplete() const;
    void NewGame();
    void Restart();
    void RetrySleep();
    void SecondaryAction();
    int ClockMinutes = 480;
    FString TimeNote;
    double TimeShade = 0;
    bool IsDozing() const { return bFadeTime && TimeLeft > 1.6; }
    bool HasMug() const { return MugAge > 0; }
    void AcknowledgeNote();
    void Title();
    void TogglePause();
    void Escape();
    void Settings();
    void CloseSettings();
    void QuitGame();
    void ObserveMovement(const FVector &Position);
    void Interact();
    FString InteractionTarget(FVector *StickerPoint = nullptr) const;
    static FString NewspaperText();
    void JournalPage(int Direction);
    void ApplySettings();
    void Persist();
    void ApplyAnomaly(int Index);
    FString Guidance() const;
    TArray<FSAStory> UnlockedStories() const;
    FString SaveSlot() const;
    ASACharacter *Character() const;

  private:
    UPROPERTY() TObjectPtr<ASAShadowEyes> ShadowEyes;
    TSet<FString> Inspectables;
    uint32 VisitedCheckpoints = 0;
    float PhaseRemaining = 0, FeedbackRemaining = 0;
    SA::SleepProfile SleepProfile;
    uint32 RunSeed = 1926;
    float AttackTime = 0;
    TMap<FString, float> Interrupted;
    bool bFadeTime = false, bMovedCup = false, bLostTime = false, bFocusedTime = false;
    double MugAge = 0, VisitAge = 0, PetAge = 0, TimeLeft = 0, MinuteFraction = 0, WorkSeconds = 0;
    FVector CupStart;
    void BeginRoutines();
    void UpdateRoutines(float Delta);
    void FinishRoutine(const FString &Id);
    void PutDownCup();
    void SkipTime(int Minutes, const TCHAR *Note, bool FadeOut = true);
    float FocusTime = 0;
    int ActiveTask = INDEX_NONE;
    FSADay Daily;
    SA::Rotation Rotation;
    FString Delivery;
    float TaskTime = 0;
    bool bFocused = false, bClosetOpen = false;
    void BeginDay(int Number);
    void UpdateDay(float Delta);
    void CloseView();
    void InteractDay(const FString &Id);
    FString FindStoryTarget(const FVector &Eye, const FVector &Forward) const;
    FString ClueId() const;
    FString DayGuidance() const;
    FString DayAction(const FString &Id) const;
    void BeginHunt();
    void FinishHunt();
    void BeginSleep();
    void UpdateSleep(float Delta);
    void UpdateShadowEyes(float Delta);
    void UpdateHuntPrompt();
    void CaptureMouse(bool Capture);
    void BeginEnding();
    void UnlockStory(int CompletedCycles);
};
