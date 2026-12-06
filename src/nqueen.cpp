#include "nqueen.hpp"

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>

namespace nqueen {
namespace {

constexpr std::uint64_t timeout_check_interval = 1U << 16;

void validateSize(int n) {
    if (n <= 0) {
        throw std::invalid_argument("N must be a positive integer");
    }
}

struct SearchControl {
    explicit SearchControl(std::chrono::milliseconds time_limit)
        : enabled(time_limit > std::chrono::milliseconds::zero()),
          deadline(std::chrono::steady_clock::now() + time_limit) {}

    [[nodiscard]] bool expired() const {
        return enabled && std::chrono::steady_clock::now() >= deadline;
    }

    bool enabled;
    std::chrono::steady_clock::time_point deadline;
};

std::size_t standardMemoryBytes(int n) {
    const std::size_t depth = static_cast<std::size_t>(n) + 1;
    return (static_cast<std::size_t>(n) + depth) * sizeof(int);
}

std::size_t bitmaskMemoryBytes(int n, bool keep_solution) {
    const std::size_t depth = static_cast<std::size_t>(n) + 1;
    const std::size_t board_bytes =
        keep_solution ? static_cast<std::size_t>(n) * sizeof(int) : 0;
    return depth * (sizeof(int) + 3 * sizeof(std::uint64_t)) + board_bytes;
}

std::size_t minConflictsMemoryBytes(int n) {
    const std::size_t size = static_cast<std::size_t>(n);
    const std::size_t diagonal_size = 2 * size - 1;
    return (size + size + 2 * diagonal_size + 2 * size) * sizeof(int);
}

struct StandardSearch {
    StandardSearch(int size, bool all, std::chrono::milliseconds time_limit)
        : n(size), find_all(all),
          columns(static_cast<std::size_t>(size)), control(time_limit) {}

    int n;
    bool find_all;
    std::vector<int> columns;
    SearchControl control;
    SearchResult result;

    void visit(int row) {
        if (result.status != Status::completed) {
            return;
        }
        ++result.state_transitions;
        if (result.state_transitions % timeout_check_interval == 0 &&
            control.expired()) {
            result.status = Status::timeout;
            return;
        }
        if (row == n) {
            ++result.solution_count;
            if (!find_all) {
                result.solution = std::move(columns);
            }
            return;
        }

        for (int col = 0; col < n; ++col) {
            bool safe = true;
            for (int previous_row = 0; previous_row < row; ++previous_row) {
                if (columns[static_cast<std::size_t>(previous_row)] == col ||
                    std::abs(columns[static_cast<std::size_t>(previous_row)] - col) ==
                        row - previous_row) {
                    safe = false;
                    break;
                }
            }
            if (!safe) {
                continue;
            }

            columns[static_cast<std::size_t>(row)] = col;
            visit(row + 1);
            if (result.status == Status::timeout) {
                return;
            }
            if (!find_all && result.has_solution()) {
                return;
            }
        }
    }
};

struct BitmaskSearch {
    BitmaskSearch(int size, bool all, std::uint64_t mask, bool keep_solution,
                  std::chrono::milliseconds time_limit)
        : n(size), find_all(all), board_mask(mask),
          columns(keep_solution ? static_cast<std::size_t>(size) : 0),
          control(time_limit) {}

    int n;
    bool find_all;
    std::uint64_t board_mask;
    std::vector<int> columns;
    SearchControl control;
    SearchResult result;

    void visit(int row, std::uint64_t cols, std::uint64_t diag1,
               std::uint64_t diag2) {
        if (result.status != Status::completed) {
            return;
        }
        ++result.state_transitions;
        if (result.state_transitions % timeout_check_interval == 0 &&
            control.expired()) {
            result.status = Status::timeout;
            return;
        }
        if (row == n) {
            ++result.solution_count;
            if (!find_all) {
                result.solution = std::move(columns);
            }
            return;
        }

        std::uint64_t available = board_mask & ~(cols | diag1 | diag2);
        while (available != 0) {
            const std::uint64_t bit = available & (~available + 1);
            available ^= bit;
            if (!find_all) {
                columns[static_cast<std::size_t>(row)] =
                    static_cast<int>(std::countr_zero(bit));
            }

            visit(row + 1, cols | bit, ((diag1 | bit) << 1) & board_mask,
                  (diag2 | bit) >> 1);
            if (result.status == Status::timeout) {
                return;
            }
            if (!find_all && result.has_solution()) {
                return;
            }
        }
    }
};

void addQueen(int row, int col, std::vector<int>& col_count,
              std::vector<int>& diag1_count, std::vector<int>& diag2_count,
              int delta) {
    col_count[static_cast<std::size_t>(col)] += delta;
    diag1_count[static_cast<std::size_t>(row + col)] += delta;
    const int diag2 = row - col + static_cast<int>(diag2_count.size() / 2);
    diag2_count[static_cast<std::size_t>(diag2)] += delta;
}

}  // namespace

SearchResult StandardBacktracking::findAll(
    int n, std::chrono::milliseconds time_limit) {
    validateSize(n);
    StandardSearch search(n, true, time_limit);
    search.result.auxiliary_memory_bytes = standardMemoryBytes(n);
    search.visit(0);
    return search.result;
}

SearchResult StandardBacktracking::findOne(
    int n, std::chrono::milliseconds time_limit) {
    validateSize(n);
    StandardSearch search(n, false, time_limit);
    search.result.auxiliary_memory_bytes = standardMemoryBytes(n);
    search.visit(0);
    return search.result;
}

SearchResult BitmaskBacktracking::findAll(
    int n, std::chrono::milliseconds time_limit) {
    validateSize(n);
    if (n > 64) {
        SearchResult result;
        result.status = Status::unsupported;
        return result;
    }

    const std::uint64_t board_mask =
        n == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << n) - 1;
    BitmaskSearch search(n, true, board_mask, false, time_limit);
    search.result.auxiliary_memory_bytes = bitmaskMemoryBytes(n, false);
    search.visit(0, 0, 0, 0);
    return search.result;
}

