#include "games.h"
#include "play.h"
#include <cstdlib>
#include <filesystem>

namespace atw {
using nlohmann::json;

namespace {
// The curl in the package looks for certificates where Nix keeps them: elsewhere, it's told where the system has its
// own. Without them there is no public randomness, and so no game for the leaderboard.
void certificates() {
    std::error_code e;
    if (std::getenv("SSL_CERT_FILE") || std::getenv("NIX_SSL_CERT_FILE"))
        return;
    for (const char* f : {"/etc/ssl/cert.pem", "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt",
                          "/etc/ssl/ca-bundle.pem"})
        if (std::filesystem::exists(f, e)) {
            setenv("SSL_CERT_FILE", f, 0);
            return;
        }
}
}  // namespace

Games::Games(const std::string& dir, gk::rt::Discovery::Call libp2p, RankedPlay::Transport transport)
    : sound_(speakers()), room_(atw::room(dir, std::move(libp2p), sound_)), ranked_(dir, std::move(transport), sound_) {
    certificates();
}

std::string Games::name() { return json::parse(room_.lobby()).value("name", std::string()); }

std::string Games::lobby() {
    std::lock_guard<std::mutex> l(m_);
    if (!ranked_.on())
        return room_.lobby();
    json j = json::parse(room_.lobby());
    j["state"] = "playing";
    return j.dump();
}

std::string Games::command(const std::string& s) {
    const json c = json::parse(s, nullptr, false);
    const std::string what = c.is_object() && c.contains("do") && c["do"].is_string() ? c["do"].get<std::string>() : "";
    std::lock_guard<std::mutex> l(m_);
    if (what == "ranked") {
        room_.command(R"({"do": "leave"})");
        ranked_.start(gk::rt::Room::num(c, "court", 0, 0, kPlaces - 1), name());
        return R"({"ok": true})";
    }
    if (what == "post")
        return ranked_.post(name()).dump();
    if (what == "scores")
        return ranked_.scores().dump();
    if (what == "leave" || what == "host" || what == "practice" || what == "join" || what == "code")
        ranked_.stop();
    return room_.command(s);
}

std::string Games::frame(const std::string& s) {
    std::lock_guard<std::mutex> l(m_);
    if (!ranked_.on())
        return room_.frame(s);
    const json j = ranked_.frame(gk::rt::steadyNow(), json::parse(s, nullptr, false));
    if (j["state"] != "playing")
        ranked_.stop();
    return j.dump();
}
}  // namespace atw
