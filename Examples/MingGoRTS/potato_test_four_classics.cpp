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
    Check(library.Size() == 12, "four novels and eight topic entries are registered");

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

    const auto* needle = library.Find("xiyou_dinghaishenzhen");
    Check(needle && needle->source.find("第三回") != std::string::npos &&
              needle->summary.find("金箍棒") != std::string::npos,
          "register the Sea-Calming Needle from Journey to the West");

    const auto* womenKingdom = library.Find("xiyou_nverguo");
    Check(womenKingdom &&
              womenKingdom->excerpt.find("女國") != std::string::npos,
          "register the Women Kingdom from Journey to the West");

    const auto* emptyCity = library.Find("sanguo_kongchengji");
    Check(emptyCity &&
              emptyCity->source.find("第九十五回") != std::string::npos,
          "register the Empty City stratagem from Three Kingdoms");

    const auto* jadeSeal = library.Find("sanguo_chuanguoyuxi");
    Check(jadeSeal && jadeSeal->excerpt.find("玉璽") != std::string::npos,
          "register the Imperial Jade Seal from Three Kingdoms");

    const auto* liangshan = library.Find("shuihu_liangshanpo");
    Check(liangshan &&
              liangshan->source.find("第十一回") != std::string::npos,
          "register Liangshan Marsh from Water Margin");

    const auto* heavenWay = library.Find("shuihu_titianxingdao");
    Check(heavenWay &&
              heavenWay->summary.find("替天行道") != std::string::npos,
          "register the Heavenly Way tablet from Water Margin");

    const auto* garden = library.Find("honglou_daguanyuan");
    Check(garden && garden->title.find("大觀園") != std::string::npos,
          "register Prospect Garden from Dream of the Red Chamber");

    const auto* gourdCase = library.Find("honglou_huluan");
    Check(gourdCase &&
              gourdCase->excerpt.find("葫蘆案") != std::string::npos,
          "register the Gourd Case from Dream of the Red Chamber");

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
