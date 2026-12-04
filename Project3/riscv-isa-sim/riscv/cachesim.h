// See LICENSE for license details.

#ifndef _RISCV_CACHE_SIM_H
#define _RISCV_CACHE_SIM_H

#include "memtracer.h"
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector> // to store timestamp for LRU

// This class might not neeeded...
class [[maybe_unused]] lfsr_t {
public:
    lfsr_t()
        : reg(1) { }
    lfsr_t(const lfsr_t &lfsr)
        : reg(lfsr.reg) { }
    uint32_t next() { return reg = (reg >> 1) ^ (-(reg & 1) & 0xd0000001); }

private:
    uint32_t reg;
};

class cache_sim_t {
public:
    cache_sim_t(size_t sets, size_t ways, size_t linesz, const char *name);
    cache_sim_t(const cache_sim_t &rhs);
    virtual ~cache_sim_t();

    void access(uint64_t addr, size_t bytes, bool store);
    void print_stats();
    void set_miss_handler(cache_sim_t *mh) { miss_handler = mh; }
    void set_log(bool _log) { log = _log; }

    static cache_sim_t *construct(const char *config, const char *name);

protected:
    static const uint64_t VALID = 1ULL << 63;
    static const uint64_t DIRTY = 1ULL << 62;

    virtual uint64_t *check_tag(uint64_t addr);
    virtual uint64_t victimize(uint64_t addr);

    /// @brief Update the LRU information for the given address.
    /// @param addr The address that was accessed.
    virtual void update_lru(uint64_t addr);

    // this is not needed for LRU...
    // we can remove it, but leave it for now.
    [[maybe_unused]] lfsr_t lfsr;

    cache_sim_t *miss_handler;

    size_t sets;
    size_t ways;
    size_t linesz;
    size_t idx_shift;

    uint64_t *tags;

    // fields to support LRU

    /// @brief Last used timestamps for each cache line
    std::vector<uint64_t> last_used;

    /// @brief Clock to track the order of accesses
    uint64_t access_clock;

    // end fields

    uint64_t read_accesses;
    uint64_t read_misses;
    uint64_t bytes_read;
    uint64_t write_accesses;
    uint64_t write_misses;
    uint64_t bytes_written;
    uint64_t writebacks;

    std::string name;
    bool log;

    void init();
};

class fa_cache_sim_t : public cache_sim_t {
public:
    fa_cache_sim_t(size_t ways, size_t linesz, const char *name);
    virtual uint64_t *check_tag(uint64_t addr) override;
    virtual uint64_t victimize(uint64_t addr) override;

protected:
    virtual void update_lru(uint64_t addr) override;

private:
    static bool cmp(uint64_t a, uint64_t b);
    std::map<uint64_t, uint64_t> tags;
    std::map<uint64_t, uint64_t> fa_last_used;
};

class cache_memtracer_t : public memtracer_t {
public:
    cache_memtracer_t(const char *config, const char *name) {
        cache = cache_sim_t::construct(config, name);
    }
    ~cache_memtracer_t() {
        delete cache;
    }
    void set_miss_handler(cache_sim_t *mh) {
        cache->set_miss_handler(mh);
    }
    void set_log(bool log) {
        cache->set_log(log);
    }

protected:
    cache_sim_t *cache;
};

class icache_sim_t : public cache_memtracer_t {
public:
    icache_sim_t(const char *config)
        : cache_memtracer_t(config, "I$") { }
    bool interested_in_range(uint64_t begin, uint64_t end, access_type type) {
        return type == FETCH;
    }
    void trace(uint64_t addr, size_t bytes, access_type type) {
        if (type == FETCH)
            cache->access(addr, bytes, false);
    }
};

class dcache_sim_t : public cache_memtracer_t {
public:
    dcache_sim_t(const char *config)
        : cache_memtracer_t(config, "D$") { }
    bool interested_in_range(uint64_t begin, uint64_t end, access_type type) {
        return type == LOAD || type == STORE;
    }
    void trace(uint64_t addr, size_t bytes, access_type type) {
        if (type == LOAD || type == STORE)
            cache->access(addr, bytes, type == STORE);
    }
};

#endif
