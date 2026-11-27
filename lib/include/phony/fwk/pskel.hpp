#pragma once
#include <filesystem>
#include <span>
#include <string>
#include <vector>
namespace phony { struct pskel_joint { std::string name; int parent{-1}; }; struct pskel { std::vector<pskel_joint> joints; void save(const std::filesystem::path&) const; [[nodiscard]] static pskel load(std::span<const std::byte>); [[nodiscard]] static pskel load(const std::filesystem::path&); }; }
