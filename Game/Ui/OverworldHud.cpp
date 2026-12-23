#include "Game/Ui/OverworldHud.h"

#include "Campaign/Governance/Accumulators.h"
#include "Campaign/Ledger/Ledger.h"
#include "Campaign/Narrative/Bencao.h"
#include "Campaign/Narrative/BencaoCodex.h"
#include "Campaign/Narrative/FourClassics.h"
#include "Campaign/Dlc/DlcLibrary.h"
#include "Campaign/Narrative/Shanhai.h"
#include "Campaign/Narrative/StoryArchive.h"
#include "Campaign/State/CampaignState.h"
#include "Campaign/World/March.h"
#include "Campaign/World/WorldMap.h"
#include "Campaign/World/WorldState.h"

namespace Potato::Game {

namespace {

// Node display name — authored name wins; bare ids show as
// themselves (unlabeled ground is still nameable ground).
std::string NodeLabel(const Campaign::WorldMap& map,
                      const std::string& id) {
    if (id.empty()) return {};
    const Campaign::WorldNode* n = map.FindNode(id);
    if (n != nullptr && !n->name.empty()) return n->name;
    return id;
}

} // namespace

OverworldTopBar BuildTopBar(const Campaign::WorldMap& map,
                            const Campaign::WorldState& ws,
                            const Campaign::Ledger& ledger) {
    OverworldTopBar bar;
    bar.day = ws.Day();
    bar.nodeId = ws.WarbandAt();
    bar.nodeName = NodeLabel(map, bar.nodeId);
    if (ws.Marching()) {
        bar.marching = true;
        bar.marchDestId = ws.MarchDest();
        bar.marchDestName = NodeLabel(map, bar.marchDestId);
        bar.marchEta = ws.MarchEta();
    }
    bar.materiel = ledger.Balance(Campaign::Account::Materiel);
    const auto gov = Campaign::FoldGovernance(ledger);
    bar.popularSupport = gov.popularSupport;
    bar.order = gov.order;
    return bar;
}

const char* OverworldTabTitle(OverworldTab t) {
    switch (t) {
        case OverworldTab::March:      return "行軍令";
        case OverworldTab::Encounters: return "遭遇";
        case OverworldTab::Intel:      return "情報";
        case OverworldTab::Roster:     return "名冊";
        case OverworldTab::Ledger:     return "帳冊";
        case OverworldTab::Codex:      return "本草綱目";
        case OverworldTab::Shanhai:    return "山海經";
        case OverworldTab::FourClassics: return "四大名著";
        case OverworldTab::DlcCatalog: return "DLC 內容";
        case OverworldTab::StoryArchive: return "史事檔案";
        case OverworldTab::Auction:    return "拍賣";
    }
    return "?";
}

const char* EncTriggerLabel(Campaign::EncounterTrigger t) {
    switch (t) {
        case Campaign::EncounterTrigger::Arrival:
            return "抵達";
        case Campaign::EncounterTrigger::Proximity:
            return "鄰近";
        case Campaign::EncounterTrigger::Poi:
            return "要地";
    }
    return "?";
}

std::vector<EncRow> EncounterRows(
    const Campaign::WorldState& ws, const Campaign::WorldMap& map,
    const Campaign::EncounterLibrary& lib) {
    std::vector<EncRow> rows;
    for (const Campaign::EncounterDef* enc :
         Campaign::PendingEncounters(ws, map, lib)) {
        EncRow r;
        r.id = enc->id;
        r.nodeId = enc->node;
        r.nodeName = NodeLabel(map, enc->node);
        r.trigger = enc->trigger;
        rows.push_back(std::move(r));
    }
    return rows;
}

std::vector<IntelRow> IntelRows(const Campaign::IntelLedger& l) {
    std::vector<IntelRow> rows;
    rows.reserve(l.Size());
    for (const auto& e : l.Entries()) {
        IntelRow r;
        r.seq = e.seq;
        r.subject = e.subject;
        r.claim = e.claim;
        r.verdict = e.verdict;
        r.chapter = e.chapter;
        rows.push_back(std::move(r));
    }
    return rows;
}

std::vector<SquadRow> SquadRows(
    const Campaign::CampaignState& s) {
    std::vector<SquadRow> rows;
    rows.reserve(s.GetRoster().size());
    for (const auto& e : s.GetRoster()) {
        SquadRow r;
        r.name = e.name;
        r.veterancy = e.veterancy;
        r.casualties = e.casualties;
        r.dead = e.dead;
        rows.push_back(std::move(r));
    }
    return rows;
}

std::vector<LedgerRow> LedgerRows(const Campaign::Ledger& l,
                                  std::size_t tail) {
    std::vector<LedgerRow> rows;
    const auto& entries = l.Entries();
    const std::size_t start =
        entries.size() > tail ? entries.size() - tail : 0;
    rows.reserve(entries.size() - start);
    for (std::size_t i = start; i < entries.size(); ++i) {
        const auto& e = entries[i];
        LedgerRow r;
        r.seq = e.seq;
        r.credit = Campaign::AccountName(e.credit.account);
        r.creditAmt = e.credit.amount;
        r.debit = Campaign::AccountName(e.debit.account);
        r.debitAmt = e.debit.amount;
        r.memo = e.memo;
        r.forged = e.provenance == Campaign::Provenance::Forged;
        r.suspect = e.suspect;
        rows.push_back(std::move(r));
    }
    return rows;
}

std::vector<CodexRow> CodexRows(
    const Campaign::BencaoLibrary& lib,
    const Campaign::BencaoCodex& codex) {
    std::vector<CodexRow> rows;
    auto add = [&lib, &rows](const std::string& id, bool pending) {
        CodexRow r;
        r.id = id;
        if (const Campaign::BencaoEntry* e = lib.Find(id)) {
            r.name = e->name;
            r.category =
                Campaign::BencaoCategoryName(e->category);
        } else {
            r.name = id; // page without a doc — cite the id
        }
        r.pending = pending;
        rows.push_back(std::move(r));
    };
    // Delivery order for the written pages (the book's own
    // history), then the queue order for pages awaiting 補鈔.
    for (const std::string& id : codex.Unlocked()) {
        add(id, false);
    }
    for (const Campaign::PendingPage& p : codex.Pending()) {
        add(p.id, true);
    }
    return rows;
}

std::vector<ShanhaiRow> ShanhaiRows(
    const Campaign::ShanhaiLibrary& library) {
    std::vector<ShanhaiRow> rows;
    rows.reserve(library.Size());
    for (const Campaign::ShanhaiEntry& entry : library.Entries()) {
        rows.push_back({entry.id, entry.section, entry.name,
                        entry.description, entry.excerpt, entry.source});
    }
    return rows;
}

std::vector<FourClassicsRow> FourClassicsRows(
    const Campaign::FourClassicsLibrary& library) {
    std::vector<FourClassicsRow> rows;
    rows.reserve(library.Size());
    for (const Campaign::FourClassicsEntry& entry : library.Entries()) {
        rows.push_back({entry.id, entry.title, entry.author, entry.summary,
                        entry.excerpt, entry.source});
    }
    return rows;
}

std::vector<DlcRow> DlcRows(const Campaign::DlcLibrary& library) {
    std::vector<DlcRow> rows;
    for (const Campaign::DlcPack& pack : library.Packs()) {
        if (!pack.enabled) continue;
        DlcRow row;
        row.id = pack.id;
        row.title = pack.title;
        row.version = pack.version;
        row.civilization = pack.civilization.name;
        row.era = pack.civilization.era;
        row.leader = pack.civilization.leader;
        row.leaderReign = pack.civilization.leaderReign;
        row.summary = pack.civilization.summary;
        for (const Campaign::DlcSource& source : pack.sources) {
            row.sources.push_back({source.title, source.url});
        }
        for (const Campaign::DlcUnitCard& unit : pack.units) {
            const Campaign::DlcSource* source =
                pack.FindSource(unit.sourceId);
            row.units.push_back({unit.name, unit.role, unit.description,
                                 source ? source->title : std::string{},
                                 source ? source->url : std::string{}});
        }
        for (const Campaign::DlcFactionCard& faction : pack.factions) {
            const Campaign::DlcSource* source =
                pack.FindSource(faction.sourceId);
            row.factions.push_back(
                {faction.name, faction.capital, faction.leader,
                 faction.period, faction.description,
                 source ? source->title : std::string{},
                 source ? source->url : std::string{}});
        }
        for (const Campaign::DlcFigureCard& figure : pack.figures) {
            const Campaign::DlcSource* source =
                pack.FindSource(figure.sourceId);
            row.figures.push_back(
                {figure.name, figure.office, figure.period, figure.summary,
                 source ? source->title : std::string{},
                 source ? source->url : std::string{}});
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

std::vector<StoryArchiveRow> StoryArchiveRows(
    const Campaign::StoryArchiveLibrary& library) {
    std::vector<StoryArchiveRow> rows;
    rows.reserve(library.Size());
    for (const Campaign::StoryArchiveEntry& entry : library.Entries()) {
        StoryArchiveRow row;
        row.id = entry.id;
        row.title = entry.title;
        row.period = entry.period;
        row.summary = entry.summary;
        row.sources.reserve(entry.sources.size());
        for (const auto& source : entry.sources) {
            row.sources.push_back({source.id, source.title, source.url});
        }
        row.beats.reserve(entry.beats.size());
        for (const auto& beat : entry.beats) {
            row.beats.push_back({beat.id, beat.kind, beat.speaker,
                                 beat.text, beat.sourceId, beat.optional});
        }
        row.objectives.reserve(entry.objectives.size());
        for (const auto& objective : entry.objectives) {
            row.objectives.push_back({objective.id, objective.title,
                                      objective.description,
                                      objective.nonCombat});
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

bool MarchIntent::Click(const Campaign::WorldMap& map,
                        const Campaign::WorldState& ws,
                        std::int64_t supplyAvailable,
                        std::string_view nodeId) {
    for (const MarchOption& o : MarchOptions(map, ws,
                                             supplyAvailable)) {
        if (o.nodeId == nodeId) {
            opt_ = o;
            pending_ = true;
            return true;
        }
    }
    pending_ = false;
    return false;
}

bool MarchIntent::Click(const Campaign::WorldMap& map,
                        const Campaign::WorldState& ws,
                        std::int64_t supplyAvailable,
                        std::string_view nodeId,
                        const Campaign::MarchRules& rules) {
    for (const MarchOption& o :
         MarchOptions(map, ws, supplyAvailable, rules)) {
        if (o.nodeId == nodeId) {
            opt_ = o;
            pending_ = true;
            return true;
        }
    }
    pending_ = false;
    return false;
}

Gameplay::Result<Campaign::MarchPlan> MarchIntent::Confirm(
    Campaign::WorldState& ws, const Campaign::WorldMap& map,
    Campaign::Ledger& ledger,
    const Campaign::MarchRules& rules) {
    if (!pending_) {
        return Gameplay::Fail<Campaign::MarchPlan>(
            "intent", "no march staged");
    }
    const std::string dest = opt_.nodeId;
    pending_ = false;
    return Campaign::IssueMarch(ws, map, ledger, dest, rules);
}

} // namespace Potato::Game
