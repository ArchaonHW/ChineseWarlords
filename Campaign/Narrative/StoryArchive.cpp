#include "Campaign/Narrative/StoryArchive.h"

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

const char* ParseSource(const Gameplay::JsonValue& doc,
                        StoryArchiveSource& out) {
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

const char* ParseBeat(const Gameplay::JsonValue& doc,
                      StoryArchiveBeat& out) {
    static const std::set<std::string> keys = {
        "id", "kind", "speaker", "text", "source_id", "optional",
        "affects_outcome"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "beat is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* kind = doc.FindString("kind");
    const std::string* text = doc.FindString("text");
    if (!id || !kind || !text || !InBounds(*id, 64) ||
        !InBounds(*kind, 32) || !InBounds(*text, 4096)) {
        return "beat fields are missing or out of range";
    }
    if (*kind != "historical" && *kind != "viewpoint" &&
        *kind != "original" && *kind != "folklore") {
        return "beat kind is unknown";
    }
    out.id = *id;
    out.kind = *kind;
    out.text = *text;
    if (const std::string* speaker = doc.FindString("speaker")) {
        if (!InBounds(*speaker, 128)) return "beat speaker out of range";
        out.speaker = *speaker;
    } else if (doc.Has("speaker")) {
        return "beat speaker mistyped";
    }
    if (const std::string* source = doc.FindString("source_id")) {
        if (!InBounds(*source, 64)) return "beat source id out of range";
        out.sourceId = *source;
    } else if (doc.Has("source_id")) {
        return "beat source id mistyped";
    }
    if (doc.Has("optional")) {
        if (!doc["optional"].IsBool()) return "beat optional mistyped";
        out.optional = doc["optional"].AsBool();
    }
    if (doc.Has("affects_outcome")) {
        if (!doc["affects_outcome"].IsBool()) {
            return "beat outcome flag mistyped";
        }
        out.affectsOutcome = doc["affects_outcome"].AsBool();
    }
    if (*kind == "historical" && out.sourceId.empty()) {
        return "historical beat requires a source";
    }
    if (*kind == "folklore" && !out.optional) {
        return "folklore beat must be optional";
    }
    if (out.affectsOutcome) {
        return "story archive beats cannot alter historical outcomes";
    }
    return nullptr;
}

const char* ParseObjective(const Gameplay::JsonValue& doc,
                           StoryArchiveObjective& out) {
    static const std::set<std::string> keys = {
        "id", "title", "description", "non_combat"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "objective is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* title = doc.FindString("title");
    const std::string* description = doc.FindString("description");
    if (!id || !title || !description || !InBounds(*id, 64) ||
        !InBounds(*title, 128) || !InBounds(*description, 512) ||
        !doc["non_combat"].IsBool()) {
        return "objective fields are missing, mistyped, or out of range";
    }
    out = {*id, *title, *description, doc["non_combat"].AsBool()};
    return nullptr;
}

const char* ValidateEntry(const Gameplay::JsonValue& doc,
                          StoryArchiveEntry& out) {
    static const std::set<std::string> keys = {
        "schema", "id", "title", "period", "summary", "sources",
        "beats", "objectives"};
    if (!doc.IsObject() || !HasOnlyKeys(doc, keys)) {
        return "root is not an object or contains unknown fields";
    }
    const std::string* id = doc.FindString("id");
    const std::string* title = doc.FindString("title");
    const std::string* period = doc.FindString("period");
    const std::string* summary = doc.FindString("summary");
    const auto& sources = doc["sources"];
    const auto& beats = doc["beats"];
    const auto& objectives = doc["objectives"];
    if (!id || !title || !period || !summary ||
        !InBounds(*id, 64) || !InBounds(*title, 128) ||
        !InBounds(*period, 128) || !InBounds(*summary, 2048) ||
        !sources.IsArray() || sources.Size() == 0 || sources.Size() > 32 ||
        !beats.IsArray() || beats.Size() == 0 || beats.Size() > 128 ||
        !objectives.IsArray() || objectives.Size() == 0 ||
        objectives.Size() > 32) {
        return "story archive fields are missing or out of range";
    }

    StoryArchiveEntry entry;
    entry.id = *id;
    entry.title = *title;
    entry.period = *period;
    entry.summary = *summary;

    std::set<std::string> sourceIds;
    for (const auto& sourceValue : sources.Items()) {
        StoryArchiveSource source;
        if (const char* why = ParseSource(sourceValue, source)) return why;
        if (!sourceIds.insert(source.id).second) {
            return "duplicate source id";
        }
        entry.sources.push_back(std::move(source));
    }

    std::set<std::string> beatIds;
    for (const auto& beatValue : beats.Items()) {
        StoryArchiveBeat beat;
        if (const char* why = ParseBeat(beatValue, beat)) return why;
        if (!beatIds.insert(beat.id).second) return "duplicate beat id";
        entry.beats.push_back(std::move(beat));
    }
    for (const auto& beat : entry.beats) {
        if (!beat.sourceId.empty() &&
            sourceIds.count(beat.sourceId) == 0) {
            return "beat references unknown source";
        }
    }

    std::set<std::string> objectiveIds;
    for (const auto& objectiveValue : objectives.Items()) {
        StoryArchiveObjective objective;
        if (const char* why = ParseObjective(objectiveValue, objective)) {
            return why;
        }
        if (!objectiveIds.insert(objective.id).second) {
            return "duplicate objective id";
        }
        entry.objectives.push_back(std::move(objective));
    }
    out = std::move(entry);
    return nullptr;
}

} // namespace

const StoryArchiveSource* StoryArchiveEntry::FindSource(
    std::string_view sourceId) const {
    for (const auto& source : sources) {
        if (source.id == sourceId) return &source;
    }
    return nullptr;
}

StoryArchiveLoadResult StoryArchiveLibrary::Load(
    const std::filesystem::path& dir, StoryArchiveLibrary& out) {
    StoryArchiveLoadResult result;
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
        result.reason = "story archive directory unreadable: " +
                        ec.message();
        return result;
    }
    std::sort(files.begin(), files.end());
    if (files.size() > MAX_ENTRIES) {
        result.error = "overflow";
        result.reason = "story archive file count exceeds MAX_ENTRIES";
        return result;
    }

    std::vector<StoryArchiveEntry> entries;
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
        StoryArchiveEntry entry;
        if (const char* why = ValidateEntry(doc.value, entry)) {
            result.rejected.push_back({file, "field", why});
            continue;
        }
        if (!ids.insert(entry.id).second) {
            result.rejected.push_back(
                {file, "duplicate", "story id already registered"});
            continue;
        }
        entries.push_back(std::move(entry));
    }

    if (!result.rejected.empty()) {
        result.error = "schema";
        result.reason = "one or more story archive files were rejected";
        return result;
    }
    out.entries_ = std::move(entries);
    result.ok = true;
    return result;
}

const StoryArchiveEntry* StoryArchiveLibrary::Find(
    std::string_view id) const {
    for (const auto& entry : entries_) {
        if (entry.id == id) return &entry;
    }
    return nullptr;
}

} // namespace Potato::Campaign
