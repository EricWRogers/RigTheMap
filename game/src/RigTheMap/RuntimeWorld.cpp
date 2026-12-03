#include <Canis/Components.hpp>
#include <Canis/Debug.hpp>
#include <RigTheMap/Maps.hpp>
#include <RigTheMap/Runtime.hpp>
#include <RigTheMap/TeamSpawn.hpp>
#include <array>
#include <fstream>
#include <map>

namespace RigTheMap
{
using namespace Canis;

void Runtime::ReadTeamSpawns(Simulation &_match)
{
    if (m_app.scene.GetPath() != MapPath(m_selectedMap))
        return;
    std::array<std::map<int, Vec3>, 2> spawns;
    for (auto *entity : m_app.scene.GetEntities())
    {
        auto *spawn = entity ? entity->GetScript<TeamSpawn>() : nullptr;
        if (spawn && spawn->team >= 0 && spawn->team < 2 && entity->HasComponent<Transform>())
            spawns[spawn->team].emplace(spawn->lane,
                                        entity->GetComponent<Transform>().GetGlobalPosition());
    }
    for (std::size_t team = 0; team < spawns.size(); ++team)
    {
        if (spawns[team].empty())
        {
            Debug::Error("%s: missing TeamSpawn for team %zu", m_app.scene.GetPath().c_str(), team);
            continue;
        }
        auto &positions = _match.spawns[team];
        positions.clear();
        for (const auto &[lane, position] : spawns[team])
            positions.push_back(position);
    }
}


void Runtime::LoadMap()
{
    m_selectedMap = Clamp(m_selectedMap, 0, mapCount - 1);
    m_loadedPath = MapPath(m_selectedMap);
    if (m_game.net.IsHost())
        m_game.net.SetLobbyScene(m_loadedPath);
    m_created = false;
    m_app.LoadScene(m_loadedPath);
}
float Runtime::Ray(Vec3 _o, Vec3 _d, float _distance)
{
    RaycastHit hit;
    return m_app.scene.Raycast({_o.x, _o.y, _o.z}, {_d.x, _d.y, _d.z}, hit, _distance) ? hit.distance
                                                                                       : _distance;
}
Vec3 Runtime::ResolveMove(Vec3 _previous, Vec3 _proposed)
{
    // Sweep both horizontal axes independently for wall sliding. Three heights and
    // a five-ray footprint approximate the source .5m-radius, 2m capsule.
    Vec3 result = _previous;
    for (int axis = 0; axis < 2; ++axis)
    {
        float delta = axis == 0 ? _proposed.x - _previous.x : _proposed.z - _previous.z;
        float amount = Abs(delta);
        if (amount < .000001f)
            continue;
        Vec3 direction = axis == 0 ? Vec3{delta > 0 ? 1.f : -1.f, 0, 0} : Vec3{0, 0, delta > 0 ? 1.f : -1.f};
        float allowed = amount;
        for (float h : {.3f, 1.f, 1.75f})
            for (float offset : {-.35f, 0.f, .35f})
            {
                Vec3 origin = result + Vec3{axis == 0 ? 0.f : offset, h, axis == 0 ? offset : 0.f};
                float distance = Ray(origin, direction, amount + .5f);
                if (distance < amount + .5f)
                {
                    ++m_wallHits;
                    allowed = Min(allowed, Max(0.f, distance - .5f));
                }
            }
        if (allowed + 1e-5f < amount)
            ++m_blockedMoves;
        if (axis == 0)
            result.x += direction.x * allowed;
        else
            result.z += direction.z * allowed;
    }
    result.y = _proposed.y;
    // Catch descending movement and source .25m steps; never invent a global Y=0 floor.
    if (_proposed.y <= _previous.y + .001f)
    {
        float highest = -1e9f;
        for (auto offset :
             {Vec3{0, 0, 0}, Vec3{.3f, 0, 0}, Vec3{-.3f, 0, 0}, Vec3{0, 0, .3f}, Vec3{0, 0, -.3f}})
        {
            RaycastHit hit;
            Vector3 origin{result.x + offset.x, _previous.y + .25f, result.z + offset.z};
            float distance = Max(.3f, _previous.y - _proposed.y + .3f);
            if (m_app.scene.Raycast(origin, {0, -1, 0}, hit, distance) && hit.distance > .001f &&
                hit.normal.y > .707f)
            {
                ++m_groundHits;
                highest = Max(highest, hit.point.y);
            }
        }
        if (highest >= _proposed.y - .05f && highest <= _previous.y + .251f)
        {
            result.y = highest;
            ++m_groundedMoves;
        }
    }
    else
    {
        float travel = _proposed.y - _previous.y;
        float clear = Ray(_previous + Vec3{0, 1.95f, 0}, {0, 1, 0}, travel + .05f);
        if (clear < travel + .05f)
            result.y = _previous.y + Max(0.f, clear - .05f);
    }
    return result;
}
void Runtime::WireWorld()
{
    m_game.state.worldRay = [this](Vec3 _o, Vec3 _d, float _distance) { return Ray(_o, _d, _distance); };
    m_game.state.worldNormal = [this](Vec3 _o, Vec3 _d, float _distance) {
        RaycastHit hit;
        if (m_app.scene.Raycast({_o.x, _o.y, _o.z}, {_d.x, _d.y, _d.z}, hit, _distance))
            return Vec3{hit.normal.x, hit.normal.y, hit.normal.z};
        return Vec3{-_d.x, -_d.y, -_d.z};
    };
    m_game.state.worldMove = [this](Vec3 _a, Vec3 _b) { return ResolveMove(_a, _b); };
}
void Runtime::ValidateWorld()
{
    // Probe actual loaded physics across the map, then exercise the same movement
    // resolver used by the authoritative simulation against discovered surfaces.
    const auto probeGround = [this](float _height)
    {
        for (int x = -70; x <= 70; x += 5)
            for (int z = -70; z <= 70; z += 5)
            {
                RaycastHit hit;
                if (m_app.scene.Raycast({float(x), _height, float(z)}, {0, -1, 0}, hit, 100) && hit.normal.y > .707f)
                {
                    Vec3 feet{hit.point.x, hit.point.y, hit.point.z};
                    ResolveMove(feet, feet + Vec3{0, -.03f, 0});
                    for (Vec3 d : {Vec3{1, 0, 0}, Vec3{-1, 0, 0}, Vec3{0, 0, 1}, Vec3{0, 0, -1}})
                        ResolveMove(feet, feet + d * 3.f);
                }
            }
    };
    probeGround(60.f);
    // An enclosed map's roof can hide the playing area from the overhead scan.
    if (m_wallHits == 0)
        probeGround(maps[m_selectedMap].teamSpawns[0][0].y + 10.f);
    std::ofstream out("runtime-validation.json");
    out << "{\"map\":\"" << maps[m_selectedMap].name << "\",\"ground_hits\":" << m_groundHits
        << ",\"wall_hits\":" << m_wallHits << ",\"blocked_moves\":" << m_blockedMoves
        << ",\"grounded_moves\":" << m_groundedMoves << "}";
}

} // namespace RigTheMap
