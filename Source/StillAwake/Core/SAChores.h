#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace SA
{
enum class Chore
{
    Wash, Wipe, Dinner, Bed, SpotSweep, Sweep, SpotVacuum, Vacuum, Bathroom, Trash, Sheets, Dust, Tub,
    HandVacuum, Fixtures, Machines, Baseboards, Furniture, Fridge, Count
};

constexpr int RegularCount = int(Chore::HandVacuum);
constexpr int ChoreCount = int(Chore::Count);

struct Assignment
{
    Chore Job;
    int Location;
    bool operator==(const Assignment &) const = default;
};

// The final morning is reserved for the ending. Day eight starts a second, partial week.
using Rotation = std::array<std::vector<Assignment>, 8>;

inline Rotation PlanChores(uint32_t Seed)
{
    std::mt19937 Random(Seed);
    auto Shuffle = [&](auto &Items)
    {
        for (int I = int(Items.size()) - 1; I > 0; --I)
            std::swap(Items[I], Items[Random() % (I + 1)]);
    };
    std::array<Chore, RegularCount> Regular;
    std::array<Chore, ChoreCount - RegularCount> Extras;
    for (int I = 0; I < ChoreCount; ++I)
    {
        if (I < RegularCount)
        {
            Regular[I] = Chore(I);
            continue;
        }
        Extras[I - RegularCount] = Chore(I);
    }
    Shuffle(Regular);
    Shuffle(Extras);
    Rotation Plan;
    const int Start = Random() % 7;
    auto Conflicts = [&](int Day, Chore Job)
    {
        const Chore Other = Job == Chore::Bed ? Chore::Sheets : Chore::Bed;
        return (Job == Chore::Bed || Job == Chore::Sheets) &&
               std::any_of(Plan[Day].begin(), Plan[Day].end(), [Other](Assignment A) { return A.Job == Other; });
    };
    // Pair slots three days apart. Put the two bedding jobs on separate days.
    for (int I = 0; I < RegularCount; ++I)
    {
        const Chore Job = Regular[I];
        int Day = (I + Start) % 7;
        while (Conflicts(Day, Job) || Conflicts((Day + 3) % 7, Job))
            Day = (Day + 1) % 7;
        const int Place = Random() % 4;
        Plan[Day].push_back({Job, Place});
        Plan[(Day + 3) % 7].push_back({Job, (Place + 1 + int(Random() % 3)) % 4});
    }
    const auto Lightest = std::min_element(Plan.begin(), Plan.begin() + 7,
        [](const auto &A, const auto &B) { return A.size() < B.size(); });
    Lightest->push_back({Extras[0], 0});
    Shuffle(Regular);
    for (Chore Job : Regular)
    {
        if (!Conflicts(7, Job))
            Plan[7].push_back({Job, int(Random() % 4)});
        if (Plan[7].size() == 3)
            break;
    }
    Plan[7].push_back({Extras[1], 0});
    return Plan;
}
}
