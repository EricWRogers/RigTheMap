#include "../PresentationSupport.hpp"

#include <Canis/AssetManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Debug.hpp>
#include <RigTheMap/Player/AvatarPose.hpp>
#include <RigTheMap/Weapons/AvatarWeapon.hpp>
#include <RigTheMap/Player/PlayerMotion.hpp>
#include <algorithm>
#include <sstream>

using namespace Canis;

// CANIS EDITOR EXPORTS BEGIN RigTheMap::AvatarPose
template<> void Canis::EditorExports<RigTheMap::AvatarPose>::Register(Canis::ScriptConf& avatarPoseConfig)
{
    using namespace RigTheMap;
    REGISTER_PROPERTY(avatarPoseConfig, RigTheMap::AvatarPose, attachedShark);
}
// CANIS EDITOR EXPORTS END RigTheMap::AvatarPose
namespace RigTheMap
{
namespace
{
ScriptConf avatarPoseConfig;

Vector3 Position(const Matrix4 &_matrix)
{
    return Vector3(_matrix[3]);
}

Matrix4 Turn(const Matrix4 &_matrix, const Quaternion &_rotation)
{
    Matrix4 turned = _matrix;
    for (int axis = 0; axis < 3; ++axis)
        turned[axis] = Vector4(_rotation * Vector3(_matrix[axis]), 0);
    return turned;
}
}

bool AvatarPose::ReadRig(const ModelAsset &_model, int _modelId)
{
    if (m_modelId == _modelId && m_geometryRevision == _model.GetGeometryRevision())
        return m_rigValid;
    m_modelId = _modelId;
    m_geometryRevision = _model.GetGeometryRevision();
    const auto bone = [&](std::string_view _name) {
        for (int i = 0; i < _model.GetNodeCount(); ++i)
            if (_model.GetNode(i)->name == _name)
                return i;
        return -1;
    };

    m_root = bone("CatRoot");
    m_hip = bone("CC_Base_Hip");
    m_chest = bone("CC_Base_Spine02");
    const int waist = bone("CC_Base_Waist");
    m_left = {bone("CC_Base_L_Upperarm"), bone("CC_Base_L_Forearm"), bone("CC_Base_L_Hand")};
    m_right = {bone("CC_Base_R_Upperarm"), bone("CC_Base_R_Forearm"), bone("CC_Base_R_Hand")};
    m_clips.fill(-1);
    constexpr std::array names{"Idle", "Walk", "Run", "Jump"};
    for (int clip = 0; clip < _model.GetAnimationCount(); ++clip)
        for (std::size_t state = 0; state < names.size(); ++state)
            if (_model.GetAnimationName(clip) == names[state])
                m_clips[state] = clip;

    m_rigValid = m_root >= 0 && m_hip >= 0 && m_chest >= 0 && waist >= 0 &&
                 m_left.upper >= 0 && m_left.elbow >= 0 && m_left.wrist >= 0 &&
                 m_right.upper >= 0 && m_right.elbow >= 0 && m_right.wrist >= 0 &&
                 std::ranges::all_of(m_clips, [](int _clip) { return _clip >= 0; });
    if (!m_rigValid)
    {
        Debug::Warning("AvatarPose needs the cat skeleton and its Idle, Walk, Run and Jump clips");
        return false;
    }

    m_upperBody.clear();
    for (int node = 0; node < _model.GetNodeCount(); ++node)
        for (int ancestor = node; ancestor >= 0; ancestor = _model.GetNode(ancestor)->parent)
            if (ancestor == waist)
            {
                m_upperBody.push_back(node);
                break;
            }
    m_sample = {};
    _model.UpdateAnimation(m_sample, m_clips[0], .25f);
    m_aimLocal = m_sample.localNodeMatrices;
    m_aimHip = Position(m_sample.globalNodeMatrices[m_hip]);
    m_modelSpace.resize(_model.GetNodeCount());
    m_transitionFrom.clear();
    m_locomotion = -1;
    return true;
}

void AvatarPose::SampleLocomotion(const ModelAsset &_model, const PlayerPose &_visual, float _deltaTime)
{
    const bool moving = Abs(_visual.input.forward) > .4f || Abs(_visual.input.strafe) > .4f;
    const int locomotion = !_visual.grounded ? 3 : moving ? (_visual.input.sprint ? 2 : 1) : 0;
    if (locomotion != m_locomotion)
    {
        if (m_locomotion >= 0)
            m_transitionFrom = m_sample.localNodeMatrices;
        m_locomotion = locomotion;
        m_clipTime = 0;
        m_transitionTime = 0;
    }
    const int clip = m_clips[locomotion];
    const float duration = _model.GetAnimationDuration(clip);
    m_clipTime += _deltaTime;
    if (duration > 0)
        m_clipTime = locomotion == 3 ? Min(m_clipTime, duration) : Fmod(m_clipTime, duration);
    _model.UpdateAnimation(m_sample, clip, m_clipTime);
    if (!m_transitionFrom.empty())
    {
        m_transitionTime += _deltaTime;
        const float weight = Clamp01(m_transitionTime / .12f);
        if (weight < 1.f)
            _model.BlendPoseFromLocalMatrices(m_sample, m_transitionFrom, weight);
        else
            m_transitionFrom.clear();
    }

    m_local = m_sample.localNodeMatrices;
    const auto hip = Position(m_sample.globalNodeMatrices[m_hip]);
    // The network simulation moves the actor through the level. Remove the
    // clip's horizontal travel and leave the airborne pose to tuck the legs.
    Vector3 correction{m_aimHip.x - hip.x, 0, m_aimHip.z - hip.z};
    if (locomotion == 3)
        correction.y = m_aimHip.y - hip.y;
    m_local[m_root][3] += Vector4(correction, 0);
    for (int node : m_upperBody)
        m_local[node] = m_aimLocal[node];
    UpdateBranch(_model, m_root);
}

void AvatarPose::UpdateBranch(const ModelAsset &_model, int _node)
{
    const auto *bone = _model.GetNode(_node);
    m_modelSpace[_node] = bone->parent >= 0 ? m_modelSpace[bone->parent] * m_local[_node] : m_local[_node];
    for (int child : bone->children)
        UpdateBranch(_model, child);
}

void AvatarPose::SetModelTransform(const ModelAsset &_model, int _node, const Matrix4 &_matrix)
{
    const int parent = _model.GetNode(_node)->parent;
    m_local[_node] = parent >= 0 ? Inverse(m_modelSpace[parent]) * _matrix : _matrix;
    UpdateBranch(_model, _node);
}

void AvatarPose::SolveArm(const ModelAsset &_model, const Arm &_arm, Vector3 _target,
                          Vector3 _elbowPole, Quaternion _wristMotion)
{
    const Vector3 shoulder = Position(m_modelSpace[_arm.upper]);
    const Vector3 elbow = Position(m_modelSpace[_arm.elbow]);
    const Vector3 wrist = Position(m_modelSpace[_arm.wrist]);
    const auto wristBasis = Turn(m_modelSpace[_arm.wrist], _wristMotion);
    const float upper = Distance(shoulder, elbow), lower = Distance(elbow, wrist);
    if (Min(upper, lower) < .0001f)
        return;

    // Keep both bone lengths. Resolve the elbow on the triangle between the
    // shoulder and the reachable grip, with the pole keeping it out and down.
    const Vector3 delta = _target - shoulder;
    const Vector3 direction = SafeNormalize(delta, SafeNormalize(wrist - shoulder, Vector3(0, 0, -1)));
    const float reach = Clamp(Length(delta), Abs(upper - lower) + .0001f, upper + lower - .0001f);
    const Vector3 fallbackAxis = Abs(direction.y) < .9f ? Vector3(0, 1, 0) : Vector3(1, 0, 0);
    const Vector3 bend = SafeNormalize(ProjectOnPlane(_elbowPole, direction),
                                       SafeNormalize(ProjectOnPlane(elbow - shoulder, direction),
                                                     SafeNormalize(Cross(direction, fallbackAxis))));
    const float along = (upper * upper - lower * lower + reach * reach) / (2.f * reach);
    const float height = Sqrt(Max(0.f, upper * upper - along * along));
    const Vector3 nextElbow = shoulder + direction * along + bend * height;
    const Vector3 nextWrist = shoulder + direction * reach;

    const auto upperTurn = RotationBetweenVectors(elbow - shoulder, nextElbow - shoulder);
    SetModelTransform(_model, _arm.upper, Turn(m_modelSpace[_arm.upper], upperTurn));
    const Vector3 revisedElbow = Position(m_modelSpace[_arm.elbow]);
    const auto lowerTurn = RotationBetweenVectors(Position(m_modelSpace[_arm.wrist]) - revisedElbow,
                                                  nextWrist - revisedElbow);
    SetModelTransform(_model, _arm.elbow, Turn(m_modelSpace[_arm.elbow], lowerTurn));

    auto orientedWrist = wristBasis;
    orientedWrist[3] = m_modelSpace[_arm.wrist][3];
    SetModelTransform(_model, _arm.wrist, orientedWrist);
}

void AvatarPose::Show(const Player &_player, const PlayerPose &_visual, AvatarWeapon &_weapon, float _deltaTime)
{
    if (attachedShark)
    {
        const bool bitten = _player.blind > 0;
        if (attachedShark.IsActive() != bitten)
            TracePresentation("{\"event\":\"shark_attached\",\"player\":" + std::to_string(_player.id) +
                              ",\"active\":" + (bitten ? "true}" : "false}"));
        attachedShark.SetActive(bitten);
    }
    const auto modelId = entity.GetComponent<Model>().modelId;
    auto *model = AssetManager::GetModel(modelId);
    auto *animation = entity.TryGetComponent<ModelAnimation>();
    if (!model || !animation || !ReadRig(*model, modelId))
        return;

    SampleLocomotion(*model, _visual, _deltaTime);
    const auto lean = AngleAxis(_visual.input.pitch * .32f, {1, 0, 0});
    SetModelTransform(*model, m_chest, Turn(m_modelSpace[m_chest], lean));
    const auto wristMotion = _weapon.Pose(_player, _visual.input.pitch, Position(m_modelSpace[m_right.upper]), _deltaTime) *
                             Conjugate(lean);

    const auto toModel = Inverse(entity.GetComponent<Transform>().GetModelMatrix());
    const std::array arms{m_right, m_left};
    const std::array targets{_weapon.Grip(false), _weapon.Grip(true)};
    std::array<Vector3, 2> grips{};
    std::array<float, 2> reach{};
    for (std::size_t hand = 0; hand < arms.size(); ++hand)
    {
        if (!targets[hand])
            continue;
        grips[hand] = Vector3(toModel * Vector4(targets[hand].GetComponent<Transform>().GetGlobalPosition(), 1));
        const auto &arm = arms[hand];
        const auto elbow = Position(m_modelSpace[arm.elbow]);
        reach[hand] = Distance(Position(m_modelSpace[arm.upper]), elbow) +
                      Distance(elbow, Position(m_modelSpace[arm.wrist])) - .001f;
    }

    // Keep the weapon rigid. Move both grips together only when the authored
    // hold or swing would pull a target beyond its arm's reach.
    Vector3 shift{0};
    for (int pass = 0; pass < 4; ++pass)
        for (std::size_t hand = 0; hand < arms.size(); ++hand)
        {
            if (reach[hand] <= 0)
                continue;
            const Vector3 offset = grips[hand] + shift - Position(m_modelSpace[arms[hand].upper]);
            const float distance = Length(offset);
            if (distance > reach[hand])
                shift -= offset * ((distance - reach[hand]) / distance);
        }
    if (_weapon.weaponMount)
        _weapon.weaponMount.GetComponent<Transform>().position += shift;

    std::array<float, 2> errors{};
    for (std::size_t hand = 0; hand < arms.size(); ++hand)
    {
        if (!targets[hand])
            continue;
        const Vector3 grip = grips[hand] + shift;
        SolveArm(*model, arms[hand], grip, {hand == 0 ? .55f : -.55f, -1.f, .15f}, wristMotion);
        errors[hand] = Distance(grip, Position(m_modelSpace[arms[hand].wrist]));
    }

    if (animation->poseModelId != modelId || animation->poseGeometryRevision != m_geometryRevision)
        model->ResetPose(animation->pose);
    animation->poseModelId = modelId;
    animation->poseGeometryRevision = m_geometryRevision;
    animation->externalLocalNodeMatrices = m_local;
    animation->poseInitialized = model->BlendPoseFromLocalMatrices(animation->pose, m_local, 0.f);

    if (IsPresentationTracing())
    {
        std::ostringstream trace;
        trace << "{\"event\":\"avatar_pose\",\"player\":" << _player.id << ",\"locomotion\":" << m_locomotion
              << ",\"weapon\":" << _player.selected << ",\"pitch\":" << _visual.input.pitch
              << ",\"swing_age\":" << _weapon.SwingAge()
              << ",\"right_grip_error\":" << errors[0] << ",\"left_grip_error\":" << errors[1] << '}';
        TracePresentation(trace.str());
    }
}

void RegisterAvatarPoseScript(App &_app)
{
    Canis::EditorExports<RigTheMap::AvatarPose>::Register(avatarPoseConfig);
    DEFAULT_CONFIG(avatarPoseConfig, AvatarPose);
    avatarPoseConfig.DEFAULT_DRAW_INSPECTOR(AvatarPose);
    _app.RegisterScript(avatarPoseConfig);
}

DEFAULT_UNREGISTER_SCRIPT(avatarPoseConfig, AvatarPose)
} // namespace RigTheMap
