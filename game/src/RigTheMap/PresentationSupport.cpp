#include "PresentationSupport.hpp"

#include <Canis/AssetManager.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/Debug.hpp>
#include <Canis/Scene.hpp>
#include <cstdlib>
#include <fstream>

namespace RigTheMap
{
using namespace Canis;

bool IsPresentationTracing()
{
    return std::getenv("RTM_PRESENTATION_TRACE") != nullptr;
}

void TracePresentation(const std::string &_line)
{
    if (IsPresentationTracing())
        std::ofstream("presentation-validation.jsonl", std::ios::app) << _line << '\n';
}

void PlayCue(const char *_event, const AudioAssetHandle &_clip)
{
    if (_clip.Empty())
        return;
    const int channel = AudioManager::PlaySFX(_clip, .65f, false);
    if (IsPresentationTracing())
        TracePresentation("{\"event\":\"cue\",\"name\":\"" + std::string(_event) + "\",\"channel\":" +
                          std::to_string(channel) + ",\"clip\":\"" + AssetManager::ResolvePath(_clip) + "\"}");
}

Entity SpawnPrefab(Scene &_scene, const SceneAssetHandle &_prefab, bool _trace)
{
    const auto roots = _scene.Instantiate(_prefab);
    if (roots.size() == 1)
    {
        if (_trace && IsPresentationTracing())
            TracePresentation("{\"event\":\"prefab\",\"name\":\"" + roots.front()->GetName() + "\"}");
        return *roots.front();
    }
    Debug::Error("Prefab %s should have exactly one root", AssetManager::ResolvePath(_prefab).c_str());
    for (auto *root : roots)
        root->Destroy();
    return nullptr;
}
} // namespace RigTheMap
