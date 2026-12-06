#include "nqueen.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/resource.h>
#include <vector>

namespace {

constexpr int repetitions = 50;
constexpr auto run_time_limit = std::chrono::milliseconds(10000);

bool verifyCount(const char* algorithm, int n, std::uint64_t expected,
                 const nqueen::SearchResult& result) {
    const bool passed = result.status == nqueen::Status::completed &&
                        result.solution_count == expected;
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << algorithm << " findAll(N="
              << n << "): solutions=" << result.solution_count
              << ", expected=" << expected
              << ", transitions=" << result.state_transitions
              << ", auxiliary_bytes=" << result.auxiliary_memory_bytes << '\n';
    return passed;
}

bool verifyOne(const char* algorithm, int n,
               const nqueen::SearchResult& result) {
    const bool passed = result.status == nqueen::Status::completed &&
                        result.has_solution() &&
                        nqueen::isValidSolution(result.solution, n);
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << algorithm << " findOne(N="
              << n << "): valid_solution=" << (passed ? "yes" : "no")
              << ", transitions=" << result.state_transitions
              << ", auxiliary_bytes=" << result.auxiliary_memory_bytes << '\n';
    return passed;
}

int runVerification() {
    bool passed = true;
    passed &= verifyCount("StandardBacktracking", 8, 92,
                          nqueen::StandardBacktracking::findAll(8));
    passed &= verifyCount("BitmaskBacktracking", 8, 92,
                          nqueen::BitmaskBacktracking::findAll(8));
    passed &= verifyCount("StandardBacktracking", 12, 14200,
                          nqueen::StandardBacktracking::findAll(12));
    passed &= verifyCount("BitmaskBacktracking", 12, 14200,
                          nqueen::BitmaskBacktracking::findAll(12));

    passed &= verifyOne("StandardBacktracking", 8,
                        nqueen::StandardBacktracking::findOne(8));
    passed &= verifyOne("BitmaskBacktracking", 8,
                        nqueen::BitmaskBacktracking::findOne(8));
    passed &= verifyOne("MinConflicts", 1, nqueen::MinConflicts::findOne(1));
    passed &= verifyOne("MinConflicts", 1000,
                        nqueen::MinConflicts::findOne(1000));

    const auto unsupported = nqueen::BitmaskBacktracking::findOne(65);
    const bool unsupported_passed =
        unsupported.status == nqueen::Status::unsupported;
    std::cout << (unsupported_passed ? "[PASS] " : "[FAIL] ")
              << "BitmaskBacktracking N=65: "
              << (unsupported_passed ? "UNSUPPORTED" : "unexpectedly supported")
              << '\n';
    passed &= unsupported_passed;

    std::cout << (passed ? "Verification succeeded.\n"
                         : "Verification failed.\n");
    return passed ? 0 : 1;
}

enum class Algorithm {
    standard,
    bitmask,
    min_conflicts
};

std::string_view algorithmName(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::standard:
            return "StandardBacktracking";
        case Algorithm::bitmask:
            return "BitmaskBacktracking";
        case Algorithm::min_conflicts:
            return "MinConflicts";
    }
    return "Unknown";
}

nqueen::SearchResult runAlgorithm(Algorithm algorithm, int n, bool find_all,
                                  std::uint64_t seed) {
    switch (algorithm) {
        case Algorithm::standard:
            return find_all
                       ? nqueen::StandardBacktracking::findAll(n, run_time_limit)
                       : nqueen::StandardBacktracking::findOne(n, run_time_limit);
        case Algorithm::bitmask:
            return find_all
                       ? nqueen::BitmaskBacktracking::findAll(n, run_time_limit)
                       : nqueen::BitmaskBacktracking::findOne(n, run_time_limit);
        case Algorithm::min_conflicts:
            return nqueen::MinConflicts::findOne(n, seed, run_time_limit);
    }
    return {};
}

std::string_view statusName(nqueen::Status status) {
    switch (status) {
        case nqueen::Status::completed:
            return "COMPLETED";
        case nqueen::Status::unsupported:
            return "UNSUPPORTED";
        case nqueen::Status::timeout:
            return "TIMEOUT";
    }
    return "UNKNOWN";
}

struct Sample {
    double elapsed_ms;
    std::uint64_t transitions;
};

struct BenchmarkRow {
    std::string track;
    std::string algorithm;
    int n = 0;
    std::string status = "COMPLETED";
    int attempts = 0;
    int completed_runs = 0;
    std::optional<double> trimmed_mean_ms;
    std::optional<double> std_ms;
    std::optional<double> avg_transitions;
    std::size_t aux_bytes = 0;
    long peak_rss_kb = 0;
    std::optional<double> timeout_ms;
    std::uint64_t solutions = 0;
    std::uint64_t checksum = 1469598103934665603ULL;
};

