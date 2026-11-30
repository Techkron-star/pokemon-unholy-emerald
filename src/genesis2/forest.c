#include "genesis2/forest.h"

static int Body(uint8_t role)
{
    return (role >= G2_FOREST_BIG_TOP_LEFT && role <= G2_FOREST_BIG_BOTTOM_RIGHT)
        || role == G2_FOREST_SMALL_BODY;
}

static int Removed(const uint8_t *parts, const uint16_t *native,
                   const uint16_t *tiles, uint32_t count, uint32_t index)
{
    return index < count && Body(parts[index]) && (native[index] & 0x0C00u)
        && !(tiles[index] & 0x0C00u);
}

static int Kept(const uint8_t *parts, const uint16_t *tiles,
                uint32_t count, uint32_t index, uint8_t role)
{
    return index < count && parts[index] == role && (tiles[index] & 0x0C00u);
}

uint16_t G2_ForestVisualId(const uint8_t *parts, const uint16_t *native,
                         const uint16_t *tiles, uint16_t width, uint16_t height,
                         uint32_t k, uint16_t currentId)
{
    uint32_t count = (uint32_t)width * height, below = k + width, lateral;
    uint16_t old;
    uint8_t role;
    int left, sideRemoved, belowRemoved, outer, cap;
    if (!parts || !native || !tiles || !width || !height || k >= count) return currentId;
    role = parts[k];
    if (!role) return currentId;
    if (role==G2_FOREST_LONG_GRASS || role==G2_FOREST_LONG_GRASS_ROOT)
    {
        if ((currentId==1u || currentId==2u || currentId==0xDu || currentId==0x121u)
            && k>=width && (tiles[k-width]&0x03FFu)==0x15u && !(tiles[k-width]&0x0C00u))
            return 0x208u;
        return currentId;
    }
    if (!(tiles[k] & 0x0C00u))
    {
        if (currentId != 1u && currentId != 0xDu && currentId != 0x121u) return currentId;
        if (role == G2_FOREST_BIG_BOTTOM_LEFT && Kept(parts,tiles,count,below,G2_FOREST_BIG_TOP_LEFT)) return 0x1CEu;
        if (role == G2_FOREST_BIG_BOTTOM_RIGHT && Kept(parts,tiles,count,below,G2_FOREST_BIG_TOP_RIGHT)) return 0x1CFu;
        if (role == G2_FOREST_SMALL_BODY && Kept(parts,tiles,count,below,G2_FOREST_SMALL_BODY)) return 0xEu;
        return currentId;
    }
    old = native[k] & 0x03FFu;
    if (role == G2_FOREST_SMALL_BODY)
    {
        if ((old == 0xC6u || old == 0xC7u) && Removed(parts,native,tiles,count,below))
            return old == 0xC6u ? 0x16u : 0x17u;
        return currentId;
    }
    left = role == G2_FOREST_BIG_TOP_LEFT || role == G2_FOREST_BIG_BOTTOM_LEFT;
    lateral = left ? k - 1u : k + 1u;
    sideRemoved = ((left && k % width) || (!left && k % width + 1u < width))
        && Removed(parts,native,tiles,count,lateral);
    if (role == G2_FOREST_BIG_TOP_LEFT || role == G2_FOREST_BIG_TOP_RIGHT)
        return sideRemoved ? (left ? 0x1D6u : 0x1D7u) : currentId;
    if (role != G2_FOREST_BIG_BOTTOM_LEFT && role != G2_FOREST_BIG_BOTTOM_RIGHT) return currentId;
    belowRemoved = Removed(parts,native,tiles,count,below);
    if (!sideRemoved && !belowRemoved) return currentId;
    outer = sideRemoved || old == 0x1DEu || old == 0x1DFu || old == 0x1E6u || old == 0x1E7u;
    cap = (old == 0x1DCu || old == 0x1DDu || old == 0x1DEu || old == 0x1DFu) && !belowRemoved;
    if (left) return cap ? (outer ? 0x1DEu : 0x1DCu) : (outer ? 0x1E6u : 0x1E4u);
    return cap ? (outer ? 0x1DFu : 0x1DDu) : (outer ? 0x1E7u : 0x1E5u);
}
