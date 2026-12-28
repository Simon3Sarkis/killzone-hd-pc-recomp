#pragma once
#include "game.h"
#include <atomic>
#include <memory>
#include <string>
namespace tmx::rt::ps2 {
bool set(const std::string& value);                                    // [picture] effects_style: original or ps2
inline std::atomic<bool> asked{ false };                              // as on the PlayStation 2
inline std::atomic<bool> flashes_changed{ false };                    // the game has read the changed muzzle flashes (ps2_files.cpp)
std::shared_ptr<const FileView> archive(const std::string& guest, u64 bytes, const FileView::Read& file);      // ps2_files.cpp, for game.view
}
