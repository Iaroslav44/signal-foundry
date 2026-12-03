#include "OpticsModel.h"

#include <algorithm>
#include <limits>
#include <string_view>

namespace optics
{
namespace
{
constexpr const char* FirstLight[] = {
    ".##...#.",
    ".#.\\...R",
    ".....#..",
    "E..\\...#",
    "..##..#."
};

constexpr const char* Switchyard[] = {
    "..#...\\.#",
    "#.\\.../..",
    "....#....",
    ".#...#...",
    "E./.../.R",
    "..#.#..#."
};

constexpr const char* Crosstalk[] = {
    ".#..#..#.",
    "..\\../..#",
    ".#.....\\R",
    "...#..#..",
    "E....\\...",
    "..\\..../.",
    ".#...\\./#"
};

template<std::size_t Height>
constexpr Level MakeLevel(const char* name, const char* const (&rows)[Height])
{
    return { name, static_cast<int>(std::string_view(rows[0]).size()), static_cast<int>(Height),
             Direction::Right, rows };
}

constexpr Level Levels[] = {
    MakeLevel("First Light", FirstLight),
    MakeLevel("Switchyard", Switchyard),
    MakeLevel("Crosstalk", Crosstalk)
};

constexpr bool ValidateLevels()
{
    for (const auto& chamber : Levels)
    {
        int emitters = 0;
        int receivers = 0;
        for (int y = 0; y < chamber.height; ++y)
        {
            const std::string_view row(chamber.rows[y]);
            if (row.size() != static_cast<std::size_t>(chamber.width)) return false;
            for (const char symbol : row)
            {
                if (std::string_view(".#ER/\\").find(symbol) == std::string_view::npos) return false;
                if (symbol == 'E') ++emitters;
                if (symbol == 'R') ++receivers;
            }
        }
        if (emitters != 1 || receivers != 1) return false;
    }
    return true;
}
static_assert(ValidateLevels(), "Chambers need rectangular tile rows, one emitter and one receiver");

Tile Decode(char symbol)
{
    switch (symbol)
    {
    case 'E': return Tile::Emitter;
    case 'R': return Tile::Receiver;
    case '/': return Tile::Slash;
    case '\\': return Tile::Backslash;
    case '#': return Tile::Wall;
    default: return Tile::Empty;
    }
}

Direction Reflect(Direction incoming, Tile tile)
{
    constexpr Direction SlashTurns[] = { Direction::Right, Direction::Up, Direction::Left, Direction::Down };
    constexpr Direction BackslashTurns[] = { Direction::Left, Direction::Down, Direction::Right, Direction::Up };
    const int index = static_cast<int>(incoming);
    if (tile == Tile::Slash) return SlashTurns[index];
    if (tile == Tile::Backslash) return BackslashTurns[index];
    return incoming;
}
}

int LevelCount()
{
    return static_cast<int>(sizeof(Levels) / sizeof(Levels[0]));
}

Board::Board(int levelIndex)
    : level(&Levels[levelIndex >= 0 && levelIndex < LevelCount() ? levelIndex : 0])
{
    tiles.reserve(Width() * Height());
    for (int y = 0; y < Height(); ++y)
    {
        for (int x = 0; x < Width(); ++x)
        {
            const Tile tile = Decode(level->rows[y][x]);
            tiles.push_back(tile);
            if (tile == Tile::Emitter) source = { x, y };
        }
    }
    // A trace can visit at most four outgoing headings per cell, plus its final hit.
    path.reserve(4 * tiles.size() + 1);
    lastVisit.resize(4 * tiles.size(), 0);
    Trace();
}

bool Board::Contains(Cell cell) const
{
    return cell.x >= 0 && cell.y >= 0 && cell.x < Width() && cell.y < Height();
}

Tile Board::At(Cell cell) const
{
    return Contains(cell) ? tiles[cell.y * Width() + cell.x] : Tile::Wall;
}

bool Board::Rotate(Cell cell)
{
    const Tile tile = At(cell);
    if (tile != Tile::Slash && tile != Tile::Backslash) return false;
    const int index = cell.y * Width() + cell.x;
    tiles[index] = tile == Tile::Slash ? Tile::Backslash : Tile::Slash;
    if (moves < (std::numeric_limits<int>::max)()) ++moves;
    // A mirror outside the current path cannot change any heading on it.
    const auto first = lastVisit.begin() + index * 4;
    if (std::find(first, first + 4, traceId) != first + 4) Trace();
    return true;
}

void Board::Trace()
{
    constexpr Cell Steps[] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    // Stamp only visited headings. A crossing on a different heading is valid.
    if (++traceId == 0)
    {
        std::fill(lastVisit.begin(), lastVisit.end(), 0);
        ++traceId;
    }
    Cell cell = source;
    Direction heading = SourceDirection();
    solved = false;
    path.clear();
    path.push_back(cell);

    for (;;)
    {
        const int index = static_cast<int>(heading);
        auto& last = lastVisit[(cell.y * Width() + cell.x) * 4 + index];
        if (last == traceId) return;
        last = traceId;

        const Cell step = Steps[index];
        cell = { cell.x + step.x, cell.y + step.y };
        if (!Contains(cell)) return;
        path.push_back(cell);
        const Tile tile = tiles[cell.y * Width() + cell.x];
        if (tile == Tile::Receiver)
        {
            solved = true;
            return;
        }
        if (tile == Tile::Wall || tile == Tile::Emitter) return;
        heading = Reflect(heading, tile);
    }
}
}
