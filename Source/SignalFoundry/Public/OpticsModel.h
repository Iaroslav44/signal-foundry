#pragma once

#include <cstdint>
#include <vector>

namespace optics
{
enum class Tile { Empty, Wall, Emitter, Receiver, Slash, Backslash };
enum class Direction { Up, Right, Down, Left };

struct Cell
{
    int x;
    int y;
};

constexpr bool operator==(Cell a, Cell b) { return a.x == b.x && a.y == b.y; }
constexpr bool operator!=(Cell a, Cell b) { return !(a == b); }

struct Level
{
    const char* name;
    int width;
    int height;
    Direction sourceDirection;
    const char* const* rows;
};

int LevelCount();

// Logical coordinates start at the upper-left corner. No engine or rendering state.
class Board
{
public:
    // An out-of-range index opens the first chamber.
    explicit Board(int levelIndex = 0);
    Board(Board&&) noexcept = default;
    Board& operator=(Board&&) noexcept = default;
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    int Width() const { return level->width; }
    int Height() const { return level->height; }
    const char* Name() const { return level->name; }
    Direction SourceDirection() const { return level->sourceDirection; }
    int Moves() const { return moves; }
    bool IsSolved() const { return solved; }
    // Within one chamber, an off-path edit keeps the current route revision.
    std::uint32_t TraceRevision() const { return traceId; }
    // Includes the source and the last reached cell, even when that cell is a wall.
    const std::vector<Cell>& Path() const { return path; }

    // Outside cells are solid. Rotate returns true only when it changes a mirror.
    Tile At(Cell cell) const;
    bool Rotate(Cell cell);

private:
    bool Contains(Cell cell) const;
    void Trace();

    const Level* level;
    Cell source{};
    std::vector<Tile> tiles;
    std::vector<Cell> path;
    std::vector<std::uint32_t> lastVisit;
    std::uint32_t traceId = 0;
    int moves = 0;
    bool solved = false;
};
}
