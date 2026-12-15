#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace SA
{
inline constexpr int CycleCount = 3;

enum class SleepDifficulty
{
    Gentle,
    Manageable,
    Pressured,
    Severe,
    Extreme
};

inline SleepDifficulty SelectSleepDifficulty(double Performance)
{
    if (Performance >= 85)
        return SleepDifficulty::Gentle;
    if (Performance >= 65)
        return SleepDifficulty::Manageable;
    if (Performance >= 45)
        return SleepDifficulty::Pressured;
    if (Performance >= 25)
        return SleepDifficulty::Severe;
    return SleepDifficulty::Extreme;
}

struct HuntResult
{
    int Correct = 0, Missed = 0, FalsePositives = 0;
    double Raw = 0, Performance = 0;
    SleepDifficulty Difficulty = SleepDifficulty::Extreme;
};

enum class Judgment
{
    Rejected,
    Correct,
    FalsePositive
};

class Hunt
{
  public:
    void Reset(const std::vector<bool> &ActiveTargets)
    {
        Active = ActiveTargets;
        Marked.assign(Active.size(), false);
        Correct = 0;
        FalsePositives = 0;
    }

    Judgment Mark(int TargetIndex)
    {
        if (!Contains(TargetIndex) || Marked[TargetIndex])
            return Judgment::Rejected;
        Marked[TargetIndex] = true;
        if (Active[TargetIndex])
        {
            ++Correct;
            return Judgment::Correct;
        }
        ++FalsePositives;
        return Judgment::FalsePositive;
    }

    bool IsMarked(int TargetIndex) const
    {
        return Contains(TargetIndex) && Marked[TargetIndex];
    }

    HuntResult Result(double EmptyPerformance = 65) const
    {
        const int Total = static_cast<int>(std::count(Active.begin(), Active.end(), true));
        const int Missed = Total - Correct;
        const double Raw = Correct - 0.5 * Missed - FalsePositives;
        const double Performance = Total > 0 ? 100 * (Raw + 0.5 * Total) / (1.5 * Total) : EmptyPerformance;
        const double Clamped = std::clamp(Performance, 0.0, 100.0);
        return {Correct, Missed, FalsePositives, Raw, Clamped, SelectSleepDifficulty(Clamped)};
    }

  private:
    bool Contains(int TargetIndex) const
    {
        return TargetIndex >= 0 && static_cast<std::size_t>(TargetIndex) < Active.size();
    }

    std::vector<bool> Active, Marked;
    int Correct = 0, FalsePositives = 0;
};

struct SleepProfile
{
    double AnxietyRiseRate = .10, AnxietyRecoveryRate = .14;
    double ClosetAdvanceRate = .115, ClosetRetreatRate = .22;
    double AnxietyFailureThreshold = 1, ClosetFailureThreshold = 1;
    double WarningSeconds = 1.8, SleepDuration = 18;
};

enum class SleepOutcome { InProgress, Anxiety, Presence, Asleep, Television };

class Sleep
{
  public:
    void Reset(const SleepProfile &NewProfile, int Night = 0, unsigned Seed = 1926, int Grade = 0)
    {
        Profile = NewProfile;
        StoryNight = Night;
        Difficulty = Night ? std::clamp(Night - 2, 0, 6) : Grade;
        Random.seed(Seed ^ (Night * 7919u));
        State = SleepOutcome::InProgress;
        Lamp = Night == 1 || Night == 8;
        Covered = Cat = Moving = false;
        Distress = .15;
        Rest = Opening = Fingers = Neglect = Gaze = Pending = Quiet = 0;
        Stage = 0;
    }

    void ToggleLamp()
    {
        if (State != SleepOutcome::InProgress || Cat)
            return;
        Lamp = !Lamp;
        if (Lamp && Fingers > 0)
        {
            Cat = (Random() & 1) != 0;
            Fingers = 0;
        }
    }

    void Shoo()
    {
        if (!Covered && State == SleepOutcome::InProgress)
            Cat = false;
    }

    void ToggleCovers()
    {
        if (State != SleepOutcome::InProgress)
            return;
        Covered = !Covered;
        if (!Covered && Escaped())
            State = SleepOutcome::Television;
    }

    // Resolve opportunities at the same cadence on a slow frame and a fast one.
    void Advance(double Seconds, bool FacingTV = false)
    {
        if (State != SleepOutcome::InProgress || !std::isfinite(Seconds) || Seconds <= 0)
            return;
        Pending += Seconds;
        while (Pending + 1.e-10 >= Tick && State == SleepOutcome::InProgress)
        {
            Pending -= Tick;
            Update(FacingTV && !Covered);
        }
    }

    bool IsLampOn() const { return Lamp; }
    bool IsCovered() const { return Covered; }
    bool HasCat() const { return Cat; }
    bool HasTV() const { return !StoryNight || StoryNight >= 5; }
    bool Escaped() const { return Stage == 4; }
    bool IsWarning() const { return Opening >= 1 - Profile.WarningSeconds * Rate(); }
    double Anxiety() const { return Distress; }
    double Closet() const { return Opening; }
    double Hands() const { return Fingers; }
    int TVStage() const { return Stage; }
    double Progress() const { return Rest / Profile.SleepDuration; }
    SleepOutcome Outcome() const { return State; }
    double OpportunityRate() const { return .48 + .24 * Difficulty; }

  private:
    static constexpr double Tick = 1. / 60;
    SleepProfile Profile;
    SleepOutcome State = SleepOutcome::InProgress;
    std::mt19937 Random;
    int StoryNight = 0, Difficulty = 0, Stage = 0;
    double Pending = 0, Rest = 0, Opening = 0, Distress = .15, Fingers = 0, Neglect = 0, Gaze = 0, Quiet = 0;
    bool Lamp = false, Moving = false, Covered = false, Cat = false;

    double Rate() const { return Profile.ClosetAdvanceRate / Profile.ClosetFailureThreshold; }

    bool Roll(double Weight)
    {
        return Random() < (1 - std::exp(-OpportunityRate() * Weight * Tick)) * (double(Random.max()) + 1);
    }

    void WatchTV(bool Watching)
    {
        if (!HasTV())
            return;
        if (Watching && Escaped())
        {
            State = SleepOutcome::Television;
            return;
        }
        if (Escaped())
            return;
        if (Watching)
        {
            Gaze += Tick;
            if (Gaze >= .35)
            {
                Neglect = 0;
                Stage = std::max(0, Stage - 1);
                Gaze = 0;
            }
            return;
        }
        Gaze = 0;
        Neglect += Tick;
        if (Neglect >= 2.65 - .17 * Difficulty && Roll(1.3))
        {
            ++Stage;
            Neglect = 0;
        }
    }

    void Update(bool Watching)
    {
        WatchTV(Watching);
        if (State != SleepOutcome::InProgress)
            return;
        if (Lamp)
        {
            Quiet = 0;
            Opening = std::max(0., Opening - Tick * Profile.ClosetRetreatRate / Profile.ClosetFailureThreshold);
            if (!Opening)
                Moving = false;
        }
        if (!Lamp)
        {
            Quiet += Tick;
            if (!Moving && (Roll(1) || Quiet >= 2.15))
                Moving = true;
            if (Moving)
                Opening = std::min(1., Opening + Tick * Rate());
            if (StoryNight != 1 && StoryNight != 2 && (Fingers > 0 || Roll(.35)))
                Fingers = std::min(1., Fingers + Tick * (.21 + Difficulty * .03));
            Rest = std::min(Profile.SleepDuration, Rest + Tick);
        }
        const double Exposure = .024 * Difficulty + .035 * Fingers;
        const double Change = (Lamp ? Profile.AnxietyRiseRate : -Profile.AnxietyRecoveryRate) /
                              Profile.AnxietyFailureThreshold;
        Distress = std::clamp(Distress + Tick * (Covered ? -.31 : Change + Exposure), 0., 1.);
        if (Distress >= 1)
        {
            State = SleepOutcome::Anxiety;
            return;
        }
        if (Opening >= 1)
        {
            State = SleepOutcome::Presence;
            return;
        }
        if (Rest + 1.e-9 >= Profile.SleepDuration)
        {
            Rest = Profile.SleepDuration;
            State = SleepOutcome::Asleep;
        }
    }
};
} // namespace SA
