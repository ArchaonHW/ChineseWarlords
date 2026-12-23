#include "Campaign/Dlc/DlcLibrary.h"

#include "Gameplay/Json/Json.h"
#include "Gameplay/Json/JsonValue.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <system_error>
#include <utility>

namespace Potato::Campaign {
namespace {

bool InBounds(const std::string& value, std::size_t maximum) {
    return !value.empty() && value.size() <= maximum;
}

bool HasOnlyKeys(const Gameplay::JsonValue& doc,
                 const std::set<std::string>& allowed) {
    for (const auto& member : doc.Members()) {
        if (allowed.count(member.first) == 0) return false;
    }
    return true;
}

const char* ParseSource(const Gameplay::JsonValue& doc, DlcSource& out) {
    static const std::set<std::string> keys = {"id", "title", "url"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "source is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* title = doc.FindString("title");
    const std::string* url = doc.FindString("url");
    if (!id || !title || !url || !InBounds(*id, 64) ||
        !InBounds(*title, 256) || !InBounds(*url, 1024) ||
        url->rfind("https://", 0) != 0) {
        return "source fields are missing, out of range, or not HTTPS";
    }
    out = {*id, *title, *url};
    return nullptr;
}

const char* ParseCivilization(const Gameplay::JsonValue& doc,
                              DlcCivilization& out) {
    static const std::set<std::string> keys = {
        "id", "name", "era", "leader", "leader_reign", "summary"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "civilization is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* name = doc.FindString("name");
    const std::string* era = doc.FindString("era");
    const std::string* leader = doc.FindString("leader");
    const std::string* reign = doc.FindString("leader_reign");
    const std::string* summary = doc.FindString("summary");
    if (!id || !name || !era || !leader || !reign || !summary ||
        !InBounds(*id, 64) || !InBounds(*name, 128) ||
        !InBounds(*era, 128) || !InBounds(*leader, 128) ||
        !InBounds(*reign, 128) || !InBounds(*summary, 2048)) {
        return "civilization fields are missing or out of range";
    }
    out = {*id, *name, *era, *leader, *reign, *summary};
    return nullptr;
}

const char* ParseUnit(const Gameplay::JsonValue& doc, DlcUnitCard& out) {
    static const std::set<std::string> keys = {
        "id", "name", "role", "description", "source_id"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "unit is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* name = doc.FindString("name");
    const std::string* role = doc.FindString("role");
    const std::string* description = doc.FindString("description");
    const std::string* source = doc.FindString("source_id");
    if (!id || !name || !role || !description || !source ||
        !InBounds(*id, 64) || !InBounds(*name, 128) ||
        !InBounds(*role, 128) || !InBounds(*description, 1024) ||
        !InBounds(*source, 64)) {
        return "unit fields are missing or out of range";
    }
    out = {*id, *name, *role, *description, *source};
    return nullptr;
}

const char* ParseFaction(const Gameplay::JsonValue& doc,
                         DlcFactionCard& out) {
    static const std::set<std::string> keys = {
        "id", "name", "capital", "leader", "period",
        "description", "source_id"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "faction is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* name = doc.FindString("name");
    const std::string* capital = doc.FindString("capital");
    const std::string* leader = doc.FindString("leader");
    const std::string* period = doc.FindString("period");
    const std::string* description = doc.FindString("description");
    const std::string* source = doc.FindString("source_id");
    if (!id || !name || !capital || !leader || !period || !description ||
        !source || !InBounds(*id, 64) || !InBounds(*name, 128) ||
        !InBounds(*capital, 128) || !InBounds(*leader, 128) ||
        !InBounds(*period, 128) || !InBounds(*description, 1024) ||
        !InBounds(*source, 64)) {
        return "faction fields are missing or out of range";
    }
    out = {*id, *name, *capital, *leader, *period, *description, *source};
    return nullptr;
}

const char* ParseFigure(const Gameplay::JsonValue& doc,
                        DlcFigureCard& out) {
    static const std::set<std::string> keys = {
        "id", "name", "office", "period", "summary", "source_id"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "figure is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* name = doc.FindString("name");
    const std::string* office = doc.FindString("office");
    const std::string* period = doc.FindString("period");
    const std::string* summary = doc.FindString("summary");
    const std::string* source = doc.FindString("source_id");
    if (!id || !name || !office || !period || !summary || !source ||
        !InBounds(*id, 64) || !InBounds(*name, 128) ||
        !InBounds(*office, 128) || !InBounds(*period, 128) ||
        !InBounds(*summary, 1024) || !InBounds(*source, 64)) {
        return "figure fields are missing or out of range";
    }
    out = {*id, *name, *office, *period, *summary, *source};
    return nullptr;
}

const char* ValidatePack(const Gameplay::JsonValue& doc, DlcPack& out) {
    static const std::set<std::string> keys = {
        "schema", "id", "title", "version", "release_stage",
        "enabled", "civilization", "factions", "figures", "units",
        "sources"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "pack root is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* title = doc.FindString("title");
    const std::string* version = doc.FindString("version");
    const std::string* stage = doc.FindString("release_stage");
    const auto& civilization = doc["civilization"];
    const auto& factions = doc["factions"];
    const auto& figures = doc["figures"];
    const auto& units = doc["units"];
    const auto& sources = doc["sources"];
    if (!id || !title || !version || !stage ||
        !InBounds(*id, 64) || !InBounds(*title, 128) ||
        !InBounds(*version, 32) || *stage != "prototype" ||
        !doc["enabled"].IsBool() || !civilization.IsObject() ||
        (!factions.IsNull() &&
         (!factions.IsArray() || factions.Size() == 0 ||
          factions.Size() > 16)) ||
        (!figures.IsNull() &&
         (!figures.IsArray() || figures.Size() == 0 ||
          figures.Size() > 64)) ||
        !units.IsArray() || units.Size() > 64 ||
        !sources.IsArray() || sources.Size() == 0 || sources.Size() > 32) {
        return "pack fields are missing, mistyped, or out of range";
    }

    DlcPack pack;
    pack.id = *id;
    pack.title = *title;
    pack.version = *version;
    pack.releaseStage = *stage;
    pack.enabled = doc["enabled"].AsBool();
    if (const char* why = ParseCivilization(civilization,
                                            pack.civilization)) {
        return why;
    }

    std::set<std::string> sourceIds;
    for (const auto& sourceValue : sources.Items()) {
        DlcSource source;
        if (const char* why = ParseSource(sourceValue, source)) return why;
        if (!sourceIds.insert(source.id).second) {
            return "duplicate source id";
        }
        pack.sources.push_back(std::move(source));
    }
    std::set<std::string> factionIds;
    if (factions.IsArray()) {
        for (const auto& factionValue : factions.Items()) {
            DlcFactionCard faction;
            if (const char* why = ParseFaction(factionValue, faction)) {
                return why;
            }
            if (!factionIds.insert(faction.id).second) {
                return "duplicate faction id";
            }
            if (sourceIds.count(faction.sourceId) == 0) {
                return "faction references unknown source";
            }
            pack.factions.push_back(std::move(faction));
        }
    }
    std::set<std::string> figureIds;
    if (figures.IsArray()) {
        for (const auto& figureValue : figures.Items()) {
            DlcFigureCard figure;
            if (const char* why = ParseFigure(figureValue, figure)) {
                return why;
            }
            if (!figureIds.insert(figure.id).second) {
                return "duplicate figure id";
            }
            if (sourceIds.count(figure.sourceId) == 0) {
                return "figure references unknown source";
            }
            pack.figures.push_back(std::move(figure));
        }
    }
    std::set<std::string> unitIds;
    for (const auto& unitValue : units.Items()) {
        DlcUnitCard unit;
        if (const char* why = ParseUnit(unitValue, unit)) return why;
        if (!unitIds.insert(unit.id).second) return "duplicate unit id";
        if (sourceIds.count(unit.sourceId) == 0) {
            return "unit references unknown source";
        }
        pack.units.push_back(std::move(unit));
    }

    out = std::move(pack);
    return nullptr;
}

} // namespace

const DlcSource* DlcPack::FindSource(std::string_view sourceId) const {
    for (const auto& source : sources) {
        if (source.id == sourceId) return &source;
    }
    return nullptr;
}

DlcLoadResult DlcLibrary::Load(const std::filesystem::path& dir,
                               DlcLibrary& out) {
    DlcLoadResult result;
    std::error_code ec;
    std::vector<std::filesystem::path> files;
    for (std::filesystem::directory_iterator it(
             dir, std::filesystem::directory_options::none, ec);
         !ec && it != std::filesystem::directory_iterator();
         it.increment(ec)) {
        std::error_code entryError;
        const bool isFile = it->is_regular_file(entryError);
        if (entryError) {
            result.rejected.push_back(
                {it->path(), "io", "stat failed: " + entryError.message()});
            continue;
        }
        std::string extension = it->path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) {
                           return static_cast<char>(std::tolower(c));
                       });
        if (isFile && extension == ".json") files.push_back(it->path());
    }
    if (ec) {
        result.error = "io";
        result.reason = "DLC content directory unreadable: " + ec.message();
        return result;
    }
    std::sort(files.begin(), files.end());
    if (files.size() > MAX_PACKS) {
        result.error = "overflow";
        result.reason = "DLC file count exceeds MAX_PACKS";
        return result;
    }

    std::vector<DlcPack> packs;
    std::set<std::string> ids;
    for (const auto& file : files) {
        const std::u8string utf8Path = file.u8string();
        const auto doc = Gameplay::Json::Load(
            std::string_view(
                reinterpret_cast<const char*>(utf8Path.data()),
                utf8Path.size()),
            SCHEMA);
        if (!doc.ok()) {
            result.rejected.push_back({file, doc.error, doc.reason});
            continue;
        }
        DlcPack pack;
        if (const char* why = ValidatePack(doc.value, pack)) {
            result.rejected.push_back({file, "field", why});
            continue;
        }
        if (!ids.insert(pack.id).second) {
            result.rejected.push_back(
                {file, "duplicate", "DLC id already registered"});
            continue;
        }
        packs.push_back(std::move(pack));
    }
    if (!result.rejected.empty()) {
        result.error = "schema";
        result.reason = "one or more DLC manifests were rejected";
        return result;
    }
    out.packs_ = std::move(packs);
    result.ok = true;
    return result;
}

const DlcPack* DlcLibrary::Find(std::string_view id) const {
    for (const auto& pack : packs_) {
        if (pack.id == id) return &pack;
    }
    return nullptr;
}

} // namespace Potato::Campaign
