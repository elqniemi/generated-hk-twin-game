"""Small ODbL derivative of the project's Geofabrik Hong Kong extract.

Run after tools/osm.py. The main block pack stores nine photo indices.
Only encode names that need another kind of physical shop fit-out.
No coordinates, brand art, additional image files or changes to blocks.hk.
"""
from collections import Counter, defaultdict
from pathlib import Path
import pickle
import struct

# Unlisted trades receive a neutral display instead of the clothes photograph.
# Keep these codes in sync with retail::Kind in src/shop_signs.hpp.
GROUPS = (
    "chemist pharmacy",
    "convenience supermarket grocery variety_store newsagent",
    "",  # identify roast-meat counters by name in C++
    "jewelry jewellery gold",
    "computer mobile_phone mobile_phone_accessories electronics camera",
    "restaurant",
    "greengrocer fruit",
    "clothes tailor boutique",
    "bakery pastry confectionery",
    "bank",
    "mall hotel department_store",
    "clinic doctors dentist post_office money_lender",
    "beauty cosmetics perfumery hairdresser",
    "watches watch optician",
    "",  # neutral
    "cafe coffee pub bar fast_food beverages ice_cream",
    "car_repair motorcycle_repair tyres car_parts vacant",
    "telecommunication",
    "building_materials interior_decoration tiles kitchen bathroom_furnishing flooring",
    "bureau_de_change",
)
TYPE = {label: i for i, labels in enumerate(GROUPS) for label in labels.split()}


def key(label):
    data = label.replace("\n", " ").strip().encode()
    value = 2166136261 ^ len(data)
    for b in data:
        value = (value ^ b) * 16777619 & 0xFFFFFFFF
    return value


def build(shops):
    categories = defaultdict(Counter)
    labels = {}
    for _, trade, name, _ in shops:
        if not name.strip():
            continue
        h = key(name)
        if labels.setdefault(h, name) != name:
            raise ValueError(f"name collision for {name} and {labels[h]}")
        categories[h][TYPE.get(trade, 14)] += 1
    entries = []
    for h, freq in sorted(categories.items()):
        # Ambiguous tagging of the same chain across places is common.
        # Only override when one of the classes has an absolute majority.
        k, n = freq.most_common(1)[0]
        if n * 2 > sum(freq.values()) and (k > 8 or k in (1, 4, 7)):
            entries.append(struct.pack("<IB", h, k))
    return b"HKT1" + b"".join(entries)


if __name__ == "__main__":
    with open("raw/shops.pickle", "rb") as source:
        payload = build(pickle.load(source))
    Path("data/facade_types.hk").write_bytes(payload)
    print((len(payload) - 4) // 5, "retail classifications,", len(payload), "bytes")
