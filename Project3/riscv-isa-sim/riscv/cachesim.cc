// See LICENSE for license details.

#include "cachesim.h"
#include "common.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>

cache_sim_t::cache_sim_t(size_t _sets, size_t _ways, size_t _linesz, const char *_name)
    : sets{_sets}
    , ways{_ways}
    , linesz{_linesz}
    , name{_name}
    , log{false} {
    init();
}

static void help() {
    std::cerr << "Cache configurations must be of the form" << std::endl;
    std::cerr << "  sets:ways:blocksize" << std::endl;
    std::cerr << "where sets, ways, and blocksize are positive integers, with" << std::endl;
    std::cerr << "sets and blocksize both powers of two and blocksize at least 8." << std::endl;
    exit(1);
}

/**
 * @note For proj3, we need to modify both fa_cache_sim_t and cache_sim_t
 * to implement LRU
 */
cache_sim_t *cache_sim_t::construct(const char *config, const char *name) {
    const char *wp = strchr(config, ':');
    if (!wp++)
        help();
    const char *bp = strchr(wp, ':');
    if (!bp++)
        help();

    size_t sets = atoi(std::string(config, wp).c_str());
    size_t ways = atoi(std::string(wp, bp).c_str());
    size_t linesz = atoi(bp);

    if (ways > 4 /* empirical */ && sets == 1)
        return new fa_cache_sim_t(ways, linesz, name);
    return new cache_sim_t(sets, ways, linesz, name);
}

void cache_sim_t::init() {
    if (sets == 0 || (sets & (sets - 1)))
        help();
    if (linesz < 8 || (linesz & (linesz - 1)))
        help();

    idx_shift = 0;
    for (size_t x{linesz}; x > 1; x >>= 1)
        idx_shift++;

    tags = new uint64_t[sets * ways]();
    read_accesses = 0;
    read_misses = 0;
    bytes_read = 0;
    write_accesses = 0;
    write_misses = 0;
    bytes_written = 0;
    writebacks = 0;

    miss_handler = nullptr;

    // LRU initialization

    last_used.assign(sets * ways, 0);
    access_clock = 0; // The clock is 0 at the start
}

// Copy constructor
cache_sim_t::cache_sim_t(const cache_sim_t &rhs)
    : sets{rhs.sets}
    , ways{rhs.ways}
    , linesz{rhs.linesz}
    , idx_shift{rhs.idx_shift}
    , last_used{rhs.last_used}
    , access_clock{rhs.access_clock}
    , name{rhs.name}
    , log{false} {
    tags = new uint64_t[sets * ways];
    memcpy(tags, rhs.tags, sets * ways * sizeof(*tags));
}

cache_sim_t::~cache_sim_t() {
    print_stats();
    delete[] tags;
}

void cache_sim_t::print_stats() {
    if (read_accesses + write_accesses == 0)
        return;

    float mr = 100.0f * (read_misses + write_misses) / (read_accesses + write_accesses);

    std::cout << std::setprecision(3) << std::fixed;
    std::cout << name << " ";
    std::cout << "Bytes Read:            " << bytes_read << std::endl;
    std::cout << name << " ";
    std::cout << "Bytes Written:         " << bytes_written << std::endl;
    std::cout << name << " ";
    std::cout << "Read Accesses:         " << read_accesses << std::endl;
    std::cout << name << " ";
    std::cout << "Write Accesses:        " << write_accesses << std::endl;
    std::cout << name << " ";
    std::cout << "Read Misses:           " << read_misses << std::endl;
    std::cout << name << " ";
    std::cout << "Write Misses:          " << write_misses << std::endl;
    std::cout << name << " ";
    std::cout << "Writebacks:            " << writebacks << std::endl;
    std::cout << name << " ";
    std::cout << "Miss Rate:             " << mr << '%' << std::endl;
}

uint64_t *cache_sim_t::check_tag(uint64_t addr) {
    size_t idx = (addr >> idx_shift) & (sets - 1);
    size_t tag = (addr >> idx_shift) | VALID;

    for (size_t i = 0; i < ways; i++)
        if (tag == (tags[idx * ways + i] & ~DIRTY))
            return &tags[idx * ways + i];

    return nullptr;
}

