#pragma once
#include <algorithm>
#include <vector>

namespace SA
{
inline constexpr int LastDay = 9;

struct Story
{
    int Day = 0;
    bool List = false, Clue = false, Messages = false, Entry = false;
    std::vector<bool> Done;

    void Begin(int Number, int Tasks)
    {
        Day = Number;
        Done.assign(Tasks, false);
        List = Messages = Entry = false;
        Clue = Day == 2 || Day == 7 || Day == 8 || Day == LastDay;
    }

    bool HasFinishedChores() const
    {
        return List && std::find(Done.begin(), Done.end(), false) == Done.end();
    }

    bool CanInvestigate() const { return !Clue && (Day == 1 ? List : HasFinishedChores()); }
    bool HasMessage() const { return Day == LastDay || (Clue && HasFinishedChores()); }
    bool CanSleep() const { return Day < LastDay && HasMessage() && Messages && Entry; }
    bool HasChangedKitchen() const { return (Day >= 3 && Day <= 6) || Day == LastDay; }
};
}
