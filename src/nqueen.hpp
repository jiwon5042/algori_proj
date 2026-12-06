#ifndef NQUEEN_HPP
#define NQUEEN_HPP

#include <cstddef>
#include <chrono>
#include <cstdint>
#include <vector>

namespace nqueen {

enum class Status {
    completed,
    unsupported,
    timeout
};

struct SearchResult {
    Status status = Status::completed;
    std::uint64_t solution_count = 0;
    std::vector<int> solution;
    std::uint64_t state_transitions = 0;
    // Logical search-state estimate; excludes runtime and allocator metadata.
    std::size_t auxiliary_memory_bytes = 0;

    [[nodiscard]] bool has_solution() const noexcept {
        return solution_count > 0;
    }
};

class StandardBacktracking {
public:
    [[nodiscard]] static SearchResult findAll(
        int n, std::chrono::milliseconds time_limit = std::chrono::milliseconds::zero());
    [[nodiscard]] static SearchResult findOne(
        int n, std::chrono::milliseconds time_limit = std::chrono::milliseconds::zero());
};

class BitmaskBacktracking {
public:
    [[nodiscard]] static SearchResult findAll(
        int n, std::chrono::milliseconds time_limit = std::chrono::milliseconds::zero());
    [[nodiscard]] static SearchResult findOne(
        int n, std::chrono::milliseconds time_limit = std::chrono::milliseconds::zero());
};

class MinConflicts {
public:
    [[nodiscard]] static SearchResult findOne(
        int n, std::uint64_t seed = 0x4e515545454eULL,
        std::chrono::milliseconds time_limit = std::chrono::milliseconds::zero());
};

[[nodiscard]] bool isValidSolution(const std::vector<int>& solution, int n);

}  // namespace nqueen

#endif
