#pragma once
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace phony { struct panim_clip { std::string name; float duration{}; }; struct panim { std::vector<panim_clip> clips; void save(const std::filesystem::path&) const; [[nodiscard]] static panim load(std::span<const std::byte>); [[nodiscard]] static panim load(const std::filesystem::path&); }; }
