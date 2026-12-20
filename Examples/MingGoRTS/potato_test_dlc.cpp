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
    Check(library.Size() == 1, "register the Ancient Egypt pack");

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
        Check(library.Size() == 1 && library.Find("ancient_egypt") != nullptr,
              "unsupported DLC schema leaves the loaded catalog unchanged");
        std::filesystem::remove_all(badDir, ec);
    }

    if (failures == 0) {
        std::puts("All civilization DLC checks passed.");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
