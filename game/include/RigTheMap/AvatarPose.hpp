#pragma once

#include <Canis/Asset.hpp>
#include <Canis/Entity.hpp>
#include <array>
#include <cstdint>
#include <vector>

namespace Canis { class App; }

namespace RigTheMap
{
class AvatarWeapon;
struct Player;
struct PlayerPose;

class AvatarPose : public Canis::ScriptableEntity
{
  public:
    using Canis::ScriptableEntity::ScriptableEntity;
    static constexpr const char *ScriptName = "RigTheMap::AvatarPose";

    CANIS_EDITOR_EXPORT Canis::Entity attachedShark = nullptr;

    void Show(const Player &_player, const PlayerPose &_visual, AvatarWeapon &_weapon, float _deltaTime);

  private:
    struct Arm
    {
        int upper = -1;
        int elbow = -1;
        int wrist = -1;
    };

    bool ReadRig(const Canis::ModelAsset &_model, int _modelId);
    void SampleLocomotion(const Canis::ModelAsset &_model, const PlayerPose &_visual, float _deltaTime);
    void UpdateBranch(const Canis::ModelAsset &_model, int _node);
    void SetModelTransform(const Canis::ModelAsset &_model, int _node, const Canis::Matrix4 &_matrix);
    void SolveArm(const Canis::ModelAsset &_model, const Arm &_arm, Canis::Vector3 _target,
                  Canis::Vector3 _elbowPole, Canis::Quaternion _wristMotion);

    int m_modelId = -1;
    std::uint64_t m_geometryRevision = 0;
    int m_root = -1, m_hip = -1, m_chest = -1;
    std::array<int, 4> m_clips{};
    Arm m_left, m_right;
    bool m_rigValid = false;
    int m_locomotion = -1;
    float m_clipTime = 0, m_transitionTime = 0;
    Canis::Vector3 m_aimHip{0};
    Canis::ModelAsset::Pose3D m_sample;
    std::vector<int> m_upperBody;
    std::vector<Canis::Matrix4> m_aimLocal, m_transitionFrom, m_local, m_modelSpace;
};

void RegisterAvatarPoseScript(Canis::App &_app);
void UnRegisterAvatarPoseScript(Canis::App &_app);
} // namespace RigTheMap
