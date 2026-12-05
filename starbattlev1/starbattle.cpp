#include "starbattle-provided.h"
#include <array>
#include <cstdint>
#include <vector>
#include <deque>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <limits>
#include <mutex>
#include <sstream>
#include <thread>

struct OpenRegion {
    std::uint8_t index;  // position in the puzzle's region list
    int free_count;      // cells of the region that are still free
    double centre_dist;  // squared distance of the free cells' centre of mass from the board centre
};

static bool open_before(const OpenRegion& a, const OpenRegion& b) {
    if (a.free_count != b.free_count) return a.free_count < b.free_count;
    if (a.centre_dist != b.centre_dist) return a.centre_dist > b.centre_dist;
    return a.index < b.index;
}

struct CellPair {
    Cell x;
    Cell y;
};

static std::vector<CellPair> free_pairs(const Region& region, const Grid& grid) {
    std::vector<CellPair> pairs;
    const std::vector<Cell>& cells = region.cells();
    for (std::size_t i = 0; i < cells.size(); ++i) {
        if (grid.get(cells[i]) != State::Free) continue;
        for (std::size_t j = i + 1; j < cells.size(); ++j) {
            if (grid.get(cells[j]) != State::Free) continue;
            if (cells[i].distance_to(cells[j]) >= 2) pairs.push_back({cells[i], cells[j]});
        }
    }
    return pairs;
}

// Every grid reachable by placing both stars of this region on a legal pair of cells.
static std::deque<Grid> neighbours(const Region& region, const Grid& grid) {
    std::deque<Grid> nbrs;
    for (const CellPair& pair : free_pairs(region, grid)) {
        // Reject the pair from the stored counts before copying the grid: each of its
        // two stars adds 1 to its row and column (2 to one line if both share it).
        const int row_x = grid.stars_in_row(pair.x.y()) + 1;
        const int col_x = grid.stars_in_col(pair.x.x()) + 1;
        const int row_y = grid.stars_in_row(pair.y.y()) + 1 + (pair.x.y() == pair.y.y());
        const int col_y = grid.stars_in_col(pair.y.x()) + 1 + (pair.x.x() == pair.y.x());
        if (row_x > STARS_PER_UNIT || col_x > STARS_PER_UNIT ||
            row_y > STARS_PER_UNIT || col_y > STARS_PER_UNIT) {
            continue;
        }

        Grid next = grid;
        next.set(pair.x, State::Star);
        next.set(pair.y, State::Star);
        next.block_full_row(pair.x.y());
        next.block_full_row(pair.y.y());
        next.block_full_col(pair.x.x());
        next.block_full_col(pair.y.x());
        next.block_around(pair.x);
        next.block_around(pair.y);
        Region::blck_region(region, next);
        nbrs.push_back(next);
    }
    return nbrs;
}

static bool solve_helper(const Grid& grid, const std::deque<Region>& regions,
                         const std::uint8_t* order, std::size_t n, Grid& result);

// Tries each candidate grid in nbrs against the n regions listed in order.
static bool solve_helper_list(const std::deque<Grid>& nbrs, const std::deque<Region>& regions,
                              const std::uint8_t* order, std::size_t n, Grid& result) {
    for (const Grid& g : nbrs)
        if (solve_helper(g, regions, order, n, result)) return true;
    return false;
}

// order[0..n) are indices into regions for the regions still to be placed. At each step,
// count each region's free cells, give up if one can't fit STARS_PER_UNIT stars, re-sort,
// then place the first region and hand the rest to solve_helper_list.
// The ordering step does not allocate: the order lives on the stack.
static bool solve_helper(const Grid& grid, const std::deque<Region>& regions,
                         const std::uint8_t* order, std::size_t n, Grid& result) {
    if (n == 0) {
        result = grid;
        return true;
    }

    std::array<OpenRegion, GRID_SIZE> open;
    for (std::size_t k = 0; k < n; ++k) {
        int count = 0;
        double sum_x = 0.0, sum_y = 0.0;
        for (const Cell& c : regions[order[k]].cells()) {
            if (grid.get(c) != State::Free) continue;
            ++count;
            sum_x += c.x();
            sum_y += c.y();
        }
        if (count < STARS_PER_UNIT) return false;
        const double dx = sum_x / count - (GRID_SIZE - 1) / 2.0;
        const double dy = sum_y / count - (GRID_SIZE - 1) / 2.0;
        open[k] = OpenRegion{order[k], count, dx * dx + dy * dy};
    }
    std::sort(open.begin(), open.begin() + n, open_before);

    std::array<std::uint8_t, GRID_SIZE> rest;
    for (std::size_t k = 1; k < n; ++k) rest[k - 1] = open[k].index;

    return solve_helper_list(neighbours(regions[open[0].index], grid), regions,
                             rest.data(), n - 1, result);
}

