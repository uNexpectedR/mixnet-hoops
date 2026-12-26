#pragma once
// Everything behind the module: a room for the games with others and with bots (gk::rt::Room), and the ranked game
// (ranked_play.h). One of them is on at a time, and the view doesn't have to know which: lobby(), command() and frame()
// are the room's, with three commands more:
//   {"do": "ranked", "court"}   a ranked game; "leave" ends it
//   {"do": "post"}              its score, with the recording and the player's name, for everybody
//   {"do": "scores"}            the leaderboard; the first time it goes online for it
#include "ranked_play.h"
#include "room.h"
#include <mutex>

namespace atw {
class Games {
public:
    Games(const std::string& dir, gk::rt::Discovery::Call libp2p, RankedPlay::Transport transport);
    std::string lobby();
    std::string command(const std::string& s);
    std::string frame(const std::string& s);

    gk::rt::Room& room() { return room_; }

    RankedPlay& ranked() { return ranked_; }

private:
    std::string name();
    std::mutex m_;
    std::shared_ptr<Sound> sound_;
    gk::rt::Room room_;
    RankedPlay ranked_;
};
}  // namespace atw
