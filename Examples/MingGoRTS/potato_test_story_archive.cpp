#include "Campaign/Narrative/StoryArchive.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#ifndef POTATO_STORY_ARCHIVE_DIR
#define POTATO_STORY_ARCHIVE_DIR "assets/stories"
#endif

using Potato::Campaign::StoryArchiveLibrary;

namespace {
int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}
} // namespace

int main() {
    StoryArchiveLibrary library;
    const auto loaded = StoryArchiveLibrary::Load(
        POTATO_STORY_ARCHIVE_DIR, library);
    Check(loaded.ok && loaded.rejected.empty(),
          "load all versioned Republican story archives");
    Check(library.Size() == 4,
          "register the first four Republican story archives");

    const auto* story = library.Find("huanghuagang");
    Check(story && story->title == "黃花崗七十二烈士" &&
              story->period == "1911-04-27（辛亥年三月廿九日）",
          "register the first story with its verified date");
    Check(story && story->sources.size() >= 2,
          "include multiple historical source references");
    Check(story && story->beats.size() >= 3,
          "separate historical record and authored viewpoints");

    bool sourcedFacts = story != nullptr;
    bool optionalFolklore = false;
    if (story) {
        for (const auto& beat : story->beats) {
            if (beat.kind == "historical") {
                sourcedFacts = sourcedFacts &&
                               story->FindSource(beat.sourceId) != nullptr;
            }
            if (beat.kind == "folklore") {
                optionalFolklore = optionalFolklore ||
                    (beat.optional && !beat.affectsOutcome);
            }
        }
    }
    Check(sourcedFacts, "historical beats cite registered sources");
    Check(optionalFolklore,
          "folklore is optional and cannot affect story outcome");
    Check(story && story->objectives.size() >= 3,
          "include non-combat prototype objectives");

    const auto* wuchang = library.Find("wuchang");
    Check(wuchang && wuchang->title == "武昌首義" &&
              wuchang->period == "1911-10-10 至 1911-10-11",
          "register the Wuchang story with its dated opening events");
    Check(wuchang && wuchang->sources.size() >= 2,
          "include official and contemporary Wuchang source references");
    bool sourcedWuchangFacts = wuchang != nullptr;
    if (wuchang) {
        for (const auto& beat : wuchang->beats) {
            if (beat.kind == "historical") {
                sourcedWuchangFacts = sourcedWuchangFacts &&
                    wuchang->FindSource(beat.sourceId) != nullptr;
            }
        }
    }
    Check(sourcedWuchangFacts,
          "Wuchang historical beats cite registered sources");
    Check(wuchang && wuchang->objectives.size() >= 2,
          "include non-combat Wuchang prototype objectives");

    const auto* yangxia = library.Find("yangxia");
    Check(yangxia && yangxia->title == "陽夏保衛戰" &&
              yangxia->period == "1911-10-18 至 1911-11-27",
          "register the Yangxia story with its documented date range");
    Check(yangxia && yangxia->sources.size() >= 2,
          "include government archive and museum references for Yangxia");
    bool sourcedYangxiaFacts = yangxia != nullptr;
    if (yangxia) {
        for (const auto& beat : yangxia->beats) {
            if (beat.kind == "historical") {
                sourcedYangxiaFacts = sourcedYangxiaFacts &&
                    yangxia->FindSource(beat.sourceId) != nullptr;
            }
        }
    }
    Check(sourcedYangxiaFacts,
          "Yangxia historical beats cite registered sources");
    Check(yangxia && yangxia->objectives.size() >= 2,
          "include non-combat Yangxia prototype objectives");

    const auto* foundation = library.Find("republic_foundation");
    Check(foundation && foundation->title == "民國肇建" &&
              foundation->period == "1911-12-29 至 1912-03-11",
          "register the Republic foundation story and date range");
    Check(foundation && foundation->sources.size() >= 3,
          "include official references for the constitutional transition");
    bool sourcedFoundationFacts = foundation != nullptr;
    if (foundation) {
        for (const auto& beat : foundation->beats) {
            if (beat.kind == "historical") {
                sourcedFoundationFacts = sourcedFoundationFacts &&
                    foundation->FindSource(beat.sourceId) != nullptr;
            }
        }
    }
    Check(sourcedFoundationFacts,
          "Republic foundation historical beats cite registered sources");
    Check(foundation && foundation->objectives.size() >= 2,
          "include non-combat Republic foundation prototype objectives");

    const auto unique = std::chrono::steady_clock::now()
                            .time_since_epoch().count();
    const auto badDir = std::filesystem::temp_directory_path() /
                        ("potato_story_archive_" +
                         std::to_string(unique));
    std::error_code ec;
    std::filesystem::create_directories(badDir, ec);
    Check(!ec, "create invalid-schema fixture directory");
    if (!ec) {
        std::ofstream bad(badDir / "bad.json", std::ios::binary);
        bad << R"json({"schema":"potato.storyarchive/99"})json";
        bad.close();
        const auto rejected = StoryArchiveLibrary::Load(badDir, library);
        Check(!rejected.ok && !rejected.rejected.empty(),
              "reject an unsupported story archive schema");
        Check(library.Size() == 4 &&
                  library.Find("huanghuagang") != nullptr &&
                  library.Find("wuchang") != nullptr &&
                  library.Find("yangxia") != nullptr &&
                  library.Find("republic_foundation") != nullptr,
              "bad schema does not mutate the loaded library");
        std::filesystem::remove_all(badDir, ec);
    }

    if (failures == 0) {
        std::puts("All story archive checks passed.");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
