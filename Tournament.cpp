#include "Tournament.h"
#include <set>
#include <algorithm>
#include <numeric>

bool Tournament::start(std::vector<std::wstring> names) {
    if (names.size() != 2 && names.size() != 4 && names.size() != 8) {
        return false;
    }

    std::set<std::wstring> uniqueNames;
    for (auto& name : names) {
        // Убираем пробелы по краям. Имена должны быть заполнены и различаться.
        auto first = name.find_first_not_of(L" \t\r\n");
        if (first == std::wstring::npos) {
            return false;
        }
        name = name.substr(first, name.find_last_not_of(L" \t\r\n") - first + 1);
        if (name.size() > 18 || !uniqueNames.insert(name).second) {
            return false;
        }
    }

    players = names;
    wins.assign(names.size(), 0);
    places.assign(names.size(), 0);
    opponents.assign(names.size(), {});
    rounds.clear();
    for (int count = static_cast<int>(names.size()) / 2; count > 0; count /= 2) {
        // В нижних ветках сетки разыгрываются оставшиеся места.
        rounds.push_back(std::vector<Match>(names.size() / 2));
    }
    for (int i = 0; i < static_cast<int>(names.size()) / 2; ++i) {
        rounds[0][i] = {names[i * 2], names[i * 2 + 1], L""};
    }
    roundIndex = 0;
    matchIndex = 0;
    return true;
}

bool Tournament::started() const {
    return !rounds.empty();
}

bool Tournament::complete() const {
    return started() && roundIndex == static_cast<int>(rounds.size());
}

const Match& Tournament::current() const {
    // Вызывается только во время незавершённого турнира.
    return rounds.at(roundIndex).at(matchIndex);
}

bool Tournament::recordWinner(const std::wstring& name) {
    if (!started() || complete()) {
        return false;
    }
    Match& match = rounds[roundIndex][matchIndex];
    if (name != match.first && name != match.second) {
        return false;
    }
    match.winner = name;
    int winner = playerIndex(name);
    int loser = playerIndex(name == match.first ? match.second : match.first);
    ++wins[winner];
    opponents[winner].push_back(loser);
    opponents[loser].push_back(winner);

    if (roundIndex + 1 == static_cast<int>(rounds.size())) {
        // Последний раунд: отдельные матчи за 1–2, 3–4, 5–6, 7–8 места.
        places[winner] = matchIndex * 2 + 1;
        places[loser] = matchIndex * 2 + 2;
    } else {
        // Каждая ветка делится на верхнюю (победители) и нижнюю (проигравшие).
        int groupSize = static_cast<int>(players.size()) / 2 >> roundIndex;
        int groupStart = matchIndex / groupSize * groupSize;
        int nextIndex = groupStart + (matchIndex % groupSize) / 2;
        Match& upper = rounds[roundIndex + 1][nextIndex];
        Match& lower = rounds[roundIndex + 1][nextIndex + groupSize / 2];
        (matchIndex % 2 == 0 ? upper.first : upper.second) = name;
        (matchIndex % 2 == 0 ? lower.first : lower.second) = players[loser];
    }
    ++matchIndex;
    if (matchIndex == static_cast<int>(rounds[roundIndex].size())) {
        ++roundIndex;
        matchIndex = 0;
    }
    return true;
}

std::wstring Tournament::champion() const {
    return complete() ? standings()[0].name : L"";
}

const std::vector<std::vector<Match>>& Tournament::getRounds() const {
    return rounds;
}

int Tournament::currentRound() const { return roundIndex; }
int Tournament::currentMatch() const { return matchIndex; }

std::wstring Tournament::matchTitle(int round, int match) const {
    int range = static_cast<int>(players.size()) >> round;
    int groupSize = range / 2;
    int firstPlace = match / groupSize * range + 1;
    return L"Места " + std::to_wstring(firstPlace) + L"–" +
           std::to_wstring(firstPlace + range - 1);
}

int Tournament::playerIndex(const std::wstring& name) const {
    return static_cast<int>(std::find(players.begin(), players.end(), name) - players.begin());
}

int Tournament::opponentsScore(int player) const {
    int result = 0;
    for (int opponent : opponents[player]) result += wins[opponent];
    return result;
}

std::vector<Standing> Tournament::standings() const {
    std::vector<int> order(players.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [this](int a, int b) {
        if (places[a] != 0 && places[b] != 0) return places[a] < places[b];
        if (places[a] != places[b]) return places[a] != 0;
        return wins[a] > wins[b];
    });
    std::vector<Standing> table;
    for (int id : order) {
        table.push_back({players[id], wins[id], opponentsScore(id),
            places[id] == 0 ? L"\u2014" : std::to_wstring(places[id])});
    }
    return table;
}