std::uint64_t solutionChecksum(const nqueen::SearchResult& result) {
    std::uint64_t checksum = result.solution_count;
    for (int col : result.solution) {
        checksum = checksum * 1099511628211ULL +
                   static_cast<std::uint64_t>(col + 1);
    }
    return checksum;
}

void calculateStatistics(BenchmarkRow& row,
                         const std::vector<Sample>& samples) {
    if (samples.empty()) {
        return;
    }

    std::vector<double> times;
    times.reserve(samples.size());
    long double transitions_sum = 0;
    for (const Sample& sample : samples) {
        times.push_back(sample.elapsed_ms);
        transitions_sum += sample.transitions;
    }
    std::sort(times.begin(), times.end());

    const std::size_t first = times.size() >= 3 ? 1 : 0;
    const std::size_t last = times.size() >= 3 ? times.size() - 1 : times.size();
    const long double trimmed_sum =
        std::accumulate(times.begin() + static_cast<std::ptrdiff_t>(first),
                        times.begin() + static_cast<std::ptrdiff_t>(last),
                        0.0L);
    row.trimmed_mean_ms =
        static_cast<double>(trimmed_sum / static_cast<long double>(last - first));
    row.avg_transitions =
        static_cast<double>(transitions_sum / samples.size());

    if (samples.size() >= 2) {
        long double squared_differences = 0;
        const long double mean =
            std::accumulate(times.begin(), times.end(), 0.0L) / times.size();
        for (double value : times) {
            const long double difference = value - mean;
            squared_differences += difference * difference;
        }
        row.std_ms = std::sqrt(static_cast<double>(
            squared_differences / static_cast<long double>(samples.size() - 1)));
    }
}

long processPeakRssKb() {
    struct rusage usage {};
    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        throw std::runtime_error("getrusage(RUSAGE_SELF) failed");
    }
    return usage.ru_maxrss;
}

std::string optionalNumber(const std::optional<double>& value) {
    if (!value.has_value()) {
        return {};
    }
    return std::to_string(*value);
}

void writeCsvRow(std::ofstream& output, const BenchmarkRow& row) {
    output << row.track << ',' << row.algorithm << ',' << row.n << ','
           << row.status << ',' << row.attempts << ',' << row.completed_runs
           << ',' << optionalNumber(row.trimmed_mean_ms) << ','
           << optionalNumber(row.std_ms) << ','
           << optionalNumber(row.avg_transitions) << ',' << row.aux_bytes << ','
           << row.peak_rss_kb << ',' << optionalNumber(row.timeout_ms) << ','
           << row.solutions << ',' << row.checksum << '\n';
    output.flush();
    if (!output) {
        throw std::runtime_error("failed to write benchmark CSV");
    }
}

BenchmarkRow benchmarkCombination(const std::string& track, Algorithm algorithm,
                                  int n, bool find_all,
                                  std::ofstream& csv) {
    BenchmarkRow row;
    row.track = track;
    row.algorithm = std::string(algorithmName(algorithm));
    row.n = n;
    std::vector<Sample> samples;
    samples.reserve(repetitions);

    std::cout << '[' << track << "] " << row.algorithm << " N=" << n
              << " — starting " << repetitions << " repetitions\n";

    for (int run = 0; run < repetitions; ++run) {
        const auto start = std::chrono::steady_clock::now();
        const std::uint64_t seed =
            0x4e515545454eULL +
            static_cast<std::uint64_t>(n) * 1009ULL +
            static_cast<std::uint64_t>(run);
        const nqueen::SearchResult result =
            runAlgorithm(algorithm, n, find_all, seed);
        const auto finish = std::chrono::steady_clock::now();
        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(finish - start).count();

        ++row.attempts;
        row.aux_bytes = result.auxiliary_memory_bytes;
        row.solutions = result.solution_count;
        row.checksum =
            row.checksum * 1099511628211ULL + solutionChecksum(result) +
            result.state_transitions;

        if (result.status == nqueen::Status::unsupported) {
            row.status = std::string(statusName(result.status));
            std::cout << "  unsupported; skipping remaining repetitions\n";
            break;
        }
        if (result.status == nqueen::Status::timeout) {
            row.status = std::string(statusName(result.status));
            row.timeout_ms = elapsed_ms;
            std::cout << "  timeout after " << std::fixed << std::setprecision(1)
                      << elapsed_ms << " ms; advancing to next N\n";
            break;
        }

        ++row.completed_runs;
        samples.push_back({elapsed_ms, result.state_transitions});
        std::cout << "\r  run " << std::setw(2) << std::setfill('0') << run + 1
                  << '/' << repetitions << std::setfill(' ') << " completed ("
                  << std::fixed << std::setprecision(3) << elapsed_ms << " ms)"
                  << std::flush;
    }
    std::cout << '\n';

    calculateStatistics(row, samples);
    row.peak_rss_kb = processPeakRssKb();
    writeCsvRow(csv, row);
    std::cout << "  status=" << row.status
              << ", trimmed_mean_ms=" << optionalNumber(row.trimmed_mean_ms)
              << ", avg_transitions=" << optionalNumber(row.avg_transitions)
              << ", peak_rss_kb=" << row.peak_rss_kb
              << ", checksum=" << row.checksum << '\n';
    return row;
}

