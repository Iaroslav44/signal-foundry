#include "OpticsModel.h"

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
    int mirrors = 0;
    for (const char* row : rows)
        for (const char symbol : std::string_view(row))
            if (symbol == '/' || symbol == '\\') ++mirrors;
    return { name, static_cast<int>(std::string_view(rows[0]).size()), static_cast<int>(Height),
             Direction::Right, rows, mirrors };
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

Direction ReflectAtMirror(Direction incoming, Tile mirror)
{
    constexpr Direction SlashTurns[] = { Direction::Right, Direction::Up, Direction::Left, Direction::Down };
    constexpr Direction BackslashTurns[] = { Direction::Left, Direction::Down, Direction::Right, Direction::Up };
    const int index = static_cast<int>(incoming);
    return mirror == Tile::Slash ? SlashTurns[index] : BackslashTurns[index];
}
}

int LevelCount()
{
    return static_cast<int>(sizeof(Levels) / sizeof(Levels[0]));
}

Board::Board(int levelIndex)
{
    Load(levelIndex);
}

void Board::Load(int levelIndex)
{
    const auto& next = Levels[levelIndex >= 0 && levelIndex < LevelCount() ? levelIndex : 0];
    const int area = next.width * next.height;
    const int edges = (next.width - 1) * next.height + next.width * (next.height - 1);
    path.reserve(edges + 1);
    tiles.reserve(area);
    firstHit.reserve(area);
    hits.reserve(next.mirrors);

    level = &next;
    moves = 0;
    tiles.clear();
    firstHit.assign(area, -1);
    hits.clear();
    Cell source{};
    for (int y = 0; y < Height(); ++y)
    {
        for (int x = 0; x < Width(); ++x)
        {
            const Tile tile = static_cast<Tile>(level->rows[y][x]);
            tiles.push_back(tile);
            if (tile == Tile::Emitter) source = { x, y };
        }
    }
    path.clear();
    path.push_back(source);
    TraceFrom(SourceDirection());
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
    const int cut = firstHit[index];
    if (cut < 0) return true;

    const MirrorHit pivot = hits[cut];
    for (std::size_t i = cut + 1; i < hits.size(); ++i) firstHit[hits[i].cellIndex] = -1;
    hits.resize(cut + 1);
    path.resize(pivot.pathOffset + 1);
    TraceFrom(ReflectAtMirror(pivot.incoming, tiles[index]));
    return true;
}

void Board::TraceFrom(Direction heading)
{
    constexpr Cell Steps[] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    ++traceId;
    Cell cell = path.back();
    solved = false;

    for (;;)
    {
        const Cell step = Steps[static_cast<int>(heading)];
        cell = { cell.x + step.x, cell.y + step.y };
        if (!Contains(cell)) return;
        path.push_back(cell);
        const int index = cell.y * Width() + cell.x;
        const Tile tile = tiles[index];
        if (tile == Tile::Empty) continue;
        if (tile == Tile::Slash || tile == Tile::Backslash)
        {
            if (firstHit[index] < 0)
            {
                firstHit[index] = static_cast<int>(hits.size());
                hits.push_back({ index, static_cast<int>(path.size() - 1), heading });
            }
            heading = ReflectAtMirror(heading, tile);
            continue;
        }
        solved = tile == Tile::Receiver;
        return;
    }
}
}