SearchResult BitmaskBacktracking::findOne(
    int n, std::chrono::milliseconds time_limit) {
    validateSize(n);
    if (n > 64) {
        SearchResult result;
        result.status = Status::unsupported;
        return result;
    }

    const std::uint64_t board_mask =
        n == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << n) - 1;
    BitmaskSearch search(n, false, board_mask, true, time_limit);
    search.result.auxiliary_memory_bytes = bitmaskMemoryBytes(n, true);
    search.visit(0, 0, 0, 0);
    return search.result;
}

SearchResult MinConflicts::findOne(
    int n, std::uint64_t seed, std::chrono::milliseconds time_limit) {
    validateSize(n);
    SearchControl control(time_limit);
    SearchResult result;
    result.auxiliary_memory_bytes = minConflictsMemoryBytes(n);

    if (n == 2 || n == 3) {
        return result;
    }

    std::mt19937_64 random(seed);
    std::vector<int> columns(static_cast<std::size_t>(n));
    std::vector<int> col_count(static_cast<std::size_t>(n));
    std::vector<int> diag1_count(static_cast<std::size_t>(2 * n - 1));
    std::vector<int> diag2_count(static_cast<std::size_t>(2 * n - 1));
    std::vector<int> conflicted_rows;
    conflicted_rows.reserve(static_cast<std::size_t>(n));

    const auto placeRandomBoard = [&]() {
        std::iota(columns.begin(), columns.end(), 0);
        std::shuffle(columns.begin(), columns.end(), random);
        std::fill(col_count.begin(), col_count.end(), 0);
        std::fill(diag1_count.begin(), diag1_count.end(), 0);
        std::fill(diag2_count.begin(), diag2_count.end(), 0);
        for (int row = 0; row < n; ++row) {
            addQueen(row, columns[static_cast<std::size_t>(row)], col_count,
                     diag1_count, diag2_count, 1);
        }
    };

    if (n == 1) {
        result.solution = {0};
        result.solution_count = 1;
        return result;
    }

    const int restart_after = 4 * n;
    int steps_since_restart = 0;
    placeRandomBoard();

    while (true) {
        if (control.expired()) {
            result.status = Status::timeout;
            return result;
        }
        conflicted_rows.clear();
        for (int row = 0; row < n; ++row) {
            const int col = columns[static_cast<std::size_t>(row)];
            if (col_count[static_cast<std::size_t>(col)] > 1 ||
                diag1_count[static_cast<std::size_t>(row + col)] > 1 ||
                diag2_count[static_cast<std::size_t>(row - col + n - 1)] > 1) {
                conflicted_rows.push_back(row);
            }
        }

        if (conflicted_rows.empty()) {
            result.solution = std::move(columns);
            result.solution_count = 1;
            return result;
        }

        if (steps_since_restart > restart_after) {
            placeRandomBoard();
            steps_since_restart = 0;
            continue;
        }

        std::uniform_int_distribution<std::size_t> row_pick(
            0, conflicted_rows.size() - 1);
        const int row = conflicted_rows[row_pick(random)];
        const int old_col = columns[static_cast<std::size_t>(row)];
        addQueen(row, old_col, col_count, diag1_count, diag2_count, -1);

        int minimum_conflicts = n * 3;
        std::vector<int> best_columns;
        best_columns.reserve(static_cast<std::size_t>(n));
        for (int col = 0; col < n; ++col) {
            const int conflicts =
                col_count[static_cast<std::size_t>(col)] +
                diag1_count[static_cast<std::size_t>(row + col)] +
                diag2_count[static_cast<std::size_t>(row - col + n - 1)];
            if (conflicts < minimum_conflicts) {
                minimum_conflicts = conflicts;
                best_columns.clear();
                best_columns.push_back(col);
            } else if (conflicts == minimum_conflicts) {
                best_columns.push_back(col);
            }
        }

        std::uniform_int_distribution<std::size_t> col_pick(
            0, best_columns.size() - 1);
        const int new_col = best_columns[col_pick(random)];
        columns[static_cast<std::size_t>(row)] = new_col;
        addQueen(row, new_col, col_count, diag1_count, diag2_count, 1);
        if (new_col != old_col) {
            ++result.state_transitions;
        }
        ++steps_since_restart;
    }
}

bool isValidSolution(const std::vector<int>& solution, int n) {
    if (n <= 0 || solution.size() != static_cast<std::size_t>(n)) {
        return false;
    }

    for (int row = 0; row < n; ++row) {
        const int col = solution[static_cast<std::size_t>(row)];
        if (col < 0 || col >= n) {
            return false;
        }
        for (int previous_row = 0; previous_row < row; ++previous_row) {
            const int previous_col = solution[static_cast<std::size_t>(previous_row)];
            if (previous_col == col ||
                std::abs(previous_col - col) == row - previous_row) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace nqueen