bool solve(const Puzzle& puzzle, Grid& result) {
    const std::deque<Region>& regions = puzzle.regions();
    std::array<std::uint8_t, GRID_SIZE> order;
    for (std::size_t k = 0; k < regions.size(); ++k) order[k] = static_cast<std::uint8_t>(k);
    return solve_helper(Grid(), regions, order.data(), regions.size(), result);
}

// True if grid has STARS_PER_UNIT stars in every row, column and region,
// and no two stars touch (including diagonally).
bool validate(const Grid& grid, const Puzzle& puzzle) {
    std::vector<Cell> stars;
    for (int y = 0; y < GRID_SIZE; ++y)
        for (int x = 0; x < GRID_SIZE; ++x)
            if (grid.get(Cell(x, y)) == State::Star) stars.emplace_back(x, y);
    if (stars.size() != static_cast<std::size_t>(GRID_SIZE * STARS_PER_UNIT)) return false;

    for (int i = 0; i < GRID_SIZE; ++i)
        if (grid.stars_in_row(i) != STARS_PER_UNIT || grid.stars_in_col(i) != STARS_PER_UNIT)
            return false;
    for (const Region& r : puzzle.regions())
        if (r.star_count(grid) != STARS_PER_UNIT) return false;
    for (std::size_t i = 0; i < stars.size(); ++i)
        for (std::size_t j = i + 1; j < stars.size(); ++j)
            if (stars[i].distance_to(stars[j]) < 2) return false;
    return true;
}