void printCsvHeader(std::ofstream& output) {
    output << "track,algorithm,n,status,attempts,completed_runs,"
              "trimmed_mean_ms,std_ms,avg_transitions,aux_bytes,peak_rss_kb,"
              "timeout_ms,solutions,checksum\n";
    output.flush();
    if (!output) {
        throw std::runtime_error("failed to write benchmark CSV header");
    }
}

void runTrackA(std::vector<BenchmarkRow>& rows) {
    std::filesystem::create_directories("results");
    std::ofstream csv("results/track_a_all.csv");
    if (!csv) {
        throw std::runtime_error("cannot open results/track_a_all.csv");
    }
    printCsvHeader(csv);

    constexpr std::array<int, 6> sizes{8, 10, 12, 14, 15, 16};
    constexpr std::array<Algorithm, 2> algorithms{
        Algorithm::standard, Algorithm::bitmask};
    for (Algorithm algorithm : algorithms) {
        for (int n : sizes) {
            rows.push_back(benchmarkCombination("TrackA", algorithm, n, true, csv));
        }
    }
}

void runTrackB(std::vector<BenchmarkRow>& rows) {
    std::filesystem::create_directories("results");
    std::ofstream csv("results/track_b_single.csv");
    if (!csv) {
        throw std::runtime_error("cannot open results/track_b_single.csv");
    }
    printCsvHeader(csv);

    constexpr std::array<int, 11> sizes{8,  12, 16, 20, 24, 28,
                                        32, 50, 100, 500, 1000};
    constexpr std::array<Algorithm, 3> algorithms{
        Algorithm::standard, Algorithm::bitmask, Algorithm::min_conflicts};
    for (Algorithm algorithm : algorithms) {
        for (int n : sizes) {
            rows.push_back(benchmarkCombination("TrackB", algorithm, n, false, csv));
        }
    }
}

void printSummary(const std::vector<BenchmarkRow>& rows) {
    std::cout << "\nBenchmark summary\n"
              << std::left << std::setw(8) << "Track" << std::setw(24)
              << "Algorithm" << std::right << std::setw(6) << "N"
              << std::setw(12) << "Status" << std::setw(12) << "Mean ms"
              << std::setw(14) << "Avg nodes" << std::setw(12) << "RSS KB"
              << std::setw(20) << "Checksum" << '\n';
    for (const BenchmarkRow& row : rows) {
        std::cout << std::left << std::setw(8) << row.track << std::setw(24)
                  << row.algorithm << std::right << std::setw(6) << row.n
                  << std::setw(12) << row.status << std::setw(12)
                  << optionalNumber(row.trimmed_mean_ms) << std::setw(14)
                  << optionalNumber(row.avg_transitions) << std::setw(12)
                  << row.peak_rss_kb << std::setw(20) << row.checksum << '\n';
    }
}

int runBenchmark(bool track_a, bool track_b) {
    std::vector<BenchmarkRow> rows;
    if (track_a) {
        runTrackA(rows);
    }
    if (track_b) {
        runTrackB(rows);
    }
    printSummary(rows);
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0]
                  << " --verify | --track-a | --track-b | --all\n";
        return 2;
    }

    const std::string_view mode(argv[1]);
    try {
        if (mode == "--verify") {
            return runVerification();
        }
        if (mode == "--track-a") {
            return runBenchmark(true, false);
        }
        if (mode == "--track-b") {
            return runBenchmark(false, true);
        }
        if (mode == "--all") {
            return runBenchmark(true, true);
        }

        std::cerr << "Unknown mode: " << mode << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
