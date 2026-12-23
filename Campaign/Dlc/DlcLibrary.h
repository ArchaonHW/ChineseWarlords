#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Potato::Campaign {

struct DlcSource {
    std::string id;
    std::string title;
    std::string url;
};

struct DlcUnitCard {
    std::string id;
    std::string name;
    std::string role;
    std::string description;
    std::string sourceId;
};

struct DlcFactionCard {
    std::string id;
    std::string name;
    std::string capital;
    std::string leader;
    std::string period;
    std::string description;
    std::string sourceId;
};

struct DlcFigureCard {
    std::string id;
    std::string name;
    std::string office;
    std::string period;
    std::string summary;
    std::string sourceId;
};

struct DlcCivilization {
    std::string id;
    std::string name;
    std::string era;
    std::string leader;
    std::string leaderReign;
    std::string summary;
};

struct DlcPack {
    std::string id;
    std::string title;
    std::string version;
    std::string releaseStage;
    bool enabled = false;
    DlcCivilization civilization;
    std::vector<DlcFactionCard> factions;
    std::vector<DlcFigureCard> figures;
    std::vector<DlcUnitCard> units;
    std::vector<DlcSource> sources;

    const DlcSource* FindSource(std::string_view sourceId) const;
};

struct RejectedDlcPack {
    std::filesystem::path path;
    std::string error;
    std::string reason;
};

struct DlcLoadResult {
    bool ok = false;
    std::string error;
    std::string reason;
    std::vector<RejectedDlcPack> rejected;
};

// Read-only catalog of versioned optional civilization packs.
// Loading is transactional. Invalid pack data never replaces the
// currently active catalog.
class DlcLibrary {
public:
    static constexpr std::string_view SCHEMA = "potato.dlc/1";
    static constexpr std::size_t MAX_PACKS = 32;

    static DlcLoadResult Load(const std::filesystem::path& dir,
                              DlcLibrary& out);

    const DlcPack* Find(std::string_view id) const;
    const std::vector<DlcPack>& Packs() const { return packs_; }
    std::size_t Size() const { return packs_.size(); }

private:
    std::vector<DlcPack> packs_;
};

} // namespace Potato::Campaign
