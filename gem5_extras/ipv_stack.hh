/*
 * Recency stack for one cache set, driven by an insertion/promotion vector
 * (IPV), after D. A. Jimenez, "Insertion and Promotion for Tree-Based
 * PseudoLRU Last-Level Caches", MICRO-46, 2013, section 2.3.
 *
 * Position 0 is most recently used, position k-1 is next to be evicted.
 * For a k-way set the vector V has k+1 entries:
 *   V[i], i < k : where a block at position i moves when it is hit
 *   V[k]        : where an incoming block is placed
 * If the new position is below the old one (towards 0), the blocks in between
 * shift down by one; otherwise they shift up by one.
 *
 * This header has no gem5 dependency so it can be unit tested on its own.
 */
#ifndef LRUIPV_IPV_STACK_HH
#define LRUIPV_IPV_STACK_HH

#include <cstdint>
#include <vector>

namespace lruipv
{

class IPVStack
{
  public:
    explicit IPVStack(unsigned ways) : pos(ways), valid(ways, false)
    {
        for (unsigned w = 0; w < ways; ++w)
            pos[w] = w;
    }

    unsigned ways() const { return pos.size(); }
    unsigned position(unsigned way) const { return pos[way]; }
    bool isValid(unsigned way) const { return valid[way]; }

    /** A hit on `way`. */
    void
    hit(unsigned way, const std::vector<unsigned> &ipv)
    {
        moveTo(way, ipv[pos[way]]);
    }

    /** A new block has been filled into `way`. */
    void
    insert(unsigned way, const std::vector<unsigned> &ipv)
    {
        valid[way] = true;
        moveTo(way, ipv[ways()]);
    }

    /** `way` no longer holds a block: make it the next to be reused. */
    void
    invalidate(unsigned way)
    {
        valid[way] = false;
        moveTo(way, ways() - 1);
    }

  private:
    void
    moveTo(unsigned way, unsigned target)
    {
        const unsigned from = pos[way];
        for (unsigned &p : pos) {
            if (target < from && p >= target && p < from)
                ++p;
            else if (target > from && p > from && p <= target)
                --p;
        }
        pos[way] = target;
    }

    std::vector<unsigned> pos;   // pos[way] = stack position
    std::vector<bool> valid;
};

} // namespace lruipv

#endif // LRUIPV_IPV_STACK_HH
