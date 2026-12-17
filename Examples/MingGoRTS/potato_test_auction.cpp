#include "Campaign/Auction/AuctionHouse.h"
#include "Campaign/State/CampaignState.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

namespace {
int failures = 0;
void Check(bool ok, const char* message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

std::string WriteTemporaryJson(const char* contents) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() /
        ("potato_auction_test_" + std::to_string(stamp) + ".json");
    std::ofstream out(path, std::ios::binary);
    out << contents;
    out.close();
    return path.string();
}

void RemoveTemporaryJson(const std::string& path) {
    std::error_code error;
    std::filesystem::remove(path, error);
}
}

int main() {
    using namespace Potato::Campaign;
    auto lotContent = AuctionLot::Load(
        std::string(POTATO_AUCTION_DIR) + "/militia_contract.json");
    Check(lotContent.ok() && lotContent.value.id == "militia_contract" &&
              lotContent.value.durationDays == 3 &&
              lotContent.value.marketStock == 50 &&
              lotContent.value.marketTargetStock == 100 &&
              lotContent.value.marketResponseBps == 1000,
          "load versioned auction lot with market pricing");
    const std::string legacyLotPath = WriteTemporaryJson(
        R"({"schema":"potato.auction_lot/1","id":"legacy_contract","title":"舊式招募契約","reward_squad":"鄉勇營","opening_bid":40,"minimum_increment":10,"rival_max_bid":70,"duration_days":3})");
    auto legacyLot = AuctionLot::Load(legacyLotPath);
    RemoveTemporaryJson(legacyLotPath);
    Check(legacyLot.ok() && legacyLot.value.id == "legacy_contract" &&
              legacyLot.value.marketTargetStock == 0,
          "load legacy lot content with unchanged fixed prices");
    const std::string invalidLotPath = WriteTemporaryJson(
        R"({"schema":"potato.auction_lot/2","id":"bad_market","title":"錯誤市場資料","reward_squad":"鄉勇營","opening_bid":40,"minimum_increment":10,"rival_max_bid":70,"duration_days":3,"market_stock":50,"market_target_stock":0,"market_response_bps":1000})");
    auto invalidLot = AuctionLot::Load(invalidLotPath);
    RemoveTemporaryJson(invalidLotPath);
    Check(!invalidLot.ok(), "reject invalid market pricing content");
    const std::string missingMarketPath = WriteTemporaryJson(
        R"({"schema":"potato.auction_lot/2","id":"missing_market","title":"缺少市場庫存","reward_squad":"鄉勇營","opening_bid":40,"minimum_increment":10,"rival_max_bid":70,"duration_days":3,"market_stock":0,"market_target_stock":0,"market_response_bps":0})");
    auto missingMarketLot = AuctionLot::Load(missingMarketPath);
    RemoveTemporaryJson(missingMarketPath);
    Check(!missingMarketLot.ok(),
          "require a positive target stock for schema version 2");
    CampaignState campaign;
    Posting seed;
    seed.credit = {Account::Materiel, 200};
    seed.debit = {Account::ArmyPrestige, 200};
    seed.memo = "seed";
    Check(campaign.GetLedger().Post(seed).ok(), "seed campaign funds");

    AuctionLot fractionalLot = lotContent.value;
    fractionalLot.id = "fractional_market_quote";
    fractionalLot.openingBid = 19;
    fractionalLot.rivalMaxBid = 0;
    fractionalLot.marketStock = 1;
    fractionalLot.marketTargetStock = 10;
    CampaignState fractionalCampaign;
    Check(fractionalCampaign.GetLedger().Post(seed).ok(),
          "seed fractional pricing test funds");
    Check(fractionalCampaign.GetAuction().Start(fractionalLot, 0).ok(),
          "start fractional pricing test auction");
    Check(!fractionalCampaign.GetAuction().Bid(
              fractionalCampaign.GetLedger(), fractionalLot, 19, 0).ok() &&
              fractionalCampaign.GetAuction().Bid(
                  fractionalCampaign.GetLedger(), fractionalLot, 20, 0).ok(),
          "retain fractional scarcity adjustment before integer truncation");

    AuctionLot lot = std::move(lotContent.value);
    AuctionLot changedMarket = lot;
    changedMarket.marketStock = changedMarket.marketTargetStock;
    changedMarket.increment = 200;
    AuctionHouseState& auction = campaign.GetAuction();
    Check(auction.Start(lot, 2).ok(), "open auction");
    const auto activeAuctionJson = auction.ToJson();
    const auto* activeAuctionSchema = activeAuctionJson.FindString("schema");
    Check(activeAuctionSchema &&
              *activeAuctionSchema == AuctionHouseState::SCHEMA,
          "save active market quote with the current auction schema");
    Check(activeAuctionJson["effective_increment"].IsInt() &&
              activeAuctionJson["effective_increment"].AsInt() == lot.increment,
          "save the opening minimum increment with the market quote");
    Check(AuctionHouseState::FromJson(activeAuctionJson).ok(),
          "accept an open auction before its first bid");
    Check(!auction.Bid(campaign.GetLedger(), changedMarket, 100, -1).ok(),
          "reject a bid with a negative campaign day");
    Check(campaign.GetLedger().Balance(Account::Materiel) == 200 &&
              campaign.GetLedger().Balance(Account::AuctionEscrow) == 0,
          "negative-day bid leaves funds and escrow unchanged");
    Check(!auction.Bid(campaign.GetLedger(), changedMarket, 41, 2).ok(),
          "reject bid below the scarcity-adjusted opening price");
    Check(campaign.GetLedger().Balance(Account::Materiel) == 200,
          "rejected bid leaves balance intact");
    Check(auction.Bid(campaign.GetLedger(), changedMarket, 100, 2).ok(),
          "reserve the player's proxy maximum");
    Check(campaign.GetLedger().Balance(Account::Materiel) == 100 &&
              campaign.GetLedger().Balance(Account::AuctionEscrow) == 100,
          "bid moves funds into escrow");
    Check(!auction.Bid(campaign.GetLedger(), changedMarket, 105, 2).ok(),
          "enforce minimum increment on a raised bid");
    Check(!auction.Bid(campaign.GetLedger(), changedMarket, 300, 2).ok(),
          "reject bids beyond available funds");
    Check(campaign.GetLedger().Balance(Account::Materiel) == 100 &&
              campaign.GetLedger().Balance(Account::AuctionEscrow) == 100,
          "rejected bid updates leave escrow and available funds unchanged");
    Check(auction.Bid(campaign.GetLedger(), changedMarket, 110, 2).ok(),
          "raise maximum by the required increment");

    auto saved = campaign.ToJson();
    Check(saved.ok(), "serialize campaign with active auction");
    auto restored = CampaignState::FromJson(saved.value);
    Check(restored.ok() && restored.value.GetAuction().Open() &&
              restored.value.GetAuction().PlayerMaxBid() == 110,
          "round-trip active auction");
    Check(!auction.Settle(campaign, changedMarket, 4).ok(),
          "auction cannot settle before deadline");
    Check(campaign.GetLedger().Balance(Account::AuctionEscrow) == 110,
          "early settlement attempt leaves escrow untouched");
    CampaignState resumed = std::move(restored.value);
    auto settled = resumed.GetAuction().Settle(resumed, changedMarket, 5);
    Check(settled.ok() && settled.value, "win against proxy bidder");
    Check(resumed.GetAuction().ClearingPrice() == 83,
          "settlement uses the saved scarcity-adjusted rival bid plus increment");
    Check(resumed.GetLedger().Balance(Account::Materiel) == 117 &&
              resumed.GetLedger().Balance(Account::AuctionEscrow) == 0 &&
              resumed.GetLedger().Balance(Account::AuctionTreasury) == 83,
          "settlement charges clearing price and releases surplus escrow");
    Check(!resumed.GetRoster().empty() &&
              resumed.GetRoster().back().name == lot.rewardSquad,
          "winning bid grants recruit contract");

    auto legacyState = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"potato.auction_state/1","lot_id":"militia_contract","closes_on_day":3,"player_max_bid":50,"clearing_price":0,"open":true,"settled":false})");
    auto restoredLegacyState = legacyState.ok()
        ? AuctionHouseState::FromJson(legacyState.value)
        : Potato::Gameplay::Fail<AuctionHouseState>("parse", "invalid fixture");
    Check(restoredLegacyState.ok() && restoredLegacyState.value.Open() &&
              restoredLegacyState.value.PlayerMaxBid() == 50,
          "load a legacy active auction state without price snapshots");
    auto priorMarketState = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"potato.auction_state/2","lot_id":"militia_contract","closes_on_day":3,"player_max_bid":50,"clearing_price":0,"effective_opening_bid":42,"effective_rival_max_bid":73,"open":true,"settled":false})");
    auto restoredPriorMarketState = priorMarketState.ok()
        ? AuctionHouseState::FromJson(priorMarketState.value)
        : Potato::Gameplay::Fail<AuctionHouseState>("parse", "invalid fixture");
    const auto priorMarketRoundTrip = restoredPriorMarketState.ok()
        ? restoredPriorMarketState.value.ToJson()
        : Potato::Gameplay::JsonValue{};
    const auto* priorMarketSchema = priorMarketRoundTrip.FindString("schema");
    Check(restoredPriorMarketState.ok() && priorMarketSchema &&
              *priorMarketSchema == "potato.auction_state/2" &&
              !priorMarketRoundTrip["effective_increment"].IsInt(),
          "retain schema 2 behavior for its unsnapshotted increment");
    auto missingIncrementState = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"potato.auction_state/3","lot_id":"militia_contract","closes_on_day":3,"player_max_bid":50,"clearing_price":0,"effective_opening_bid":42,"effective_rival_max_bid":73,"open":true,"settled":false})");
    Check(missingIncrementState.ok() &&
              !AuctionHouseState::FromJson(missingIncrementState.value).ok(),
          "reject current auction state without its increment snapshot");
    auto underOpeningBidState = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"potato.auction_state/3","lot_id":"militia_contract","closes_on_day":3,"player_max_bid":20,"clearing_price":0,"effective_opening_bid":42,"effective_rival_max_bid":73,"effective_increment":10,"open":true,"settled":false})");
    Check(underOpeningBidState.ok() &&
              !AuctionHouseState::FromJson(underOpeningBidState.value).ok(),
          "reject a saved proxy bid below the opening price");
    auto legacyUnderOpeningBidState = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"potato.auction_state/2","lot_id":"militia_contract","closes_on_day":3,"player_max_bid":20,"clearing_price":0,"effective_opening_bid":42,"effective_rival_max_bid":73,"open":true,"settled":false})");
    Check(legacyUnderOpeningBidState.ok() &&
              !AuctionHouseState::FromJson(
                  legacyUnderOpeningBidState.value).ok(),
          "reject a schema 2 proxy bid below the opening snapshot");

    auto invalid = Potato::Gameplay::JsonValue::Parse(
        R"({"schema":"bad.schema/1","lot_id":"lot","closes_on_day":3,"player_max_bid":0,"clearing_price":0,"open":false,"settled":false})");
    Check(invalid.ok() && !AuctionHouseState::FromJson(invalid.value).ok(),
          "reject unknown auction state schema");

    CampaignState losingCampaign;
    Check(losingCampaign.GetLedger().Post(seed).ok(), "seed losing campaign");
    AuctionHouseState& losingAuction = losingCampaign.GetAuction();
    Check(losingAuction.Start(lot, 0).ok(), "open second auction");
    Check(losingAuction.Bid(losingCampaign.GetLedger(), lot, 60, 0).ok(),
          "place a lower proxy bid");
    auto lost = losingAuction.Settle(losingCampaign, lot, 3);
    Check(lost.ok() && !lost.value && losingAuction.Settled(),
          "lose against higher rival bid");
    Check(losingCampaign.GetLedger().Balance(Account::Materiel) == 200 &&
              losingCampaign.GetLedger().Balance(Account::AuctionEscrow) == 0 &&
              losingCampaign.GetRoster().empty(),
          "losing auction refunds escrow without awarding a recruit");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