// Solves every puzzle (one per line, 100 chars) runs_per_puzzle times across
// all hardware threads, validates each answer, and prints timing statistics.
// Throws std::invalid_argument on bad input and std::runtime_error if a solve
// produces an invalid grid.
void benchmark_all_puzzles(const std::string& puzzle_input, std::size_t runs_per_puzzle) {
    if (runs_per_puzzle == 0)
        throw std::invalid_argument("runs per puzzle must be greater than zero");

    std::vector<std::string> lines;
    std::istringstream in(puzzle_input);
    std::string line;
    while (std::getline(in, line)) {
        const std::size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        const std::size_t last = line.find_last_not_of(" \t\r\n");
        lines.push_back(line.substr(first, last - first + 1));
    }
    if (lines.empty()) throw std::invalid_argument("input file contains no puzzles");

    std::vector<Puzzle> puzzles;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].size() != static_cast<std::size_t>(GRID_SIZE * GRID_SIZE))
            throw std::invalid_argument("puzzle " + std::to_string(i + 1) +
                                        " must contain exactly 100 cells");
        puzzles.push_back(Puzzle::parse(lines[i]));
    }

    const std::size_t puzzle_count = puzzles.size();
    if (runs_per_puzzle > std::numeric_limits<std::size_t>::max() / puzzle_count)
        throw std::invalid_argument("total run count is too large");
    const std::size_t total_runs = puzzle_count * runs_per_puzzle;

    std::size_t worker_count = std::thread::hardware_concurrency();
    if (worker_count == 0) worker_count = 1;
    worker_count = std::min(worker_count, total_runs);

    std::atomic<std::size_t> next_run(0);
    std::atomic<std::size_t> completed_runs(0);
    std::atomic<std::size_t> finished_workers(0);
    std::atomic<bool> failed(false);
    std::mutex failure_mutex;
    std::string failure_message;
    std::vector<std::vector<double>> worker_timings(worker_count);  // milliseconds

    const auto suite_start = std::chrono::steady_clock::now();

    std::vector<std::thread> workers;
    for (std::size_t w = 0; w < worker_count; ++w) {
        workers.emplace_back([&, w]() {
            std::vector<double>& timings = worker_timings[w];
            while (!failed) {
                const std::size_t run_index = next_run.fetch_add(1);
                if (run_index >= total_runs) break;
                const std::size_t puzzle_index = run_index / runs_per_puzzle;
                const std::size_t puzzle_run = run_index % runs_per_puzzle;
                const Puzzle& puzzle = puzzles[puzzle_index];

                Grid solution;
                const auto start = std::chrono::steady_clock::now();
                const bool solved = solve(puzzle, solution);
                const auto stop = std::chrono::steady_clock::now();
                timings.push_back(
                    std::chrono::duration<double, std::milli>(stop - start).count());

                if (!solved || !validate(solution, puzzle)) {
                    std::lock_guard<std::mutex> lock(failure_mutex);
                    if (!failed) {
                        failure_message = "solver failed for puzzle " +
                                          std::to_string(puzzle_index + 1) + " on run " +
                                          std::to_string(puzzle_run + 1);
                        failed = true;
                    }
                    break;
                }
                ++completed_runs;
            }
            ++finished_workers;
        });
    }

    const int bar_width = 32;
    auto print_progress = [&](std::size_t completed) {
        const int filled = static_cast<int>(completed * bar_width / total_runs);
        const double percentage = completed * 100.0 / total_runs;
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - suite_start).count();
        std::printf("\r\x1b[2K[%s%s] %6.2f%% (%zu/%zu) %.1fs",
                    std::string(filled, '=').c_str(),
                    std::string(bar_width - filled, ' ').c_str(),
                    percentage, completed, total_runs, elapsed);
        std::fflush(stdout);
    };
    while (finished_workers < worker_count) {
        print_progress(completed_runs);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    for (std::thread& t : workers) t.join();
    const double suite_seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - suite_start).count();

    if (failed) {
        std::printf("\n");
        throw std::runtime_error(failure_message);
    }
    print_progress(total_runs);
    std::printf("\n");

    std::vector<double> timings;
    for (const auto& t : worker_timings) timings.insert(timings.end(), t.begin(), t.end());
    std::sort(timings.begin(), timings.end());

    const std::size_t count = timings.size();
    double sum = 0;
    for (double t : timings) sum += t;
    const double average_ms = sum / count;
    const double median_ms = (count % 2 == 0)
        ? (timings[count / 2 - 1] + timings[count / 2]) / 2
        : timings[count / 2];

    std::printf("Benchmarked %zu puzzles x %zu runs (%zu solves) across %zu workers\n",
                puzzle_count, runs_per_puzzle, count, worker_count);
    std::printf("Per-solve runtime across all puzzles:\n");
    std::printf("  min:    %.3f ms\n", timings.front());
    std::printf("  avg:    %.3f ms\n", average_ms);
    std::printf("  median: %.3f ms\n", median_ms);
    std::printf("  max:    %.3f ms\n", timings.back());
    std::printf("Total suite runtime: %.2f s\n", suite_seconds);
}

int main(int argc, char* argv[]) {
    // Usage: A10 <runs-per-puzzle> <input-file.txt>   (benchmark every puzzle in the file)
    //        A10                                     (solve one built-in puzzle and print it)
    if (argc == 3) {
        try {
            const long runs = std::stol(argv[1]);
            if (runs < 0) throw std::invalid_argument("runs per puzzle must not be negative");
            std::ifstream file(argv[2]);
            if (!file) throw std::runtime_error(std::string("cannot open ") + argv[2]);
            std::stringstream buffer;
            buffer << file.rdbuf();
            benchmark_all_puzzles(buffer.str(), static_cast<std::size_t>(runs));
        } catch (const std::exception& e) {
            std::cerr << "error: " << e.what() << '\n';
            return 1;
        }
        return 0;
    }
    if (argc != 1) {
        std::cerr << "usage: " << argv[0] << " <runs-per-puzzle> <input-file.txt>\n";
        return 1;
    }

    // std::string puzzle = "AAABBBBCCDAAABCCBCCDAAABCCCCCDAAAACCEEDDFFEEEEEEDDFFFFEGGGGDFFHFFGGGGDIIHHGGGGGDIJJHHHHGGDIJJJJHGGGG";
    // Puzzle p = Puzzle::parse(puzzle);
    // Grid solution;
    // if (solve(p, solution)) {
    //     std::cout << solution;
    // } else {
    //     std::cout << "no solution\n";
    // }

    return 0;
}
