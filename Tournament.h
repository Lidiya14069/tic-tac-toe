#pragma once
#include <string>
#include <vector>

struct Match {
    std::wstring first;
    std::wstring second;
    std::wstring winner;
};

struct Standing {
    std::wstring name;
    int wins;
    int opponentsWins;
    std::wstring place;
};

// Турнир на выбывание с матчами за все места, без привязки к окнам.
class Tournament {
private:
    std::vector<std::vector<Match>> rounds;
    int roundIndex = 0;
    int matchIndex = 0;
    std::vector<std::wstring> players;
    std::vector<int> wins;
    std::vector<int> places;
    std::vector<std::vector<int>> opponents;

    int playerIndex(const std::wstring& name) const;
    int opponentsScore(int player) const;

public:
    bool start(std::vector<std::wstring> names);
    bool started() const;
    bool complete() const;
    const Match& current() const;
    bool recordWinner(const std::wstring& name);
    std::wstring champion() const;
    const std::vector<std::vector<Match>>& getRounds() const;
    int currentRound() const;
    int currentMatch() const;
    std::wstring matchTitle(int round, int match) const;
    std::vector<Standing> standings() const;
};
