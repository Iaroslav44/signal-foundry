#include "ChamberCases.h"

#include <iomanip>
#include <ostream>
#include <string>

namespace
{
char Symbol(optics::Tile tile)
{
    using optics::Tile;
    switch (tile)
    {
    case Tile::Empty: return '.';
    case Tile::Wall: return '#';
    case Tile::Emitter: return 'E';
    case Tile::Receiver: return 'R';
    case Tile::Slash: return '/';
    case Tile::Backslash: return '\\';
    }
    throw std::runtime_error("Unknown tile");
}

void WriteCell(std::ostream& out, optics::Cell cell)
{
    out << '[' << cell.x << ',' << cell.y << ']';
}

void WriteFrame(std::ostream& out, const optics::Board& board, const optics::Cell* rotated)
{
    out << "{\"rows\":[";
    for (int y = 0; y < board.Height(); ++y)
    {
        std::string row;
        for (int x = 0; x < board.Width(); ++x) row += Symbol(board.At({ x, y }));
        if (y != 0) out << ',';
        out << std::quoted(row);
    }
    out << "],\"path\":[";
    for (std::size_t i = 0; i < board.Path().size(); ++i)
    {
        if (i != 0) out << ',';
        WriteCell(out, board.Path()[i]);
    }
    out << "],\"rotated\":";
    if (rotated) WriteCell(out, *rotated);
    else out << "null";
    out << ",\"solved\":" << std::boolalpha << board.IsSolved() << ",\"moves\":" << board.Moves() << '}';
}
}

void WriteReplay(std::ostream& out, int chamber)
{
    optics::Board board(chamber);
    constexpr const char* Directions[] = { "up", "right", "down", "left" };
    out << "{\"level\":" << chamber + 1 << ",\"name\":" << std::quoted(board.Name())
        << ",\"width\":" << board.Width() << ",\"height\":" << board.Height()
        << ",\"direction\":" << std::quoted(Directions[static_cast<int>(board.SourceDirection())])
        << ",\"frames\":[";
    WriteFrame(out, board, nullptr);
    for (const auto cell : cases::Solution(chamber))
    {
        if (!board.Rotate(cell)) throw std::runtime_error("Replay attempted to rotate a fixed tile");
        out << ',';
        WriteFrame(out, board, &cell);
    }
    if (!board.IsSolved()) throw std::runtime_error("Replay failed to reach the receiver");
    out << "]}\n";
}
