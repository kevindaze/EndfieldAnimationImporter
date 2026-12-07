#pragma once
#include "ahegao_expression.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>

namespace AhegaoExpression {

inline nlohmann::json EncodeStudioJson(const StudioState& studio, std::string_view versionStr = "3.12.5") {
 using Json = nlohmann::json;
 auto r3 = [](float v) { return std::round(static_cast<double>(v) * 1000.0) / 1000.0; };

 Json overridesJson = Json::object();
 for (const auto& ov : studio.characterOverrides) {
  if (ov.characterId.empty()) continue;
  overridesJson[ov.characterId] = {
   {"name", ov.characterName},
   {"enabled", ov.enabled},
   {"max_roll_up_deg", r3(ov.maxRollUpDeg)},
   {"cross_scale", r3(ov.crossScale)},
   {"lid_close_scale", r3(ov.lidCloseScale)},
   {"mouth_scale", r3(ov.mouthScale)}
  };
 }

 Json slotsJson = Json::array();
 for (int i = 0; i < StudioSlotCount; ++i) {
  const auto& s = studio.slots[static_cast<size_t>(i)];
  slotsJson.push_back({
   {"index", i},
   {"id", StudioSlotId(i)},
   {"label", StudioSlotLabelUtf8(i)},
   {"modified", s.modified},
   {"blush_channel", NormalizeBlushChannel(s.blushChannel)},
   {"blush_cap", r3(s.blushCap)},
   {"blush", r3(s.blush)},
   {"eyes_brows", {
    {"gaze_up", r3(s.gazeUp)},
    {"gaze_cross", r3(s.gazeCross)},
    {"gaze_down", r3(s.gazeDown)},
    {"pupil_shrink", r3(s.shrink)},
    {"tremor", r3(s.tremor)},
    {"eye_close", r3(s.eyeClose)},
    {"eye_smile", r3(s.eyeSmile)},
    {"eye_attack", r3(s.eyeAttack)},
    {"brow_sad", r3(s.browSad)},
    {"brow_angry", r3(s.browAngry)},
    {"brow_offset", r3(s.browOffset)}
   }},
   {"vowels", {
    {"A", r3(s.mouthA)},
    {"I", r3(s.mouthI)},
    {"U", r3(s.mouthU)},
    {"E", r3(s.mouthE)},
    {"O", r3(s.mouthO)}
   }},
   {"mouth_micro_mm", {
    {"lower_center_up", r3(s.lowerCenterUpMm)},
    {"upper_center_up", r3(s.upperCenterUpMm)},
    {"corner_up", r3(s.cornerUpMm)},
    {"corner_wide", r3(s.cornerWideMm)},
    {"arch_narrow", r3(s.archNarrow)},
    {"lower_mid_pinch", r3(s.lowerMidPinchMm)},
    {"lips_fwd", r3(s.lipsFwdMm)},
    {"teeth_up", r3(s.teethUpMm)},
    {"jaw_deg", r3(s.jawDeg)},
    {"breath_amp", r3(s.breathAmp)}
   }},
   {"tongue", {
    {"weight", r3(s.tongue)},
    {"fwd_offset_mm", r3(s.tongueFwdMm)},
    {"up_offset_mm", r3(s.tongueUpMm)}
   }}
  });
 }

 return {
  {"schema", 1},
  {"version", std::string(versionStr)},
  {"active_slot", std::clamp(studio.activeSlot, 0, StudioSlotCount - 1)},
  {"global_limits", {
   {"max_roll_up_deg", r3(studio.globalMaxRollUpDeg)},
   {"max_cross_deg", r3(studio.globalMaxCrossDeg)},
   {"max_dazed_down_deg", r3(studio.globalMaxDownDeg)}
  }},
  {"character_overrides", std::move(overridesJson)},
  {"slots", std::move(slotsJson)}
 };
}

inline bool DecodeStudioJson(const nlohmann::json& doc, StudioState& outStudio) {
 if (!doc.is_object() || doc.value("schema", 0) != 1) return false;
 StudioState next = MakeDefaultStudioState();
 next.previewEnabled = outStudio.previewEnabled;
 next.activeSlot = doc.value("active_slot", outStudio.activeSlot);
 if (next.activeSlot < 0 || next.activeSlot >= StudioSlotCount) next.activeSlot = 0;

 if (auto gl = doc.find("global_limits"); gl != doc.end() && gl->is_object()) {
  next.globalMaxRollUpDeg = std::clamp(gl->value("max_roll_up_deg", next.globalMaxRollUpDeg), 0.f, 20.f);
  next.globalMaxCrossDeg = std::clamp(gl->value("max_cross_deg", next.globalMaxCrossDeg), 0.f, 15.f);
  next.globalMaxDownDeg = std::clamp(gl->value("max_dazed_down_deg", next.globalMaxDownDeg), 0.f, 15.f);
 }

 if (auto ovs = doc.find("character_overrides"); ovs != doc.end() && ovs->is_object()) {
  for (auto it = ovs->begin(); it != ovs->end(); ++it) {
   if (!it.value().is_object() || it.key().empty() || it.key().size() > 120) continue;
   const auto& o = it.value();
   StudioCharacterOverride entry{};
   entry.characterId = it.key();
   entry.characterName = o.value("name", std::string{});
   entry.enabled = o.value("enabled", true);
   entry.maxRollUpDeg = std::clamp(o.value("max_roll_up_deg", EyeRollUpDegrees), 0.5f, 20.f);
   entry.crossScale = std::clamp(o.value("cross_scale", 1.f), 0.2f, 2.0f);
   entry.lidCloseScale = std::clamp(o.value("lid_close_scale", 1.f), 0.1f, 2.0f);
   entry.mouthScale = std::clamp(o.value("mouth_scale", 1.f), 0.4f, 2.0f);
   next.characterOverrides.push_back(std::move(entry));
  }
 }

 if (auto sl = doc.find("slots"); sl != doc.end() && sl->is_array()) {
  for (const auto& item : *sl) {
   if (!item.is_object()) continue;
   int idx = item.value("index", -1);
   if (idx < 0 || idx >= StudioSlotCount) {
    const std::string idStr = item.value("id", std::string{});
    for (int k = 0; k < StudioSlotCount; ++k) {
     if (idStr == StudioSlotId(k)) { idx = k; break; }
    }
   }
   if (idx < 0 || idx >= StudioSlotCount) continue;
   if (IsBakedStudioDefaultSlot(idx) && !item.value("modified", false)) continue;
   auto& s = next.slots[static_cast<size_t>(idx)];
   s.modified = item.value("modified", false);
   s.blushChannel = NormalizeBlushChannel(item.value("blush_channel", s.blushChannel));
   s.blushCap = std::clamp(item.value("blush_cap", s.blushCap), 0.10f, 1.0f);
   s.blush = std::clamp(item.value("blush", s.blush), 0.f, 1.0f);
   if (auto eb = item.find("eyes_brows"); eb != item.end() && eb->is_object()) {
    s.gazeUp = eb->value("gaze_up", s.gazeUp);
    s.gazeCross = eb->value("gaze_cross", s.gazeCross);
    s.gazeDown = eb->value("gaze_down", s.gazeDown);
    s.shrink = eb->value("pupil_shrink", s.shrink);
    s.tremor = eb->value("tremor", s.tremor);
    s.eyeClose = eb->value("eye_close", s.eyeClose);
    s.eyeSmile = eb->value("eye_smile", s.eyeSmile);
    s.eyeAttack = eb->value("eye_attack", s.eyeAttack);
    s.browSad = eb->value("brow_sad", s.browSad);
    s.browAngry = eb->value("brow_angry", s.browAngry);
    s.browOffset = eb->value("brow_offset", s.browOffset);
   }
   if (auto vw = item.find("vowels"); vw != item.end() && vw->is_object()) {
    s.mouthA = vw->value("A", s.mouthA);
    s.mouthI = vw->value("I", s.mouthI);
    s.mouthU = vw->value("U", s.mouthU);
    s.mouthE = vw->value("E", s.mouthE);
    s.mouthO = vw->value("O", s.mouthO);
   }
   if (auto mm = item.find("mouth_micro_mm"); mm != item.end() && mm->is_object()) {
    s.lowerCenterUpMm = mm->value("lower_center_up", s.lowerCenterUpMm);
    s.upperCenterUpMm = mm->value("upper_center_up", s.upperCenterUpMm);
    s.cornerUpMm = mm->value("corner_up", s.cornerUpMm);
    s.cornerWideMm = mm->value("corner_wide", s.cornerWideMm);
    s.archNarrow = mm->value("arch_narrow", s.archNarrow);
    s.lowerMidPinchMm = mm->value("lower_mid_pinch", s.lowerMidPinchMm);
    s.lipsFwdMm = mm->value("lips_fwd", s.lipsFwdMm);
    s.teethUpMm = mm->value("teeth_up", s.teethUpMm);
    s.jawDeg = mm->value("jaw_deg", s.jawDeg);
    s.breathAmp = mm->value("breath_amp", s.breathAmp);
   }
   if (auto tg = item.find("tongue"); tg != item.end() && tg->is_object()) {
    s.tongue = tg->value("weight", s.tongue);
    s.tongueFwdMm = tg->value("fwd_offset_mm", s.tongueFwdMm);
    s.tongueUpMm = tg->value("up_offset_mm", s.tongueUpMm);
   }
   s.Clamp();
   if (IsBakedStudioDefaultSlot(idx)) {
    auto builtIn = MakeDefaultStudioSlot(idx);
    builtIn.modified = true;
    if (s == builtIn) s.modified = false;
   }
  }
 }

 outStudio = std::move(next);
 return true;
}

inline bool SaveStudioFile(const std::filesystem::path& path, const StudioState& studio, std::string_view versionStr = "3.12.5") {
 try {
  if (path.empty()) return false;
  if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
  auto tmp = path;
  tmp += L".tmp";
  const std::string payload = EncodeStudioJson(studio, versionStr).dump(2);
  {
   std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
   out << payload;
   out.flush();
   if (!out.good()) return false;
  }
  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);
  if (ec) {
   std::filesystem::copy_file(tmp, path, std::filesystem::copy_options::overwrite_existing, ec);
   std::error_code rmEc;
   std::filesystem::remove(tmp, rmEc);
   if (ec) return false;
  }
  return true;
 } catch (...) {
  return false;
 }
}

inline bool LoadStudioFile(const std::filesystem::path& path, StudioState& studio) {
 try {
  std::error_code ec;
  if (path.empty() || !std::filesystem::exists(path, ec) || std::filesystem::file_size(path, ec) > 4194304) return false;
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  const auto doc = nlohmann::json::parse(in);
  return DecodeStudioJson(doc, studio);
 } catch (...) {
  return false;
 }
}

} // namespace AhegaoExpression
