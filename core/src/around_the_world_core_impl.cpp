#include "around_the_world_core_impl.h"
#include "delivery_scores.h"
#include "games.h"
#include "libp2p_node.h"
#include <mutex>

struct AroundTheWorldCorePrivate {
    std::mutex m;
    std::unique_ptr<atw::Games> g;

    atw::Games& games(const std::string& dir) {
        std::lock_guard<std::mutex> l(m);
        if (!g)
            g = std::make_unique<atw::Games>(dir, gk::rt::libp2pNode(false),
                                             [] { return gk::deliveryTransport("around_the_world_core"); });
        return *g;
    }
};

AroundTheWorldCoreImpl::AroundTheWorldCoreImpl() : d(new AroundTheWorldCorePrivate) {}

AroundTheWorldCoreImpl::~AroundTheWorldCoreImpl() { delete d; }

std::string AroundTheWorldCoreImpl::lobby() { return d->games(instancePersistencePath()).lobby(); }

std::string AroundTheWorldCoreImpl::command(const std::string& c) {
    return d->games(instancePersistencePath()).command(c);
}

std::string AroundTheWorldCoreImpl::frame(const std::string& i) { return d->games(instancePersistencePath()).frame(i); }
