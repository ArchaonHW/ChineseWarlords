#pragma once

#include "Gameplay/Result.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Potato::Campaign {

// Read-only, boot-time registry for source-cited Shan Hai Jing codex
// entries. It belongs to Campaign content and is never persisted into
// deterministic battle state.
struct ShanhaiEntry {
    std::string id;
    std::string section;
    std::string name;
    std::string description;
    std::string excerpt;
    std::string source;
};

struct ShanhaiRejected {
    std::filesystem::path path;
    std::string error;
    std::string reason;
};

struct ShanhaiLoadResult {
    bool ok = false;
    std::string error;
    std::string reason;
    std::vector<ShanhaiRejected> rejected;
};

class ShanhaiLibrary {
public:
    static constexpr std::string_view SCHEMA = "potato.shanhaijing/1";
    static constexpr std::size_t MAX_ENTRIES = 128;
    static constexpr std::size_t MAX_ID_LEN = 64;
    static constexpr std::size_t MAX_SECTION_LEN = 64;
    static constexpr std::size_t MAX_NAME_LEN = 64;
    static constexpr std::size_t MAX_DESCRIPTION_LEN = 2048;
    static constexpr std::size_t MAX_EXCERPT_LEN = 512;
    static constexpr std::size_t MAX_SOURCE_LEN = 128;

    // JSON files are read in sorted path order. A malformed file is
    // isolated in rejected[] while valid entries continue to load.
    static ShanhaiLoadResult Load(const std::filesystem::path& dir,
                                  ShanhaiLibrary& out);

    const ShanhaiEntry* Find(std::string_view id) const;
    const std::vector<ShanhaiEntry>& Entries() const {
        return entries_;
    }
    std::size_t Size() const { return entries_.size(); }

private:
    std::vector<ShanhaiEntry> entries_;
};

} // namespace Potato::Campaign
