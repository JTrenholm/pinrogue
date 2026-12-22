import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC_FILES = [
    os.path.join(ROOT, "src", "data", "items_cards.inc"),
    os.path.join(ROOT, "src", "data", "items_pieces.inc"),
    os.path.join(ROOT, "src", "data", "items_relics_1.inc"),
    os.path.join(ROOT, "src", "data", "items_relics_2.inc"),
]

STARTER_IDS = {
    1, 2, 3, 4, 5, 8, 9, 56, 63, 64,
    10, 11, 12, 13, 14, 15,
    20, 30, 31, 32, 33,
    107, 108, 111, 119,
    122, 123, 127,
    136, 138, 146,
    150, 152, 157,
    180, 181,
    202, 204, 206,
}

ID_RE = re.compile(r"detail::mk(Card|Piece|Item)\(\s*(\d+)\s*,")
RARITY_RE = re.compile(r"ItemRarity::(\w+)")
COSTS_RE = re.compile(
    r"(,\s*)(\d+)(\s*,\s*)(\d+)(\s*,\s*)(\d+)(\s*,\s*(?:TablePieceKind::\w+|\d+)\s*,\s*-?\d+\s*,\s*UnlockGate::)(\w+)"
)


def token_cost_for(kind, rarity):
    if kind == "Piece":
        if rarity == "Epic":
            return 10
        if rarity == "Cursed":
            return 7
        return 6
    if rarity == "Common":
        return 3
    if rarity == "Rare":
        return 5
    if rarity == "Cursed":
        return 6
    return 9


def base_costs_for(kind, rarity, is_hard):
    if kind == "Piece":
        if is_hard:
            return (170, 125)
        if rarity == "Common":
            return (110, 75)
        if rarity == "Rare":
            return (130, 90)
        if rarity == "Cursed":
            return (125, 60)
        return (150, 110)
    if is_hard:
        return (160, 70) if rarity == "Cursed" else (165, 120)
    if rarity == "Common":
        return (90, 45)
    if rarity == "Rare":
        return (120, 65)
    if rarity == "Cursed":
        return (115, 50)
    return (150, 100)


def main():
    counts = {"StarterPool": 0, "MetaShop": 0, "Other": 0}
    total_items = 0

    for path in INC_FILES:
        lines = open(path, "r", encoding="ascii").read().replace("\r\n", "\n").split("\n")
        out_lines = []
        for line in lines:
            m_id = ID_RE.search(line)
            if not m_id:
                out_lines.append(line)
                continue
            total_items += 1
            kind = m_id.group(1)
            item_id = int(m_id.group(2))
            m_rar = RARITY_RE.search(line)
            rarity = m_rar.group(1) if m_rar else "Rare"

            m_c = COSTS_RE.search(line)
            assert m_c, f"Failed to parse costs in {path}: {line}"
            p1, _, p2, _, p3, tok_s, mid, gate = m_c.groups()
            is_hard = (gate == "HardOnly")
            xp_c, coin_c = base_costs_for(kind, rarity, is_hard)

            if gate in ("StarterPool", "MetaShop"):
                if item_id in STARTER_IDS:
                    new_gate = "StarterPool"
                    new_tok = 0
                    counts["StarterPool"] += 1
                else:
                    new_gate = "MetaShop"
                    new_tok = token_cost_for(kind, rarity)
                    counts["MetaShop"] += 1
            else:
                new_gate = gate
                new_tok = int(tok_s)
                counts["Other"] += 1

            repl = f"{p1}{xp_c:3d}{p2}{coin_c:3d}{p3}{new_tok:2d}{mid}{new_gate}"
            line = COSTS_RE.sub(lambda _: repl, line, count=1)
            out_lines.append(line)

        with open(path, "w", encoding="ascii", newline="\n") as f:
            f.write("\n".join(out_lines))

    assert total_items == 193, f"Expected 193 items, saw {total_items}"
    print(
        f"Rebalanced & standardized prices for {total_items} items -> "
        f"StarterPool={counts['StarterPool']}, MetaShop={counts['MetaShop']}, Other={counts['Other']}"
    )


if __name__ == "__main__":
    main()
