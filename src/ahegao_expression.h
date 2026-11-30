#pragma once
#include "pose_math.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace AhegaoExpression {

enum class PriorityLayer {
 GameDefault,
 EaiExpression,
 MouthAttachment
};

struct ChannelPriority {
 PriorityLayer eyes = PriorityLayer::GameDefault;
 PriorityLayer mouth = PriorityLayer::GameDefault;
};

struct BlendWeights {
 float eye = 0.f;
 float mouth = 0.f;
};

struct HeadFrame {
 PoseMath::Vector3 right{0, 0, -1};
 PoseMath::Vector3 up{-1, 0, 0};
 PoseMath::Vector3 forward{0, 1, 0};
 float eyeScale = 1.f;
 bool valid = false;
};

struct NativeMouthPoseBone {
 const char* name;
 PoseMath::Vector3 position;
 PoseMath::Quaternion rotation;
 PoseMath::Vector3 scale;
};

// Pelica's rest and opening poses, measured from native dialogue on the stock rig.
// Local transforms are relative to Bip001_Head.
inline constexpr NativeMouthPoseBone PerlicaOpenMouth[] = {
 {"faceMdJawDnJoint", {0.04399548f, 0.06594596f, 0.00000022f}, {-0.10106985f, 0.69989651f, 0.10108955f, 0.69979328f}, {1.00000095f, 1.00000095f, 1.00000203f}},
 {"faceMdToothDnJoint", {0.02619647f, 0.06290192f, -0.00004948f}, {-0.47254369f, 0.52601141f, 0.47255218f, 0.52603137f}, {0.99905384f, 0.22096753f, 1.0f}},
 {"faceMdToothUpJoint", {0.00840608f, 0.07046475f, 0.00000024f}, {-0.50000238f, 0.49999249f, 0.49999738f, 0.50000775f}, {0.91723764f, 1.0f, 1.0f}},
 {"jawJoint", {-0.00944412f, 0.02085181f, 0.0000003f}, {-0.39624715f, 0.58566207f, 0.39627051f, 0.58562601f}, {1.0f, 1.0f, 1.0f}},
 {"lipLdn1Joint", {0.01608425f, 0.07277494f, 0.0097677f}, {-0.37996066f, 0.38371348f, 0.59223306f, 0.59804171f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLdn2Joint", {0.01989929f, 0.07203411f, 0.00865172f}, {-0.32899809f, 0.36036006f, 0.58868909f, 0.64447349f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLdn3Joint", {0.02314066f, 0.07267775f, 0.00613894f}, {-0.3158024f, 0.36633986f, 0.57161844f, 0.66280943f}, {1.00000095f, 1.0f, 1.0f}},
 {"lipLdn4Joint", {0.02529075f, 0.07362552f, 0.00280278f}, {-0.34724507f, 0.416807f, 0.53765208f, 0.64546347f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipLup1Joint", {0.01546046f, 0.07180847f, 0.01002379f}, {-0.21334162f, 0.21521503f, 0.67092162f, 0.67678064f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLup2Joint", {0.01140759f, 0.07525705f, 0.00976009f}, {-0.21296559f, 0.21400642f, 0.67268312f, 0.67553264f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLup3Joint", {0.00830593f, 0.08026235f, 0.0063287f}, {-0.23087005f, 0.23129612f, 0.66765517f, 0.66890782f}, {0.99999899f, 0.99999899f, 1.0f}},
 {"lipLup4Joint", {0.00691329f, 0.08410186f, 0.00277426f}, {-0.28661901f, 0.28675109f, 0.6462186f, 0.64654845f}, {1.0f, 1.0f, 1.0f}},
 {"lipMdnJoint", {0.02602534f, 0.07414835f, 0.00000022f}, {-0.4500317f, 0.54637849f, 0.44895282f, 0.54532874f}, {1.0f, 1.0f, 1.0f}},
 {"lipMupJoint", {0.00645019f, 0.08581311f, 0.0008014f}, {-0.49998656f, 0.5000174f, 0.50001222f, 0.49998385f}, {1.0f, 1.0f, 1.0f}},
 {"lipRdn1Joint", {0.01610242f, 0.07280891f, -0.00969701f}, {-0.59603137f, 0.60182965f, 0.37403774f, 0.37768173f}, {0.99999899f, 1.0f, 0.99999899f}},
 {"lipRdn2Joint", {0.01992869f, 0.0720577f, -0.00871737f}, {-0.59086072f, 0.64666867f, 0.32511517f, 0.35637537f}, {1.0f, 1.00000095f, 1.0f}},
 {"lipRdn3Joint", {0.02315674f, 0.0727237f, -0.00618092f}, {-0.57300138f, 0.66429728f, 0.3132152f, 0.36369619f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipRdn4Joint", {0.02529676f, 0.07364355f, -0.00283762f}, {-0.538396f, 0.64650404f, 0.34560791f, 0.41559297f}, {1.0f, 1.0f, 1.00000095f}},
 {"lipRup1Joint", {0.01550776f, 0.07181225f, -0.00996696f}, {-0.67307091f, 0.67877907f, 0.20680191f, 0.20848854f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup2Joint", {0.01148248f, 0.07527247f, -0.00975831f}, {-0.67408192f, 0.67694122f, 0.20855629f, 0.20944795f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup3Joint", {0.00843197f, 0.08030194f, -0.00642246f}, {-0.66845554f, 0.67010367f, 0.22788748f, 0.22846359f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipRup4Joint", {0.00700162f, 0.08413029f, -0.00285343f}, {-0.64696729f, 0.64750546f, 0.2847034f, 0.28480527f}, {1.00000203f, 1.00000095f, 1.00000203f}},
};

inline constexpr NativeMouthPoseBone PerlicaRestMouth[] = {
 {"faceMdJawDnJoint", {0.04310928f, 0.06699827f, 0.00000022f}, {-0.10818308f, 0.69876611f, 0.10818618f, 0.6987977f}, {1.00000095f, 1.00000095f, 1.00000203f}},
 {"faceMdToothDnJoint", {0.01477446f, 0.06684623f, -0.00002492f}, {-0.49999669f, 0.49999189f, 0.50001132f, 0.50000012f}, {1.00064206f, 1.00000262f, 1.0f}},
 {"faceMdToothUpJoint", {0.01088692f, 0.06823903f, 0.00000024f}, {-0.50000238f, 0.49999249f, 0.49999738f, 0.50000775f}, {0.99928057f, 1.0f, 1.0f}},
 {"jawJoint", {-0.00944412f, 0.02085181f, 0.0000003f}, {-0.40228537f, 0.58153266f, 0.4022893f, 0.58150649f}, {1.0f, 1.0f, 1.0f}},
 {"lipLdn1Joint", {0.01475445f, 0.0742159f, 0.01028441f}, {-0.38179493f, 0.38179189f, 0.59516275f, 0.59518814f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLdn2Joint", {0.01586722f, 0.0754454f, 0.0079513f}, {-0.34442618f, 0.3444196f, 0.6175639f, 0.617544f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLdn3Joint", {0.01702537f, 0.07695293f, 0.00556526f}, {-0.34127933f, 0.34129634f, 0.61928457f, 0.61929947f}, {1.00000095f, 1.0f, 1.0f}},
 {"lipLdn4Joint", {0.0178686f, 0.07839521f, 0.00304473f}, {-0.38302928f, 0.3830606f, 0.5943315f, 0.59441f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipLup1Joint", {0.01473406f, 0.07423314f, 0.01026904f}, {-0.21432577f, 0.21433295f, 0.67380953f, 0.67387432f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipLup2Joint", {0.0126602f, 0.0771711f, 0.00823687f}, {-0.20964225f, 0.21739888f, 0.67286944f, 0.67530334f}, {1.00000095f, 1.0f, 0.99999899f}},
 {"lipLup3Joint", {0.01150548f, 0.08026984f, 0.00596425f}, {-0.23285711f, 0.22909479f, 0.66896212f, 0.66766971f}, {0.99999899f, 0.99999899f, 1.0f}},
 {"lipLup4Joint", {0.01096843f, 0.08318007f, 0.00340609f}, {-0.2863878f, 0.28636181f, 0.64652169f, 0.64652044f}, {1.0f, 1.0f, 1.0f}},
 {"lipMdnJoint", {0.01834691f, 0.07914881f, 0.00000022f}, {-0.50000226f, 0.50000912f, 0.49999571f, 0.49999291f}, {1.0f, 1.0f, 1.0f}},
 {"lipMupJoint", {0.01026161f, 0.08484633f, -0.00007589f}, {-0.49998656f, 0.5000174f, 0.50001222f, 0.49998385f}, {1.0f, 1.0f, 1.0f}},
 {"lipRdn1Joint", {0.01387168f, 0.07414034f, -0.01032032f}, {-0.59519553f, 0.59510863f, 0.38185561f, 0.38180402f}, {0.99999899f, 1.0f, 0.99999899f}},
 {"lipRdn2Joint", {0.01551943f, 0.07543494f, -0.00791475f}, {-0.61761338f, 0.61756241f, 0.34437725f, 0.34434697f}, {1.0f, 1.00000095f, 1.0f}},
 {"lipRdn3Joint", {0.01687067f, 0.07694359f, -0.00554175f}, {-0.61930376f, 0.6193164f, 0.34125629f, 0.34125385f}, {1.0f, 1.00000095f, 1.00000095f}},
 {"lipRdn4Joint", {0.01780736f, 0.07839873f, -0.0030602f}, {-0.59443003f, 0.59439278f, 0.38296792f, 0.38299572f}, {1.0f, 1.0f, 1.00000095f}},
 {"lipRup1Joint", {0.01390286f, 0.07415646f, -0.01030482f}, {-0.67384058f, 0.67387402f, 0.21425556f, 0.21430637f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup2Joint", {0.01224909f, 0.07718447f, -0.00820478f}, {-0.67411548f, 0.67412513f, 0.21346776f, 0.21343695f}, {1.0f, 1.0f, 0.99999899f}},
 {"lipRup3Joint", {0.01140369f, 0.08029014f, -0.00593841f}, {-0.66832656f, 0.66832852f, 0.23094448f, 0.2309572f}, {1.00000095f, 1.0f, 1.00000095f}},
 {"lipRup4Joint", {0.01074173f, 0.08318253f, -0.00338739f}, {-0.64647287f, 0.64650798f, 0.28641927f, 0.28646865f}, {1.00000203f, 1.00000095f, 1.00000203f}},
};

static_assert(std::size(PerlicaOpenMouth) == std::size(PerlicaRestMouth));

inline constexpr float ReferenceEyeSpan = 0.0533f;
inline constexpr float ReferenceMouthWidth = 0.02059f;
inline constexpr float DegreesToRadians = 0.01745329252f;
inline constexpr float EyeRollUpDegrees = 11.5f;
inline constexpr float EyeCrossInwardDegrees = 5.5f;
inline constexpr float HighlightScaleMin = 0.12f;
inline constexpr float PupilScaleMin = 0.82f;
inline constexpr float FallbackJawOpenDegrees = 18.0f;

inline PoseMath::Vector3 Add(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline PoseMath::Vector3 Subtract(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline PoseMath::Vector3 Scale(PoseMath::Vector3 v, float s) {
 return {v.x * s, v.y * s, v.z * s};
}
inline float Dot(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline PoseMath::Vector3 Cross(PoseMath::Vector3 a, PoseMath::Vector3 b) {
 return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float Length(PoseMath::Vector3 v) {
 return std::sqrt(Dot(v, v));
}
inline bool Normalize(PoseMath::Vector3& v) {
 const float len = Length(v);
 if (!std::isfinite(len) || len < 1e-6f) return false;
 v = Scale(v, 1.f / len);
 return true;
}

inline PoseMath::Quaternion AxisAngle(PoseMath::Vector3 axis, float radians) {
 if (!Normalize(axis) || !std::isfinite(radians)) return {};
 const float half = radians * 0.5f;
 const float s = std::sin(half);
 return {axis.x * s, axis.y * s, axis.z * s, std::cos(half)};
}

// Enforce strict priority: MouthAttachment > EaiExpression > GameDefault.
inline ChannelPriority ResolvePriority(bool ahegaoEnabled, bool mouthAttachmentActive) {
 ChannelPriority result;
 if (ahegaoEnabled) {
  result.eyes = PriorityLayer::EaiExpression;
  result.mouth = mouthAttachmentActive ? PriorityLayer::MouthAttachment : PriorityLayer::EaiExpression;
 } else {
  result.eyes = PriorityLayer::GameDefault;
  result.mouth = mouthAttachmentActive ? PriorityLayer::MouthAttachment : PriorityLayer::GameDefault;
 }
 return result;
}

inline BlendWeights StepWeights(BlendWeights current, bool ahegaoEnabled, bool mouthAttachmentActive, float dt) {
 const float clampedDt = (std::isfinite(dt) && dt > 0.f) ? std::min(dt, 0.05f) : 0.f;
 const float alpha = clampedDt > 0.f ? (1.f - std::exp(-10.f * clampedDt)) : 0.f;
 const float eyeTarget = ahegaoEnabled ? 1.f : 0.f;
 current.eye += (eyeTarget - current.eye) * alpha;
 if (!ahegaoEnabled && current.eye < 0.001f) current.eye = 0.f;
 if (ahegaoEnabled && current.eye > 0.999f) current.eye = 1.f;

 if (mouthAttachmentActive) {
  // Yield mouth/tongue immediately when mouth attachment takes priority.
  current.mouth = 0.f;
 } else {
  const float mouthTarget = ahegaoEnabled ? 1.f : 0.f;
  current.mouth += (mouthTarget - current.mouth) * alpha;
  if (!ahegaoEnabled && current.mouth < 0.001f) current.mouth = 0.f;
  if (ahegaoEnabled && current.mouth > 0.999f) current.mouth = 1.f;
 }
 return current;
}

inline HeadFrame ComputeHeadFrame(PoseMath::Vector3 eyeLeftPos, PoseMath::Vector3 eyeRightPos, PoseMath::Vector3 mouthAnchorPos) {
 HeadFrame frame;
 if (!PoseMath::Finite(eyeLeftPos) || !PoseMath::Finite(eyeRightPos) || !PoseMath::Finite(mouthAnchorPos)) return frame;
 auto right = Subtract(eyeRightPos, eyeLeftPos);
 const float eyeSpan = Length(right);
 if (!std::isfinite(eyeSpan) || eyeSpan < 0.01f || eyeSpan > 0.3f) return frame;
 right = Scale(right, 1.f / eyeSpan);

 const auto midEyes = Scale(Add(eyeLeftPos, eyeRightPos), 0.5f);
 auto up = Subtract(midEyes, mouthAnchorPos);
 up = Subtract(up, Scale(right, Dot(up, right)));
 if (!Normalize(up)) return frame;

 auto forward = Cross(right, up);
 if (!Normalize(forward)) return frame;
 // Ensure forward points from the eyeball centers toward the lips on the face front.
 const auto faceFront = Subtract(mouthAnchorPos, midEyes);
 if (Dot(forward, faceFront) < 0.f) forward = Scale(forward, -1.f);

 frame.right = right;
 frame.up = up;
 frame.forward = forward;
 frame.eyeScale = std::clamp(eyeSpan / ReferenceEyeSpan, 0.5f, 2.0f);
 frame.valid = true;
 return frame;
}

// Returns a rotation in Bip001_Head local space that rolls the eye UP and INWARD (cross-eyed).
// Left-multiply onto eye localRotation: newLocalRot = Multiply(delta, baseLocalRot).
inline PoseMath::Quaternion EyeDeltaRotation(const HeadFrame& frame, bool leftEye, float weight) {
 if (!frame.valid || !std::isfinite(weight) || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f);
 // AxisAngle(Cross(forward, up), +angle) always rotates forward toward +up.
 const auto pitchAxis = Cross(frame.forward, frame.up);
 const auto pitch = AxisAngle(pitchAxis, EyeRollUpDegrees * DegreesToRadians * w);
 // AxisAngle(Cross(forward, right), +angle) always rotates forward toward +right (inward for left eye).
 const auto yawAxis = Cross(frame.forward, frame.right);
 const float yawSign = leftEye ? 1.f : -1.f;
 const auto yaw = AxisAngle(yawAxis, yawSign * EyeCrossInwardDegrees * DegreesToRadians * w);
 return PoseMath::Multiply(yaw, pitch);
}

inline PoseMath::Quaternion FallbackJawDelta(const HeadFrame& frame, float weight) {
 if (!frame.valid || !std::isfinite(weight) || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f);
 // Opposite of eye-up pitch: rotates forward toward -up (downward).
 const auto openAxis = Cross(frame.up, frame.forward);
 return AxisAngle(openAxis, FallbackJawOpenDegrees * DegreesToRadians * w);
}

inline PoseMath::Vector3 HighlightScale(PoseMath::Vector3 base, float weight) {
 const float s = 1.f + (HighlightScaleMin - 1.f) * std::clamp(weight, 0.f, 1.f);
 return Scale(base, s);
}

inline PoseMath::Vector3 PupilScale(PoseMath::Vector3 base, float weight) {
 const float s = 1.f + (PupilScaleMin - 1.f) * std::clamp(weight, 0.f, 1.f);
 return Scale(base, s);
}

// Lower eyelid lift (eyeLf06..08Joint / eyeRt06..08Joint have no eyelashes, avoiding clipping).
inline PoseMath::Vector3 LowerLidOffset(const HeadFrame& frame, int lidIndex, float weight) {
 if (!frame.valid || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, fwdMm = 0.f;
 if (lidIndex == 7) {
  upMm = 2.4f;
  fwdMm = 1.0f;
 } else if (lidIndex == 6 || lidIndex == 8) {
  upMm = 1.4f;
  fwdMm = 0.6f;
 } else {
  return {};
 }
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.forward, fwdMm * 0.001f * w));
}

// Worried / pleasured upturned inner brows and downturned outer brows.
inline PoseMath::Vector3 BrowOffset(const HeadFrame& frame, bool leftSide, bool browLine, int index, float weight) {
 if (!frame.valid || weight <= 0.f) return {};
 const float w = std::clamp(weight, 0.f, 1.f) * frame.eyeScale;
 float upMm = 0.f, inwardMm = 0.f;
 if (browLine) {
  switch (index) {
  case 1: upMm = 3.5f; inwardMm = 1.0f; break;
  case 2: upMm = -0.3f; inwardMm = 0.0f; break;
  case 3: upMm = -2.5f; inwardMm = 0.0f; break;
  default: return {};
  }
 } else {
  switch (index) {
  case 1: upMm = 4.5f; inwardMm = 1.5f; break;
  case 2: upMm = 2.5f; inwardMm = 0.8f; break;
  case 3: upMm = -0.5f; inwardMm = 0.0f; break;
  case 4: upMm = -2.2f; inwardMm = 0.0f; break;
  case 5: upMm = -3.8f; inwardMm = 0.0f; break;
  default: return {};
  }
 }
 const float inwardSign = leftSide ? 1.f : -1.f; // +right is inward for left side
 return Add(Scale(frame.up, upMm * 0.001f * w), Scale(frame.right, inwardSign * inwardMm * 0.001f * w));
}

struct TonguePoseDelta {
 PoseMath::Vector3 positionOffset{};
 PoseMath::Quaternion headRotationDelta{};
};

// Gently protrudes TongueMd01Joint / TongueMd02Joint out over the open lower lip.
inline TonguePoseDelta TongueDelta(const HeadFrame& frame, int segment, float mouthScale, float weight) {
 TonguePoseDelta out;
 if (!frame.valid || weight <= 0.f) return out;
 const float w = std::clamp(weight, 0.f, 1.f);
 const float s = std::clamp(mouthScale > 0.f ? mouthScale : frame.eyeScale, 0.5f, 2.0f) * w;
 float fwdMm = 0.f, downMm = 0.f, pitchDeg = 0.f;
 if (segment == 1) {
  fwdMm = 14.0f;
  downMm = 8.5f;
  pitchDeg = 18.0f;
 } else if (segment == 2) {
  fwdMm = 18.5f;
  downMm = 14.5f;
  pitchDeg = 32.0f;
 } else {
  return out;
 }
 out.positionOffset = Add(Scale(frame.forward, fwdMm * 0.001f * s), Scale(frame.up, -downMm * 0.001f * s));
 const auto pitchDownAxis = Cross(frame.up, frame.forward);
 out.headRotationDelta = AxisAngle(pitchDownAxis, pitchDeg * DegreesToRadians * w);
 return out;
}

struct BoneTransform {
 PoseMath::Vector3 position{};
 PoseMath::Quaternion rotation{};
 PoseMath::Vector3 scale{1, 1, 1};
};

// Retargets a calibrated Pelica mouth pose delta onto any compatible Endfield face rig.
inline BoneTransform CalibratedMouthOutput(
 const BoneTransform& current,
 const NativeMouthPoseBone& rest,
 const NativeMouthPoseBone& open,
 float mouthTravelScale,
 float weight) {
 const float w = std::clamp(weight, 0.f, 1.f);
 BoneTransform out = current;
 if (w <= 0.f) return out;
 const float scale = std::clamp(mouthTravelScale > 0.f ? mouthTravelScale : 1.f, 0.5f, 2.0f);
 const auto posDelta = Subtract(open.position, rest.position);
 out.position = Add(current.position, Scale(posDelta, scale * w));

 auto restRot = rest.rotation;
 auto openRot = open.rotation;
 auto curRot = current.rotation;
 if (PoseMath::Normalize(restRot) && PoseMath::Normalize(openRot) && PoseMath::Normalize(curRot)) {
  const auto fullDelta = PoseMath::Multiply(PoseMath::Inverse(restRot), openRot);
  const auto blendedDelta = PoseMath::Nlerp(PoseMath::Quaternion{}, fullDelta, w);
  out.rotation = PoseMath::Multiply(curRot, blendedDelta);
  PoseMath::Normalize(out.rotation);
 }

 auto ratio = [](float o, float r) {
  return (std::isfinite(o) && std::isfinite(r) && std::abs(r) > 1e-4f) ? std::clamp(o / r, 0.1f, 3.f) : 1.f;
 };
 out.scale = {
  current.scale.x * (1.f + (ratio(open.scale.x, rest.scale.x) - 1.f) * w),
  current.scale.y * (1.f + (ratio(open.scale.y, rest.scale.y) - 1.f) * w),
  current.scale.z * (1.f + (ratio(open.scale.z, rest.scale.z) - 1.f) * w)
 };
 return out;
}

} // namespace AhegaoExpression
