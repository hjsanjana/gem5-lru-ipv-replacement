from m5.objects.ReplacementPolicies import BaseReplacementPolicy
from m5.params import *
from m5.proxy import *


class LRUIPVRP(BaseReplacementPolicy):
    type = "LRUIPVRP"
    cxx_class = "gem5::replacement_policy::LRUIPV"
    cxx_header = "lru_ipv_rp.hh"

    num_ways = Param.Unsigned(Parent.assoc, "Associativity of the cache")
    # The vector Jimenez evolved for a 16-way last-level cache (MICRO 2013,
    # section 2.5). 16 promotion entries, then the insertion position.
    ipv = VectorParam.Unsigned(
        [0, 0, 1, 0, 3, 0, 1, 2, 1, 0, 5, 1, 0, 0, 1, 11, 13],
        "Insertion/promotion vector, num_ways + 1 entries",
    )
