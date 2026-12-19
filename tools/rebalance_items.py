import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INC_FILES = [
    os.path.join(ROOT, "src", "data", "items_cards.inc"),
    os.path.join(ROOT, "src", "data", "items_pieces.inc"),
    os.path.join(ROOT, "src", "data", "items_relics_1.inc"),
    os.path.join(ROOT, "src", "data", "items_relics_2.inc"),
]

# 36 learnable core items available from Run 1 (10 Cards, 6 Pieces, 20 Relics across all 4 archetypes)
STARTER_IDS = {
    # 10 Core Cards
    1, 2, 3, 4, 5, 8, 9, 56, 63, 64,
    # 6 Core Table Pieces
    10, 11, 12, 13, 14, 15,
    # 20 Core Relics (Volt / Swarm / Kinetic / Greed / Defense)
    20, 30, 31, 32, 33,
    107, 108, 111, 119,
    122, 123, 127,
    136, 138, 146,
    150, 152, 157,
    180, 181,
}

ID_RE = re.compile(r"detail::mk(Card|Piece|Item)\(\s*(\d+)\s*,")
RARITY_RE = re.compile(r"ItemRarity::(\w+)")
GATE_TAIL_RE = re.compile(
    r"(\s*,\s*)(\d+)(\s*,\s*[^,]+,\s*-?\d+\s*,\s*)UnlockGate::(StarterPool|MetaShop)\b"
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
    return 9  # Epic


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

            m_gate = GATE_TAIL_RE.search(line)
            if not m_gate:
                counts["Other"] += 1
                out_lines.append(line)
                continue

            if item_id in STARTER_IDS:
                new_gate = "StarterPool"
                new_cost = 0
                counts["StarterPool"] += 1
            else:
                new_gate = "MetaShop"
                new_cost = token_cost_for(kind, rarity)
                counts["MetaShop"] += 1

            prefix, _, middle, _ = m_gate.groups()
            replacement = f"{prefix}{new_cost:2d}{middle}UnlockGate::{new_gate}"
            line = GATE_TAIL_RE.sub(lambda _: replacement, line, count=1)
            out_lines.append(line)

        with open(path, "w", encoding="ascii", newline="\n") as f:
            f.write("\n".join(out_lines))

    assert total_items == 185, f"Expected 185 items, saw {total_items}"
    print(
        f"Rebalanced {total_items} items -> "
        f"StarterPool={counts['StarterPool']}, "
        f"MetaShop={counts['MetaShop']}, "
        f"Trial/Mega/Mark/Hard={counts['Other']}"
    )


if __name__ == "__main__":
    main()
