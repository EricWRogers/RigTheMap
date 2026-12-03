#pragma once

#include <Canis/AssetHandle.hpp>
#include <Canis/Components.hpp>

namespace Canis { class App; }

namespace SuperPupUtilities::Platformer
{
    class BreakableBrick : public Canis::ScriptableEntity
    {
    public:
        static constexpr const char* ScriptName = "SuperPupUtilities::Platformer::BreakableBrick";
        CANIS_EDITOR_EXPORT Canis::AudioAssetHandle breakSound;
        CANIS_EDITOR_EXPORT Canis::SceneAssetHandle breakEffectPrefab;

        explicit BreakableBrick(Canis::Entity& _entity) : Canis::ScriptableEntity(_entity) {}
        CANIS_EDITOR_EXPORT void Break();
        bool IsBroken() const { return m_broken; }

    private:
        bool m_broken = false;

    };

    void RegisterBreakableBrickScript(Canis::App& _app);
    void UnRegisterBreakableBrickScript(Canis::App& _app);
}
