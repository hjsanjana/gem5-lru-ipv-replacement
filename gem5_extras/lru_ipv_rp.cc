#include "lru_ipv_rp.hh"

#include <cassert>

#include "base/logging.hh"
#include "params/LRUIPVRP.hh"

namespace gem5
{

namespace replacement_policy
{

LRUIPV::LRUIPV(const Params &p)
  : Base(p), numWays(p.num_ways), ipv(p.ipv.begin(), p.ipv.end())
{
    fatal_if(ipv.size() != numWays + 1,
             "IPV needs %d entries for a %d-way cache, got %d",
             numWays + 1, numWays, ipv.size());
    for (unsigned v : ipv)
        fatal_if(v >= numWays, "IPV entry %d is not a position in 0..%d",
                 v, numWays - 1);
}

void
LRUIPV::invalidate(const std::shared_ptr<ReplacementData>& replacement_data)
{
    auto data = std::static_pointer_cast<LRUIPVReplData>(replacement_data);
    data->stack->invalidate(data->way);
}

void
LRUIPV::touch(const std::shared_ptr<ReplacementData>& replacement_data) const
{
    auto data = std::static_pointer_cast<LRUIPVReplData>(replacement_data);
    data->stack->hit(data->way, ipv);
}

void
LRUIPV::reset(const std::shared_ptr<ReplacementData>& replacement_data) const
{
    auto data = std::static_pointer_cast<LRUIPVReplData>(replacement_data);
    data->stack->insert(data->way, ipv);
}

ReplaceableEntry*
LRUIPV::getVictim(const ReplacementCandidates& candidates) const
{
    assert(!candidates.empty());

    // an empty way if there is one, otherwise the deepest in the stack
    ReplaceableEntry* victim = nullptr;
    unsigned deepest = 0;
    for (const auto& candidate : candidates) {
        auto data = std::static_pointer_cast<LRUIPVReplData>(
            candidate->replacementData);
        if (!data->stack->isValid(data->way))
            return candidate;
        const unsigned position = data->stack->position(data->way);
        if (!victim || position > deepest) {
            victim = candidate;
            deepest = position;
        }
    }
    return victim;
}

std::shared_ptr<ReplacementData>
LRUIPV::instantiateEntry()
{
    const unsigned way = count % numWays;
    if (way == 0)
        currentStack = std::make_shared<lruipv::IPVStack>(numWays);
    ++count;
    return std::make_shared<LRUIPVReplData>(currentStack, way);
}

} // namespace replacement_policy
} // namespace gem5
