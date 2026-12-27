// Layered testbench: random stimulus -> driver -> DUT -> scoreboard.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include "dma.hpp"

struct Txn { uint32_t src, dst, len; bool irq_en; };

static int failures = 0;
static void check(bool ok, const char* msg) { if (!ok) { ++failures; std::printf("FAIL: %s\n", msg); } }

static void drive(Dma& d, const Txn& t) {
    d.write(reg::SRC, t.src);
    d.write(reg::DST, t.dst);
    d.write(reg::LEN, t.len);
    d.write(reg::CTRL, CTRL_START | (t.irq_en ? CTRL_IRQ_EN : 0u));
}
static uint32_t wait_done(Dma& d, uint32_t limit) {
    uint32_t cycles = 0;
    while ((d.read(reg::STATUS) & ST_BUSY) && cycles < limit) { d.tick(); ++cycles; }
    return cycles;
}
static void run(Dma& d, std::vector<uint8_t>& mem, const Txn& t) {
    std::vector<uint8_t> expected = mem;  // reference model
    std::copy_n(mem.begin() + t.src, t.len, expected.begin() + t.dst);
    drive(d, t);
    check(wait_done(d, t.len + 10) == t.len, "cycle count");
    check(d.read(reg::STATUS) == ST_DONE, "DONE status");
    check(d.irq() == t.irq_en, "interrupt line");
    check(mem == expected, "memory contents");
    d.write(reg::STATUS, ST_DONE);
    check(!d.irq() && d.read(reg::STATUS) == 0, "interrupt clear");
}

int main(int argc, char** argv) {
    const unsigned seed = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 1;
    std::mt19937 rng(seed);
    std::vector<uint8_t> mem(4096);
    for (auto& b : mem) b = rng() & 0xFF;
    Dma d(mem);

    // Random: source in lower half, destination in upper half (no overlap).
    for (int i = 0; i < 1000; ++i) {
        const uint32_t len = 1 + rng() % 256;
        run(d, mem, {uint32_t(rng() % (2048 - len)), uint32_t(2048 + rng() % (2048 - len)), len, bool(rng() & 1)});
    }
    // Corner cases
    run(d, mem, {0, 4095, 1, true});  // last byte of memory
    for (const Txn& t : {Txn{0, 100, 0, true}, Txn{4090, 0, 7, true}, Txn{0, 0xFFFFFFFF, 2, true}}) {
        const auto before = mem;
        drive(d, t);
        check(d.read(reg::STATUS) == ST_ERR && d.irq(), "error reported");
        check(mem == before, "no write on error");
        d.write(reg::STATUS, ST_ERR);
    }
    drive(d, {0, 2048, 16, false});
    d.tick();
    d.write(reg::LEN, 999);
    check(d.read(reg::LEN) == 16, "registers locked while busy");
    wait_done(d, 100);

    std::printf("seed=%u failures=%d -> %s\n", seed, failures, failures ? "FAIL" : "PASS");
    return failures != 0;
}
