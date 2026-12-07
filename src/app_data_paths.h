#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace EaiPaths {

inline std::filesystem::path AppDataDir(const std::filesystem::path& localAppData) {
 if (localAppData.empty()) return {};
 return localAppData / L"AnimationImporter" / L"Endfield";
}

inline std::filesystem::path LegacyAppDataDir(const std::filesystem::path& localAppData) {
 if (localAppData.empty()) return {};
 return localAppData / L"BetterEndfield" / L"Interaction";
}

inline bool HasLegacyAppData(const std::filesystem::path& localAppData) {
 std::error_code ec;
 const auto legacy = LegacyAppDataDir(localAppData);
 if (legacy.empty() || !std::filesystem::exists(legacy, ec) || !std::filesystem::is_directory(legacy, ec)) return false;
 auto it = std::filesystem::directory_iterator(legacy, ec);
 return !ec && it != std::filesystem::directory_iterator();
}

inline bool MoveFileCrossVolume(const std::filesystem::path& src, const std::filesystem::path& dst, std::string& errorDetail) {
 if (MoveFileExW(src.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
 const DWORD err = GetLastError();
 if (err != ERROR_NOT_SAME_DEVICE && err != ERROR_ACCESS_DENIED) {
  errorDetail = "Win32 move error " + std::to_string(err);
  return false;
 }
 std::error_code ec;
 std::filesystem::copy_file(src, dst, std::filesystem::copy_options::overwrite_existing, ec);
 if (ec) {
  errorDetail = ec.message();
  return false;
 }
 std::filesystem::remove(src, ec);
 if (ec) {
  errorDetail = ec.message();
  return false;
 }
 return true;
}

inline bool MigrateLegacyAppData(const std::filesystem::path& localAppData, std::string& errorDetail) {
 namespace fs = std::filesystem;
 errorDetail.clear();
 const auto legacy = LegacyAppDataDir(localAppData);
 const auto target = AppDataDir(localAppData);
 if (legacy.empty() || target.empty()) {
  errorDetail = "Empty local app data path";
  return false;
 }
 std::error_code ec;
 if (!fs::exists(legacy, ec) || !fs::is_directory(legacy, ec)) return true;

 // Fast atomic directory rename when the new folder does not exist yet.
 if (!fs::exists(target, ec) && !ec) {
  fs::create_directories(target.parent_path(), ec);
  if (!ec && MoveFileExW(legacy.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH)) {
   return true;
  }
 }

 fs::create_directories(target, ec);
 if (ec) {
  errorDetail = ec.message();
  return false;
 }

 const auto stamp = std::to_wstring(
  std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
 std::vector<fs::path> dirs;
 for (fs::recursive_directory_iterator it(legacy, ec), end; !ec && it != end; it.increment(ec)) {
  const auto& entry = *it;
  const auto rel = fs::relative(entry.path(), legacy, ec);
  if (ec || rel.empty()) return false;
  const auto dst = target / rel;
  if (entry.is_directory(ec)) {
   dirs.push_back(entry.path());
   fs::create_directories(dst, ec);
   if (ec) {
    errorDetail = ec.message();
    return false;
   }
   continue;
  }
  if (!entry.is_regular_file(ec)) continue;
  fs::create_directories(dst.parent_path(), ec);
  if (ec) {
   errorDetail = ec.message();
   return false;
  }
  if (fs::exists(dst, ec)) {
   const auto backup = target / L"_MigrationBackup" / stamp / rel;
   fs::create_directories(backup.parent_path(), ec);
   if (ec) {
    errorDetail = ec.message();
    return false;
   }
   if (!MoveFileCrossVolume(dst, backup, errorDetail)) return false;
  }
  if (!MoveFileCrossVolume(entry.path(), dst, errorDetail)) return false;
 }
 if (ec) {
  errorDetail = ec.message();
  return false;
 }

 for (auto it = dirs.rbegin(); it != dirs.rend(); ++it) {
  std::error_code rmEc;
  fs::remove(*it, rmEc);
 }
 std::error_code rmRootEc;
 fs::remove(legacy, rmRootEc);
 return true;
}

}  // namespace EaiPaths
