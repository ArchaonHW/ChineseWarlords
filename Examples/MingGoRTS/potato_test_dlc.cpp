#include "Campaign/Dlc/DlcLibrary.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#ifndef POTATO_DLC_DIR
#define POTATO_DLC_DIR "assets/dlc"
#endif

using Potato::Campaign::DlcLibrary;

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
    DlcLibrary library;
    const auto loaded = DlcLibrary::Load(POTATO_DLC_DIR, library);
    Check(loaded.ok && loaded.rejected.empty(),
          "load the versioned civilization DLC catalog");
    Check(library.Size() == 3,
          "register the civilization, history and presidential content packs");

    const auto* egypt = library.Find("ancient_egypt");
    Check(egypt && egypt->enabled && egypt->title == "尼羅王朝：古埃及文明",
          "enable and identify the Ancient Egypt DLC");
    Check(egypt && egypt->civilization.leader == "拉美西斯二世" &&
              egypt->civilization.era.find("第十九王朝") !=
                  std::string::npos,
          "identify the Ramesside era and featured pharaoh");
    Check(egypt && egypt->units.size() >= 3,
          "include infantry, archery and chariot content concepts");

    bool referencesValid = egypt != nullptr;
    bool hasChariot = false;
    if (egypt) {
        for (const auto& unit : egypt->units) {
            referencesValid = referencesValid &&
                egypt->FindSource(unit.sourceId) != nullptr;
            hasChariot = hasChariot || unit.id == "chariotry";
        }
    }
    Check(referencesValid, "every DLC unit card has a source reference");
    Check(hasChariot, "include a source-backed chariot unit card");

    const auto* threeKingdoms =
        library.Find("three_kingdoms_historical");
    Check(threeKingdoms && threeKingdoms->title == "三國志：漢末鼎立",
          "register historical Three Kingdoms as its own DLC");
    Check(threeKingdoms &&
              threeKingdoms->civilization.name.find("曹魏") !=
                  std::string::npos &&
              threeKingdoms->civilization.name.find("蜀漢") !=
                  std::string::npos &&
              threeKingdoms->civilization.name.find("孫吳") !=
                  std::string::npos,
          "represent Wei, Shu Han and Wu as the historical regimes");
    Check(threeKingdoms &&
              threeKingdoms->civilization.summary.find("三國演義") !=
                  std::string::npos &&
              threeKingdoms->civilization.summary.find("不會直接列作史實") !=
                  std::string::npos,
          "keep historical records distinct from the Romance novel");
    Check(threeKingdoms && threeKingdoms->factions.size() == 3 &&
              threeKingdoms->factions[0].name == "曹魏" &&
              threeKingdoms->factions[1].name == "蜀漢" &&
              threeKingdoms->factions[2].name == "孫吳",
          "model the three historical regimes as separate factions");
    bool factionsHaveSources = threeKingdoms != nullptr;
    if (threeKingdoms) {
        for (const auto& faction : threeKingdoms->factions) {
            factionsHaveSources = factionsHaveSources &&
                threeKingdoms->FindSource(faction.sourceId) != nullptr;
        }
    }
    Check(factionsHaveSources,
          "each historical faction resolves to its source");
    Check(threeKingdoms && threeKingdoms->units.size() >= 3 &&
              threeKingdoms->FindSource("sanguozhi_primary_text") != nullptr,
          "include source-backed historical content cards");

    const auto* presidents = library.Find("republic_presidents_early");
    Check(presidents && presidents->title == "民國大總統組合包" &&
              presidents->units.empty(),
          "register the presidential pack without inventing combat units");
    Check(presidents && presidents->figures.size() == 3 &&
              presidents->figures[0].name == "孫中山" &&
              presidents->figures[0].office.find("臨時大總統") !=
                  std::string::npos &&
              presidents->figures[1].name == "袁世凱" &&
              presidents->figures[2].name == "黎元洪" &&
              presidents->figures[2].period.find("1922年至1923年") !=
                  std::string::npos,
          "distinguish presidents, offices and nonconsecutive terms");
    bool figuresHaveSources = presidents != nullptr;
    if (presidents) {
        for (const auto& figure : presidents->figures) {
            figuresHaveSources = figuresHaveSources &&
                presidents->FindSource(figure.sourceId) != nullptr;
        }
    }
    Check(figuresHaveSources,
          "each presidential figure resolves to a historical source");

    const auto unique = std::chrono::steady_clock::now()
                            .time_since_epoch().count();
    const auto badDir = std::filesystem::temp_directory_path() /
                        ("potato_dlc_" + std::to_string(unique));
    std::error_code ec;
    std::filesystem::create_directories(badDir, ec);
    Check(!ec, "create invalid DLC schema fixture");
    if (!ec) {
        std::ofstream bad(badDir / "bad.json", std::ios::binary);
        bad << R"json({"schema":"potato.dlc/99"})json";
        bad.close();
        const auto rejected = DlcLibrary::Load(badDir, library);
        Check(!rejected.ok && !rejected.rejected.empty(),
              "reject an unsupported DLC schema");
        Check(library.Size() == 3 &&
                  library.Find("ancient_egypt") != nullptr &&
                  library.Find("three_kingdoms_historical") != nullptr &&
                  library.Find("republic_presidents_early") != nullptr,
              "unsupported DLC schema leaves the loaded catalog unchanged");
        std::ofstream badFactionFile(badDir / "bad.json",
                                     std::ios::binary | std::ios::trunc);
        badFactionFile << R"json({"schema":"potato.dlc/1","id":"bad_faction_pack",
          "title":"bad","version":"0.1.0","release_stage":"prototype",
          "enabled":true,"civilization":{"id":"bad","name":"bad",
          "era":"bad","leader":"bad","leader_reign":"bad",
          "summary":"bad"},"factions":[{"id":"bad","name":"bad",
          "capital":"bad","leader":"bad","period":"bad",
          "description":"bad","source_id":"missing"}],"units":[{
          "id":"unit","name":"unit","role":"role",
          "description":"description","source_id":"source"}],
          "sources":[{"id":"source","title":"source",
          "url":"https://example.org/source"}]})json";
        badFactionFile.close();
        const auto badFaction = DlcLibrary::Load(badDir, library);
        Check(!badFaction.ok && !badFaction.rejected.empty(),
              "reject a faction card with an unknown source reference");
        Check(library.Size() == 3 &&
                  library.Find("three_kingdoms_historical") != nullptr,
              "invalid faction cards leave the active catalog unchanged");
        std::filesystem::remove_all(badDir, ec);
    }

    if (failures == 0) {
        std::puts("All civilization DLC checks passed.");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
