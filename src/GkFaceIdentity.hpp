#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace GakuMotion::face_identity
{
    inline bool IsBaseFaceKey(std::string_view key)
    {
        if (key.size() != 14 || key.substr(4, 6) != "-base-") return false;
        const auto code = key.substr(0, 4);
        const auto variant = key.substr(10);
        return std::all_of(code.begin(), code.end(), [](char value) {
            return (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9');
        }) && std::all_of(variant.begin(), variant.end(), [](char value) {
            return value >= '0' && value <= '9';
        });
    }

    inline std::string FacePrefab(std::string_view name)
    {
        constexpr std::string_view prefix = "mdl_chr_", suffix = "_face", clone = "(Clone)";
        if (name.ends_with(clone))
        {
            name.remove_suffix(clone.size());
            if (name.ends_with(' ')) name.remove_suffix(1);
        }
        if (!name.starts_with(prefix) || !name.ends_with(suffix)) return {};
        const auto key = name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
        return IsBaseFaceKey(key) ? std::string(name) : std::string{};
    }

    inline std::string FaceColorTexture(std::string_view name)
    {
        constexpr std::string_view prefix = "t_chr_", suffix = "_fce_col";
        if (!name.starts_with(prefix) || !name.ends_with(suffix)) return {};
        const auto key = name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
        if (!IsBaseFaceKey(key)) return {};
        return "mdl_chr_" + std::string(key) + "_face";
    }

    inline bool Merge(std::string& resolved, const std::string& candidate)
    {
        if (candidate.empty()) return true;
        if (resolved.empty()) resolved = candidate;
        return resolved == candidate;
    }
}
