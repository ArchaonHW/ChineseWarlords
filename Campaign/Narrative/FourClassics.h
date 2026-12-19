#pragma once

#include "Gameplay/Result.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Potato::Campaign {

struct FourClassicsEntry {
    std::string id;
    std::string title;
    std::string author;
    std::string summary;
    std::string excerpt;
    std::string source;
};

struct FourClassicsRejected {
    std::filesystem::path path;
    std::string error;
    std::string reason;
};

struct FourClassicsLoadResult {
    bool ok = false;
    std::string error;
    std::string reason;
    std::vector<FourClassicsRejected> rejected;
};

// Immutable campaign reference content for the four classical novels.
// It is loaded at launch and never enters deterministic battle state.
class FourClassicsLibrary {
public:
    static constexpr std::string_view SCHEMA = "potato.classics/1";
    static constexpr std::size_t MAX_ENTRIES = 128;

    static FourClassicsLoadResult Load(const std::filesystem::path& dir,
                                        FourClassicsLibrary& out);

    const FourClassicsEntry* Find(std::string_view id) const;
    const std::vector<FourClassicsEntry>& Entries() const {
        return entries_;
    }
    std::size_t Size() const { return entries_.size(); }

private:
    std::vector<FourClassicsEntry> entries_;
};

} // namespace Potato::Campaign
