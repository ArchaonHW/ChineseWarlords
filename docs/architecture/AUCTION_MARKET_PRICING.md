# Auction market pricing

Recruit auctions can adjust their opening and rival proxy prices from a
versioned market-stock snapshot. The model adapts the bounded stock response
in [StonePotatoes' market-price model](https://github.com/ArchaonHW/StonePotatoes/blob/main/src/civilization/economic/MarketPrice.cpp).
ChinaWarlords uses integer basis points and stock counts so the quote remains
deterministic across supported platforms. No StonePotatoes source code is
copied into this feature.

For a base price `P`, response `R` in basis points, current stock `S`, and
target stock `T`, the model clamps scarcity `T - S` to `[-T, T]`. The signed
price change is `P * R * scarcity / (10000 * T)`. The implementation preserves
fractional parts until the final integer division and truncates toward zero. A
positive base price has a minimum adjusted value of one materiel unit, and all
quotes stay within `Ledger::MAX_AMOUNT`.

Auction lot schema `/2` requires `market_stock`, `market_target_stock`, and
`market_response_bps`. Target stock must be positive and stock values are
capped at one million. Response is bounded to 0–10000 basis points. Schema
`/1` remains loadable and keeps its fixed prices.

The effective opening price, rival price, and minimum increment are captured
when an auction starts. Auction state schema `/3` saves all three so a campaign
save and later content update cannot alter those pricing terms. Schema `/2`
remains readable and keeps its earlier behavior for the unsnapshotted
increment. Active and settled `/2` states retain that schema when serialized.
Legacy auction state schema `/1` remains readable and preserves its fixed
content behavior.

An active `/2` or `/3` state may have no bids yet. When a proxy maximum is
present, it must be at least the saved effective opening price.

Bid requests require a non-negative campaign day. Invalid dates are rejected
before changing escrow.
