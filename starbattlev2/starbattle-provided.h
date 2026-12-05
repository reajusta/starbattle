#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>

constexpr int GRID_SIZE = 10;
constexpr int STARS_PER_UNIT = 2;


// Coordinates are stored as signed 1-byte values (a Cell is 2 bytes). Signed so that
// neighbours of an edge cell (-1) still fail Grid::in_bounds instead of wrapping around.
class Cell {
public:
    Cell(int x = 0, int y = 0)
        : x_(static_cast<std::int8_t>(x)), y_(static_cast<std::int8_t>(y)) {}

    int x() const { return x_; }
    int y() const { return y_; }

    double distance_to(const Cell& other) const {
        int dx = x_ - other.x_;
        int dy = y_ - other.y_;
        return std::sqrt(dx * dx + dy * dy);
    }

private:
    std::int8_t x_;
    std::int8_t y_;
};
static_assert(sizeof(Cell) == 2, "Cell should occupy 2 bytes");

// One byte per cell, so a Grid copy moves 100 bytes of cells instead of 400.
enum class State : std::uint8_t { Free, Blck, Star };
static_assert(sizeof(State) == 1, "State should occupy 1 byte");

class Grid {
public:
    Grid() {
        for (auto& row : rows_) row.fill(State::Free);
        row_stars_.fill(0);
        col_stars_.fill(0);
    }

    static bool in_bounds(const Cell& c) {
        return c.x() >= 0 && c.x() < GRID_SIZE && c.y() >= 0 && c.y() < GRID_SIZE;
    }

    State get(const Cell& c) const { return rows_[check(c).y()][c.x()]; }
    // Keeps row_stars_ and col_stars_ in sync whenever a cell gains or loses a star.
    void set(const Cell& c, State s) {
        State& cell = rows_[check(c).y()][c.x()];
        if (cell == State::Star) { --row_stars_[c.y()]; --col_stars_[c.x()]; }
        if (s == State::Star)    { ++row_stars_[c.y()]; ++col_stars_[c.x()]; }
        cell = s;
    }

    int stars_in_row(int y) const { return row_stars_.at(y); }
    int stars_in_col(int x) const { return col_stars_.at(x); }

    // Blocks the free cells of row y if it already holds STARS_PER_UNIT stars.
    void block_full_row(int y) {
        if (stars_in_row(y) != STARS_PER_UNIT) return;
        for (int x = 0; x < GRID_SIZE; ++x)
            if (get(Cell(x, y)) == State::Free) set(Cell(x, y), State::Blck);
    }

    // Blocks the free cells of column x if it already holds STARS_PER_UNIT stars.
    void block_full_col(int x) {
        if (stars_in_col(x) != STARS_PER_UNIT) return;
        for (int y = 0; y < GRID_SIZE; ++y)
            if (get(Cell(x, y)) == State::Free) set(Cell(x, y), State::Blck);
    }

    void block_around(const Cell& c) {
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                const Cell temp(c.x() + dx, c.y() + dy);
                if (in_bounds(Cell(c.x() + dx, c.y() + dy))) {
                    set(temp, State::Blck);
                }
            }
        }
    }

    friend std::ostream& operator<<(std::ostream& os, const Grid& g) {
        for (const auto& row : g.rows_) {
            for (State s : row) os << (s == State::Star ? '*' : s == State::Blck ? 'x' : '.');
            os << '\n';
        }
        return os;
    }

private:
    const Cell& check(const Cell& c) const {
        if (!in_bounds(c)) throw std::out_of_range("cell outside grid");
        return c;
    }
    std::array<std::array<State, GRID_SIZE>, GRID_SIZE> rows_;
    std::array<int, GRID_SIZE> row_stars_;  // stars in each row, indexed by y
    std::array<int, GRID_SIZE> col_stars_;  // stars in each column, indexed by x
};

class Region {
public:
    void add(const Cell& c) { cells_.push_back(c); }
    const std::vector<Cell>& cells() const { return cells_; }
    std::size_t size() const { return cells_.size(); }

    int star_count(const Grid& g) const {
        int n = 0;
        for (const Cell& c : cells_) n += (g.get(c) == State::Star);
        return n;
    }

    // Blocks every cell of reg that is not a star.
    static void blck_region(const Region& reg, Grid& g) {
        for (const Cell& c : reg.cells())
            if (g.get(c) != State::Star) g.set(c, State::Blck);
    }

private:
    std::vector<Cell> cells_;
};

class Puzzle {
public:
    static Puzzle parse(const std::string& s) {
        Puzzle p;
        p.regions_.resize(GRID_SIZE);
        for (std::size_t n = 0; n < s.size(); ++n) {
            const char ch = s[n];
            if (ch >= 'A' && ch <= 'J')
                p.regions_[ch - 'A'].add(Cell(n % GRID_SIZE, n / GRID_SIZE));
        }
        return p;
    }

    const std::deque<Region>& regions() const { return regions_; }

private:
    std::deque<Region> regions_;
};