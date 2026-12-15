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

The effective opening and rival prices are captured when an auction starts.
Auction state schema `/2` saves those values so a campaign save and a later
content update cannot alter the terms of an open auction. Legacy auction
state schema `/1` remains readable and preserves its fixed-content behavior.
