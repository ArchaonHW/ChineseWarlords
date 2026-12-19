#include "Campaign/Narrative/Shanhai.h"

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

const char* ValidateEntry(const Gameplay::JsonValue& doc,
                          ShanhaiEntry& out) {
    if (!doc.IsObject()) return "root is not an object";
    const std::string* id = doc.FindString("id");
    const std::string* section = doc.FindString("section");
    const std::string* name = doc.FindString("name");
    const std::string* description = doc.FindString("description");
    const std::string* excerpt = doc.FindString("excerpt");
    const std::string* source = doc.FindString("source");
    const auto& language = doc["lang"];
    if (!id || !section || !name || !description || !excerpt ||
        !source || !language.IsObject() ||
        !language["zh-tw"].IsBool() ||
        !language["zh-tw"].AsBool()) {
        return "missing or invalid required field";
    }
    if (!InBounds(*id, ShanhaiLibrary::MAX_ID_LEN) ||
        !InBounds(*section, ShanhaiLibrary::MAX_SECTION_LEN) ||
        !InBounds(*name, ShanhaiLibrary::MAX_NAME_LEN) ||
        !InBounds(*description,
                  ShanhaiLibrary::MAX_DESCRIPTION_LEN) ||
        !InBounds(*excerpt, ShanhaiLibrary::MAX_EXCERPT_LEN) ||
        !InBounds(*source, ShanhaiLibrary::MAX_SOURCE_LEN)) {
        return "entry field out of range";
    }
    out = {*id, *section, *name, *description, *excerpt, *source};
    return nullptr;
}

} // namespace

ShanhaiLoadResult ShanhaiLibrary::Load(
    const std::filesystem::path& dir, ShanhaiLibrary& out) {
    ShanhaiLoadResult result;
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
                {it->path(), "io",
                 "stat failed: " + entryError.message()});
            continue;
        }
        std::string extension = it->path().extension().string();
        std::transform(extension.begin(), extension.end(),
                       extension.begin(), [](unsigned char c) {
                           return static_cast<char>(std::tolower(c));
                       });
        if (isFile && extension == ".json") {
            files.push_back(it->path());
        }
    }
    if (ec) {
        result.error = "io";
        result.reason = "Shan Hai Jing content directory unreadable: " +
                        ec.message();
        return result;
    }
    std::sort(files.begin(), files.end());
    if (files.size() > MAX_ENTRIES) {
        result.error = "overflow";
        result.reason = "Shan Hai Jing file count exceeds MAX_ENTRIES";
        return result;
    }

    std::vector<ShanhaiEntry> entries;
    std::set<std::string> ids;
    for (const auto& file : files) {
        const std::u8string utf8Path = file.u8string();
        const auto doc = Gameplay::Json::Load(
            std::string_view(
                reinterpret_cast<const char*>(utf8Path.data()),
                utf8Path.size()),
            SCHEMA);
        if (!doc.ok()) {
            result.rejected.push_back(
                {file, doc.error, doc.reason});
            continue;
        }
        ShanhaiEntry entry;
        if (const char* why = ValidateEntry(doc.value, entry)) {
            result.rejected.push_back({file, "field", why});
            continue;
        }
        if (ids.count(entry.id) != 0) {
            result.rejected.push_back(
                {file, "duplicate", "entry id already registered"});
            continue;
        }
        ids.insert(entry.id);
        entries.push_back(std::move(entry));
    }

    out.entries_ = std::move(entries);
    result.ok = true;
    return result;
}

const ShanhaiEntry* ShanhaiLibrary::Find(std::string_view id) const {
    for (const ShanhaiEntry& entry : entries_) {
        if (entry.id == id) return &entry;
    }
    return nullptr;
}

} // namespace Potato::Campaign
