#include <RigTheMap/NetworkGame.hpp>
#include <cassert>
#include <iostream>
// Real simulation serialization, not a fabricated protocol response. The retained
// engine admits four peers, but the application codec must not silently truncate
// the source game's 32-player / 96-placement state.
int main()
{
    RigTheMap::Simulation host, client;
    for (uint32_t id = 1; id <= 32; ++id)
        assert(host.Add(id, "Player " + std::to_string(id)));
    for (int i = 0; i < 96; ++i)
    {
        RigTheMap::Block block;
        block.owner = 1 + i % 32;
        block.kind = i % 7;
        block.x = float(i % 12) * 3;
        block.z = float(i / 12) * 3;
        host.blocks.push_back(block);
    }
    auto source = host.Snapshot();
    assert(source.size() > 1130 && source.size() <= RigTheMap::Wire::maxBytes);
    auto chunks = RigTheMap::Wire::Pack(1, source);
    RigTheMap::Wire::Assembly assembly;
    uint64_t revision = 0;
    std::string snapshot;
    for (size_t i = 1; i < chunks.size(); ++i)
        assert(!assembly.Accept(chunks[i], revision, snapshot));
    assert(client.players.empty());
    assert(assembly.Accept(chunks[0], revision, snapshot));
    assert(client.Restore(snapshot));
    assert(client.players.size() == 32 && client.blocks.size() == 96);
    assert(client.Snapshot() == source);
    auto before = client.Snapshot();
    assert(!client.Restore(snapshot + "malformed"));
    assert(client.Snapshot() == before);
    std::cout << "PASS real 32-player/96-building transactional snapshot, " << source.size() << " bytes, "
              << chunks.size() << " bounded chunks\n";
    // Exercise configured host state through the real chunk assembler, not just restore.
    uint64_t nextRevision = revision;
    for (int lives = 1; lives <= 10; ++lives)
        for (int builds = 1; builds <= 10; ++builds)
        {
            assert(host.Action(1, "return", ""));
            host.config.lives = lives;
            host.config.builds = builds;
            for (auto &[id, p] : host.players)
                assert(host.Action(id, "ready", "1"));
            assert(host.Action(1, "start", ""));
            auto &p = host.players.at(1);
            p.kills = p.deaths = 101;
            p.points = 1001;
            source = host.Snapshot();
            chunks = RigTheMap::Wire::Pack(++nextRevision, source);
            bool complete = false;
            for (auto it = chunks.rbegin(); it != chunks.rend(); ++it)
                complete = assembly.Accept(*it, revision, snapshot) || complete;
            assert(complete && client.Restore(snapshot));
            assert(client.Snapshot() == source);
            before = client.Snapshot();
            assert(!client.Restore(snapshot + "malformed"));
            assert(client.Snapshot() == before);
        }
    std::cout
        << "PASS real chunked snapshots: all 100 lives/builds configurations, cumulative stats 101/1001\n";
}
