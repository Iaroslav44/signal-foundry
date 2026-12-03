#include "ChamberCases.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <tuple>

using optics::Board;
using optics::Cell;
using optics::Tile;

namespace
{
void Require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

// Independent oracle: reflect a direction vector geometrically. The shipping
// tracer instead uses direction tables, preallocated storage and visit stamps.
std::vector<Cell> ReferenceTrace(const Board& board)
{
    Cell source{};
    int sources = 0;
    int receivers = 0;
    for (int y = 0; y < board.Height(); ++y)
    {
        for (int x = 0; x < board.Width(); ++x)
        {
            if (board.At({ x, y }) == Tile::Emitter)
            {
                source = { x, y };
                ++sources;
            }
            if (board.At({ x, y }) == Tile::Receiver) ++receivers;
        }
    }
    Require(sources == 1 && receivers == 1, "Each chamber needs one emitter and one receiver");
    constexpr Cell Headings[] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    auto ray = Headings[static_cast<int>(board.SourceDirection())];
    std::vector<Cell> path{ source };
    std::set<std::tuple<int, int, int, int>> departed;
    Cell here = source;
    while (departed.emplace(here.x, here.y, ray.x, ray.y).second)
    {
        here = { here.x + ray.x, here.y + ray.y };
        if (here.x < 0 || here.y < 0 || here.x >= board.Width() || here.y >= board.Height()) break;
        path.push_back(here);
        const Tile tile = board.At(here);
        if (tile == Tile::Wall || tile == Tile::Receiver || tile == Tile::Emitter) break;
        if (tile == Tile::Slash) ray = { -ray.y, -ray.x };
        if (tile == Tile::Backslash) ray = { ray.y, ray.x };
    }
    return path;
}

unsigned CountBits(unsigned value)
{
    unsigned bits = 0;
    while (value != 0)
    {
        value &= value - 1;
        ++bits;
    }
    return bits;
}

void CheckInputs(int chamber)
{
    Board board(chamber);
    const auto initial = board.Path();
    Require(!board.IsSolved(), "A chamber starts unsolved");
    const Cell outside[] = { { -1, 0 }, { 0, -1 }, { board.Width(), 0 }, { 0, board.Height() } };
    for (const auto cell : outside)
        Require(board.At(cell) == Tile::Wall && !board.Rotate(cell), "Out-of-bounds edit");
    for (int y = 0; y < board.Height(); ++y)
    {
        for (int x = 0; x < board.Width(); ++x)
        {
            const auto tile = board.At({ x, y });
            if (tile != Tile::Slash && tile != Tile::Backslash)
                Require(!board.Rotate({ x, y }), "Fixed tile accepted rotation");
        }
    }
    Require(board.Moves() == 0 && board.Path() == initial, "Rejected inputs changed the board");
    const auto solution = cases::Solution(chamber);
    for (const auto cell : solution)
    {
        Require(!board.IsSolved(), "Solution contains a redundant trailing turn");
        Require(board.Rotate(cell), "Solution contains a fixed tile");
    }
    Require(board.IsSolved(), "Recorded solution failed");
    if (chamber == 2)
        Require(std::count(board.Path().begin(), board.Path().end(), Cell{ 2, 4 }) == 2,
                "Crosstalk must cross an earlier segment");
    for (auto it = solution.rbegin(); it != solution.rend(); ++it) board.Rotate(*it);
    Require(board.Path() == initial && !board.IsSolved(), "Undoing every turn changed the route");
    Require(board.Moves() == static_cast<int>(2 * solution.size()), "Turn count mismatch");
}

void CheckAllOrientations(int chamber)
{
    Board board(chamber);
    const auto mirrors = cases::Mirrors(board);
    Require(mirrors.size() < 20, "Exhaustive test budget exceeded");
    const unsigned states = 1u << static_cast<unsigned>(mirrors.size());
    unsigned previous = 0;
    unsigned best = std::numeric_limits<unsigned>::max();
    const auto* pathStorage = board.Path().data();
    for (unsigned i = 0; i < states; ++i)
    {
        // Successive Gray-code states differ in one orientation. Exercising
        // incremental updates also tests the fast path for off-beam mirrors.
        const unsigned gray = i ^ (i >> 1);
        if (i != 0)
        {
            const unsigned bit = gray ^ previous;
            const auto index = CountBits(bit - 1);
            const Cell mirror = mirrors[index];
            const auto& path = board.Path();
            const bool onPath = std::find(path.begin(), path.end(), mirror) != path.end();
            const auto revision = board.TraceRevision();
            Require(board.Rotate(mirror), "Gray-code transition failed");
            Require((board.TraceRevision() != revision) == onPath, "Incorrect route invalidation");
        }
        previous = gray;
        const auto expected = ReferenceTrace(board);
        Require(board.Path() == expected, "Reference trace mismatch in " + std::string(board.Name()));
        Require(board.Path().data() == pathStorage, "Path storage reallocated during tracing");
        const bool solved = board.At(expected.back()) == Tile::Receiver;
        Require(solved == board.IsSolved(), "Receiver state mismatch");
        if (solved) best = std::min(best, CountBits(gray));
    }
    Require(best == cases::Solution(chamber).size(), "Recorded solution is not shortest");
    std::cout << board.Name() << " | " << states << " configurations | optimum " << best << " turns\n";
}
}

void RunChecks()
{
    Require(optics::LevelCount() == 3, "Add fixtures for the new chamber count");
    const Board first;
    Require(Board(-1).Path() == first.Path() && Board(optics::LevelCount()).Path() == first.Path(),
            "Invalid chamber does not fall back to the first");
    for (int chamber = 0; chamber < optics::LevelCount(); ++chamber)
    {
        CheckInputs(chamber);
        CheckAllOrientations(chamber);
    }
}
