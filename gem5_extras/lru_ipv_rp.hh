/*
 * gem5 replacement policy: true LRU with an insertion/promotion vector.
 */
#ifndef LRUIPV_LRU_IPV_RP_HH
#define LRUIPV_LRU_IPV_RP_HH

#include <memory>
#include <vector>

#include "ipv_stack.hh"
#include "mem/cache/replacement_policies/base.hh"

namespace gem5
{

struct LRUIPVRPParams;

namespace replacement_policy
{

class LRUIPV : public Base
{
  protected:
    /** Each block knows its way and shares its set's recency stack. */
    struct LRUIPVReplData : ReplacementData
    {
        std::shared_ptr<lruipv::IPVStack> stack;
        const unsigned way;

        LRUIPVReplData(std::shared_ptr<lruipv::IPVStack> s, unsigned w)
            : stack(std::move(s)), way(w)
        {}
    };

    const unsigned numWays;
    const std::vector<unsigned> ipv;

    /** Entries are instantiated set by set, in way order. */
    uint64_t count = 0;
    std::shared_ptr<lruipv::IPVStack> currentStack;

  public:
    typedef LRUIPVRPParams Params;
    LRUIPV(const Params &p);
    ~LRUIPV() = default;

    void invalidate(const std::shared_ptr<ReplacementData>&
        replacement_data) override;
    void touch(const std::shared_ptr<ReplacementData>&
        replacement_data) const override;
    void reset(const std::shared_ptr<ReplacementData>&
        replacement_data) const override;
    ReplaceableEntry* getVictim(
        const ReplacementCandidates& candidates) const override;
    std::shared_ptr<ReplacementData> instantiateEntry() override;
};

} // namespace replacement_policy
} // namespace gem5

#endif // LRUIPV_LRU_IPV_RP_HH
