#include <Multiplayer/NetworkGame.hpp>
#include <cassert>
#include <iostream>
static void CheckCommandQueue()
{
    Canis::NetworkCommandQueue queue;
    unsigned failures = 0;
    assert(queue.Enqueue("place", ""));
    assert(queue.Enqueue("place", ""));
    assert(queue.Enqueue("reload", ""));

    const auto *command = queue.Update(0.f, failures);
    assert(command && command->sequence == 1 && command->name == "place");
    assert(!queue.Update(.05f, failures));
    command = queue.Update(.06f, failures);
    assert(command && command->sequence == 1);

    queue.Acknowledge(1);
    command = queue.Update(0.f, failures);
    assert(command && command->sequence == 2 && command->name == "reload");
    queue.Acknowledge(2);
    assert(!queue.Update(0.f, failures) && failures == 0);

    for (int i = 0; i < 32; ++i)
        assert(queue.Enqueue("request", std::to_string(i)));
    assert(!queue.Enqueue("overflow", ""));
    assert(!queue.Update(8.01f, failures) && failures == 32);
    assert(queue.Enqueue("request", "next"));
    command = queue.Update(0.f, failures);
    assert(command && command->sequence == 35);
}

int main()
{
    CheckCommandQueue();
    using namespace Wire;
    std::string data(65536, 'x');
    data.replace(100, 6, "|;,\"\\\n");
    auto chunks = Pack(7, data);
    assert(chunks.size() > 100);
    Assembly a;
    std::string complete;
    uint64_t revision = 0;
    for (size_t i = chunks.size(); i-- > 1;)
        assert(!a.Accept(chunks[i], revision, complete));
    assert(complete.empty());
    assert(a.Accept(chunks[0], revision, complete));
    assert(revision == 7 && complete == data);
    assert(!a.Accept(chunks[0], revision, complete));
    assert(Pack(8, std::string(65537, 'x')).empty());
    for (auto bad : {"", "2 8 999999 0 2 0 aa", "2 -1 1 0 1 0 aa", "2 8 1 0 1 0 zz"})
        assert(!a.Accept(bad, revision, complete));
    auto newer = Pack(8, "abc");
    auto corrupt = newer[0];
    corrupt.back() = corrupt.back() == '0' ? '1' : '0';
    assert(!a.Accept(corrupt, revision, complete));
    assert(revision == 7 && complete == data);
    a = {};
    assert(a.Accept(newer[0], revision, complete));
    assert(revision == 8 && complete == "abc");
    auto split = Pack(9, std::string(1000, 'q'));
    assert(!a.Accept(split[0], revision, complete));
    auto future = Pack(10, "new");
    assert(a.Accept(future[0], revision, complete));
    assert(!a.Accept(split[1], revision, complete));
    assert(revision == 10 && complete == "new");
    std::cout << "PASS bounded chunk codec: 64KiB, reverse order, incomplete, stale, malformed, hash, newer "
                 "revision\n";
}
