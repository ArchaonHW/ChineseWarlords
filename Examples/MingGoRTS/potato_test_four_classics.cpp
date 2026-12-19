#include "Campaign/Narrative/FourClassics.h"

#include <cstdio>
#include <string>

#ifndef POTATO_FOUR_CLASSICS_DIR
#define POTATO_FOUR_CLASSICS_DIR "assets/classics"
#endif

using Potato::Campaign::FourClassicsLibrary;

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
    FourClassicsLibrary library;
    const auto loaded = FourClassicsLibrary::Load(
        POTATO_FOUR_CLASSICS_DIR, library);
    Check(loaded.ok, "load versioned Four Great Classical Novels content");
    Check(loaded.rejected.empty(), "all shipped novels validate");
    Check(library.Size() == 4, "four novels are registered");

    const auto* waterMargin = library.Find("shuihu");
    Check(waterMargin && waterMargin->title == "水滸傳" &&
              waterMargin->source.find("楔子") != std::string::npos,
          "register Water Margin with its opening source");

    const auto* threeKingdoms = library.Find("sanguo");
    Check(threeKingdoms && threeKingdoms->title == "三國演義" &&
              threeKingdoms->summary.find("桃園") != std::string::npos,
          "register Romance of the Three Kingdoms");

    const auto* journeyWest = library.Find("xiyou");
    Check(journeyWest && journeyWest->title == "西遊記" &&
              journeyWest->author.find("吳承恩") != std::string::npos,
          "register Journey to the West and its traditional attribution");

    const auto* redChamber = library.Find("honglou");
    Check(redChamber && redChamber->title == "紅樓夢" &&
              redChamber->source.find("第一回") != std::string::npos,
          "register Dream of the Red Chamber with its opening source");

    bool complete = true;
    for (const auto& entry : library.Entries()) {
        complete = complete && !entry.id.empty() &&
                   !entry.title.empty() && !entry.author.empty() &&
                   !entry.summary.empty() && !entry.excerpt.empty() &&
                   !entry.source.empty();
    }
    Check(complete, "every novel has an author, summary and citation");

    if (failures == 0) {
        std::puts("All Four Great Classical Novels checks passed.");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
