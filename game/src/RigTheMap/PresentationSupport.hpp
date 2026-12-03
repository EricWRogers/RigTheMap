#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Entity.hpp>

#include <string>

namespace RigTheMap
{
Canis::Entity SpawnPrefab(Canis::Scene &_scene, const Canis::SceneAssetHandle &_prefab,
                          bool _trace = true);
void PlayCue(const char *_event, const Canis::AudioAssetHandle &_clip);
bool IsPresentationTracing();
void TracePresentation(const std::string &_line);
} // namespace RigTheMap
