// Cycle-based C++ model of a simple DMA controller (one byte per clock).
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace reg { enum : uint32_t { SRC = 0x00, DST = 0x04, LEN = 0x08, CTRL = 0x0C, STATUS = 0x10 }; }
constexpr uint32_t CTRL_START = 1u << 0, CTRL_IRQ_EN = 1u << 1;
constexpr uint32_t ST_BUSY = 1u << 0, ST_DONE = 1u << 1, ST_ERR = 1u << 2;

class Dma {
public:
    explicit Dma(std::vector<uint8_t>& mem) : mem_(mem) {}

    void write(uint32_t addr, uint32_t v) {
        if (addr == reg::STATUS) { status_ &= ~(v & (ST_DONE | ST_ERR)); return; }  // write 1 to clear
        if (status_ & ST_BUSY) return;  // configuration is locked during a transfer
        if (addr == reg::SRC) src_ = v;
        else if (addr == reg::DST) dst_ = v;
        else if (addr == reg::LEN) len_ = v;
        else if (addr == reg::CTRL) {
            ctrl_ = v;
            if (v & CTRL_START) start();
        }
    }
    uint32_t read(uint32_t addr) const {
        switch (addr) {
            case reg::SRC: return src_;
            case reg::DST: return dst_;
            case reg::LEN: return len_;
            case reg::CTRL: return ctrl_;
            case reg::STATUS: return status_;
            default: return 0;
        }
    }
    void tick() {
        if (!(status_ & ST_BUSY)) return;
        mem_[dst_ + pos_] = mem_[src_ + pos_];
        if (++pos_ == len_) status_ = ST_DONE;
    }
    bool irq() const { return (ctrl_ & CTRL_IRQ_EN) && (status_ & (ST_DONE | ST_ERR)); }

private:
    void start() {
        const uint64_t size = mem_.size();
        pos_ = 0;
        const bool bad = len_ == 0 || uint64_t(src_) + len_ > size || uint64_t(dst_) + len_ > size;
        status_ = bad ? ST_ERR : ST_BUSY;
    }
    std::vector<uint8_t>& mem_;
    uint32_t src_ = 0, dst_ = 0, len_ = 0, ctrl_ = 0, status_ = 0;
    std::size_t pos_ = 0;
};
