#pragma once

#include "registry.hpp"

#include <filesystem>

void saveRegistry(const ParcelRegistry& registry, const std::filesystem::path& path);
ParcelRegistry loadRegistry(const std::filesystem::path& path);
