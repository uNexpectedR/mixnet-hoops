#pragma once

#include <string>
#include "logos_module_context.h"

struct AroundTheWorldCorePrivate;

/**
 * AroundTheWorldCoreImpl - the games behind the MixNet Hoops view: matches between players over
 * gamekit's real-time network (gk::rt), direct when their networks allow, through a relay when not;
 * and the ranked game (gk::Host), whose scores everybody can check, over Logos Delivery.
 *
 * Module glue rules: every public method returns a JSON string, no default arguments.
 */
class AroundTheWorldCoreImpl : public LogosModuleContext {
public:
    AroundTheWorldCoreImpl();
    ~AroundTheWorldCoreImpl() override;

    // The menu: open games, relays, this player's name, the relay switch, and the state we're in.
    std::string lobby();

    // Host, join, leave, chat, settings: see gk::rt::Room::command. The ranked game and the leaderboard: see games.h.
    std::string command(const std::string& commandJson);

    // One frame: this player's hands in, the picture out. See gk::rt::Room::frame, play.h
    // and ranked_play.h.
    std::string frame(const std::string& inputJson);

private:
    AroundTheWorldCorePrivate* d;
};