void cache_sim_t::update_lru(uint64_t addr) {
    // find cache line
    uint64_t *line{check_tag(addr)};
    if (line == nullptr)
        return;

    size_t line_idx{static_cast<size_t>(line - tags)};

    access_clock += 1; // increase clock
    last_used[line_idx] = access_clock;
}

uint64_t cache_sim_t::victimize(uint64_t addr) {
    size_t idx{(addr >> idx_shift) & (sets - 1)};

    // The legacy code
    // size_t way = lfsr.next() % ways;

    size_t base{idx * ways};
    size_t victim_idx{base};
    bool found_invalid{false};

    // Step 1. Check for invalid lines
    for (size_t i{}; i < ways; i++) {
        if (size_t cand{base + i}; (tags[cand] & VALID) == 0) {
            victim_idx = cand;
            found_invalid = true;
            break;
        }
    }

    // Step 2. If no invalid, find LRU victim
    if (!found_invalid) {
        for (size_t i{1}; i < ways; i++) {
            if (size_t cand{base + i}; last_used[cand] < last_used[victim_idx])
                victim_idx = cand;
        }
    }

    // The legacy code
    // uint64_t victim = tags[idx * ways + way];
    // tags[idx * ways + way] = (addr >> idx_shift) | VALID;

    uint64_t victim{tags[victim_idx]};
    tags[victim_idx] = (addr >> idx_shift) | VALID;

    return victim;
}

void cache_sim_t::access(uint64_t addr, size_t bytes, bool store) {
    store ? write_accesses++ : read_accesses++;
    (store ? bytes_written : bytes_read) += bytes;

    // Cache hit!
    uint64_t *hit_way{check_tag(addr)};
    if (hit_way != nullptr) [[likely]] {
        if (store)
            *hit_way |= DIRTY;

        update_lru(addr); // Update LRU here
        return;
    }

    store ? write_misses++ : read_misses++;
    if (log) {
        std::cerr << name << " "
                  << (store ? "write" : "read") << " miss 0x"
                  << std::hex << addr << std::endl;
    }

    // Cache miss!
    uint64_t victim{victimize(addr)};

    if ((victim & (VALID | DIRTY)) == (VALID | DIRTY)) {
        uint64_t dirty_addr{(victim & ~(VALID | DIRTY)) << idx_shift};
        if (miss_handler)
            miss_handler->access(dirty_addr, linesz, true);

        writebacks++;
    }

    if (miss_handler)
        miss_handler->access(addr & ~(linesz - 1), linesz, false);

    if (store)
        *check_tag(addr) |= DIRTY;

    update_lru(addr); // Update LRU here, too
}

fa_cache_sim_t::fa_cache_sim_t(size_t ways, size_t linesz, const char *name)
    : cache_sim_t{1, ways, linesz, name} {
}

uint64_t *fa_cache_sim_t::check_tag(uint64_t addr) {
    auto it{tags.find(addr >> idx_shift)};
    return it == std::end(tags) ? nullptr : &it->second;
}

void fa_cache_sim_t::update_lru(uint64_t addr) {
    const uint64_t idx{addr >> idx_shift};

    if (auto it{tags.find(idx)}; it == std::end(tags))
        return;

    access_clock += 1; // increase clock
    fa_last_used[idx] = access_clock;
}

uint64_t fa_cache_sim_t::victimize(uint64_t addr) {
    uint64_t old_tag = 0;

    if (std::size(tags) >= ways) {
        // Search for min timestamp
        auto lru_it{std::begin(fa_last_used)};
        for (auto it{std::begin(fa_last_used)}; it != std::end(fa_last_used); ++it) {
            if (it->second < lru_it->second)
                lru_it = it;
        }

        // Found.
        if (auto tag_it{tags.find(lru_it->first)}; tag_it != std::end(tags)) {
            old_tag = tag_it->second;
            tags.erase(tag_it);
        }
        fa_last_used.erase(lru_it);
    }

    // Insert new cache line
    const uint64_t idx{addr >> idx_shift};
    tags[idx] = idx | VALID;
    return old_tag;
}
