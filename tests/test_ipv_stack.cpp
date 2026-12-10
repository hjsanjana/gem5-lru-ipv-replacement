// Checks IPVStack against a second, deliberately naive implementation (a list
// where moving a block is "erase, then insert", which shifts the others by
// construction) and against the worked examples in the paper.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "ipv_stack.hh"

using lruipv::IPVStack;
using Vec = std::vector<unsigned>;

static int checks = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);           \
            std::exit(1);                                                 \
        }                                                                 \
    } while (0)

struct ListModel
{
    std::vector<unsigned> order;   // order[position] = way
    explicit ListModel(unsigned k)
    {
        for (unsigned w = 0; w < k; ++w)
            order.push_back(w);
    }
    unsigned position(unsigned way) const
    {
        return std::find(order.begin(), order.end(), way) - order.begin();
    }
    void moveTo(unsigned way, unsigned target)
    {
        order.erase(order.begin() + position(way));
        order.insert(order.begin() + target, way);
    }
};

static const Vec PAPER = {0, 0, 1, 0, 3, 0, 1, 2, 1, 0, 5, 1, 0, 0, 1, 11, 13};

static void
paperExamples()
{
    // "An incoming block is inserted into position 13. A block referenced in
    //  the LRU position is moved to position 11. A block referenced in
    //  position 2 is moved to position 1."
    IPVStack s(16);
    s.insert(15, PAPER);
    CHECK(s.position(15) == 13);
    CHECK(s.position(13) == 14 && s.position(14) == 15);   // shifted down

    IPVStack t(16);
    t.hit(15, PAPER);
    CHECK(t.position(15) == 11);
    t.hit(2, PAPER);
    CHECK(t.position(2) == 1 && t.position(1) == 2);
}

static void
randomAgainstModel(unsigned k, const Vec &ipv, unsigned seed)
{
    std::mt19937 rng(seed);
    IPVStack s(k);
    ListModel m(k);
    for (int op = 0; op < 20000; ++op) {
        const unsigned way = rng() % k, what = rng() % 10;
        if (what < 6) {
            s.hit(way, ipv);
            m.moveTo(way, ipv[m.position(way)]);
        } else if (what < 9) {
            s.insert(way, ipv);
            m.moveTo(way, ipv[k]);
        } else {
            s.invalidate(way);
            m.moveTo(way, k - 1);
        }
        for (unsigned w = 0; w < k; ++w)
            CHECK(s.position(w) == m.position(w));
    }
}

// With an all-zero vector the policy must be exactly LRU.
static void
zeroVectorIsLRU(unsigned k, unsigned seed)
{
    std::mt19937 rng(seed);
    const Vec zeros(k + 1, 0);
    IPVStack s(k);
    std::vector<long> last(k, -1);
    for (unsigned w = 0; w < k; ++w) {
        s.insert(w, zeros);
        last[w] = w;
    }
    for (long t = k; t < 20000; ++t) {
        const unsigned way = rng() % k;
        s.hit(way, zeros);
        last[way] = t;
        const unsigned oldest =
            std::min_element(last.begin(), last.end()) - last.begin();
        CHECK(s.position(oldest) == k - 1);
    }
}

int
main()
{
    paperExamples();
    randomAgainstModel(16, PAPER, 1);
    std::mt19937 rng(7);
    for (unsigned k : {2u, 4u, 8u, 16u}) {
        zeroVectorIsLRU(k, k);
        for (int trial = 0; trial < 5; ++trial) {
            Vec v(k + 1);
            for (unsigned &x : v)
                x = rng() % k;
            randomAgainstModel(k, v, trial);
        }
    }
    std::printf("PASS: %d checks\n", checks);
    return 0;
}
