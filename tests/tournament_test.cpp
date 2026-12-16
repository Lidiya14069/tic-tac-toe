#include "Tournament.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <set>

int completed = 0;

// Проверяем весь турнир при каждом возможном исходе каждого матча.
void check(Tournament tournament, int count, int roundCount,
           std::map<std::wstring, int> wins = {},
           std::map<std::wstring, int> games = {},
           std::set<std::pair<std::wstring, std::wstring>> meetings = {}) {
    if (tournament.complete()) {
        auto table = tournament.standings();
        assert(static_cast<int>(table.size()) == count);
        assert(table[0].place == L"1");
        assert(table[0].name == tournament.champion());
        assert(table[0].wins == roundCount);
        int sum = 0;
        for (const auto& row : table) {
            assert(row.wins == wins[row.name]);
            assert(!row.place.empty());
            int opponentsScore = 0;
            for (const auto& pair : meetings) {
                if (pair.first == row.name) opponentsScore += wins[pair.second];
                if (pair.second == row.name) opponentsScore += wins[pair.first];
            }
            assert(row.opponentsWins == opponentsScore);
            sum += row.wins;
            assert(games[row.name] == roundCount);
        }
        int expected = count / 2 * roundCount;
        assert(sum == expected);
        std::map<std::wstring, int> finalPlaces;
        const auto& finals = tournament.getRounds().back();
        for (int i = 0; i < count / 2; ++i) {
            const Match& match = finals[i];
            finalPlaces[match.winner] = i * 2 + 1;
            finalPlaces[match.winner == match.first ? match.second : match.first] = i * 2 + 2;
        }
        for (int i = 0; i < count; ++i) {
            assert(table[i].place == std::to_wstring(i + 1));
            assert(finalPlaces[table[i].name] == i + 1);
        }
        assert(!tournament.recordWinner(L"nobody"));
        ++completed;
        return;
    }

    const auto match = tournament.current();
    assert(!match.first.empty() && !match.second.empty());
    assert(match.first != match.second && match.winner.empty());
    auto pair = std::minmax(match.first, match.second);
    assert(meetings.insert({pair.first, pair.second}).second);
    ++games[match.first];
    ++games[match.second];
    assert(!tournament.recordWinner(L"nobody"));
    for (const auto& winner : {match.first, match.second}) {
        Tournament next = tournament;
        auto nextWins = wins;
        ++nextWins[winner];
        assert(next.recordWinner(winner));
        check(next, count, roundCount, nextWins, games, meetings);
    }
}

int main() {
    Tournament empty;
    assert(!empty.started() && !empty.complete());
    assert(empty.champion().empty() && empty.standings().empty());
    assert(!empty.recordWinner(L"A"));
    assert(!empty.start({L"A", L"B", L"C"}));
    assert(!empty.start({L"A", L" A "}));
    assert(!empty.start({L"A", L"   "}));
    assert(!empty.start({L"A", std::wstring(19, L'B')}));
    assert(empty.start({L" Аня ", L"Борис"}));
    assert(empty.current().first == L"Аня");
    assert(!empty.start({L"", L"B"}));
    assert(empty.current().first == L"Аня");
    assert(empty.recordWinner(L"Борис"));
    assert(empty.complete() && empty.champion() == L"Борис");

    Tournament placement;
    assert(placement.start({L"A", L"B", L"C", L"D", L"E", L"F", L"G", L"H"}));
    for (const auto& row : placement.standings()) assert(row.place == L"—");
    for (int i = 0; i < 12; ++i) {
        assert(!placement.complete());
        std::wstring winner = placement.current().first;
        assert(placement.recordWinner(winner));
        assert(placement.complete() == (i == 11));
    }
    const std::vector<std::wstring> expectedPlaces = {L"A", L"E", L"C", L"G", L"B", L"F", L"D", L"H"};
    auto placementTable = placement.standings();
    for (int i = 0; i < 8; ++i) assert(placementTable[i].name == expectedPlaces[i]);
    // У пятого места больше побед, чем у четвёртого: сортировка по победам неверна.
    assert(placementTable[4].wins > placementTable[3].wins);

    for (int count : {2, 4, 8}) {
        std::vector<std::wstring> names;
        for (int i = 0; i < count; ++i) names.push_back(L"Player " + std::to_wstring(i + 1));
        Tournament tournament;
        assert(tournament.start(names));
        int rounds = count == 8 ? 3 : (count == 4 ? 2 : 1);
        int before = completed;
        check(tournament, count, rounds);
        assert(tournament.start(names));
        for (const auto& row : tournament.standings()) assert(row.wins == 0);
        std::cout << "Knockout "
                  << count << ": " << completed - before << " outcomes OK\n";
    }
    std::cout << "Validation, restarts, pairings and standings: OK\n";
}
