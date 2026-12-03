#pragma once

#include <cstdint>
#include <vector>

namespace optics
{
enum class Tile : char { Empty = '.', Wall = '#', Emitter = 'E', Receiver = 'R', Slash = '/', Backslash = '\\' };
enum class Direction : std::uint8_t { Up, Right, Down, Left };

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
    int mirrors;
};

int LevelCount();

class Board
{
public:
    explicit Board(int levelIndex = 0);
    Board(Board&&) noexcept = default;
    Board& operator=(Board&&) noexcept = default;
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    void Load(int levelIndex);
    int Width() const { return level->width; }
    int Height() const { return level->height; }
    const char* Name() const { return level->name; }
    Direction SourceDirection() const { return level->sourceDirection; }
    int Moves() const { return moves; }
    bool IsSolved() const { return solved; }
    std::uint32_t TraceRevision() const { return traceId; }
    const std::vector<Cell>& Path() const { return path; }

    Tile At(Cell cell) const;
    bool Rotate(Cell cell);

private:
    bool Contains(Cell cell) const;
    void TraceFrom(Direction heading);

    struct MirrorHit
    {
        int cellIndex;
        int pathOffset;
        Direction incoming;
    };

    const Level* level;
    std::vector<Tile> tiles;
    std::vector<Cell> path;
    std::vector<int> firstHit;
    std::vector<MirrorHit> hits;
    std::uint32_t traceId = 0;
    int moves = 0;
    bool solved = false;
};
}
