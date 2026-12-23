#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Potato::Campaign {

struct StoryArchiveSource {
    std::string id;
    std::string title;
    std::string url;
};

struct StoryArchiveBeat {
    std::string id;
    std::string kind;
    std::string speaker;
    std::string text;
    std::string sourceId;
    bool optional = false;
    bool affectsOutcome = false;
};

struct StoryArchiveObjective {
    std::string id;
    std::string title;
    std::string description;
    bool nonCombat = false;
};

struct StoryArchiveEntry {
    std::string id;
    std::string title;
    std::string period;
    std::string summary;
    std::vector<StoryArchiveSource> sources;
    std::vector<StoryArchiveBeat> beats;
    std::vector<StoryArchiveObjective> objectives;

    const StoryArchiveSource* FindSource(std::string_view sourceId) const;
};

struct RejectedStoryArchive {
    std::filesystem::path path;
    std::string error;
    std::string reason;
};

struct StoryArchiveLoadResult {
    bool ok = false;
    std::string error;
    std::string reason;
    std::vector<RejectedStoryArchive> rejected;
};

// Read-only, source-labeled story prototype content. Loading is
// transactional so malformed schema never replaces the active archive.
class StoryArchiveLibrary {
public:
    static constexpr std::string_view SCHEMA = "potato.storyarchive/1";
    static constexpr std::size_t MAX_ENTRIES = 32;

    static StoryArchiveLoadResult Load(const std::filesystem::path& dir,
                                       StoryArchiveLibrary& out);

    const StoryArchiveEntry* Find(std::string_view id) const;
    const std::vector<StoryArchiveEntry>& Entries() const {
        return entries_;
    }
    std::size_t Size() const { return entries_.size(); }

private:
    std::vector<StoryArchiveEntry> entries_;
};

} // namespace Potato::Campaign
