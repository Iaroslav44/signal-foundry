#pragma once

#include "OpticsModel.h"

#include <stdexcept>
#include <vector>

namespace cases
{
inline std::vector<optics::Cell> Solution(int chamber)
{
    switch (chamber)
    {
    case 0: return { { 3, 3 }, { 3, 1 } };
    case 1: return { { 2, 1 }, { 6, 1 }, { 6, 4 } };
    case 2: return { { 5, 4 }, { 5, 1 }, { 2, 1 }, { 7, 2 } };
    default: throw std::runtime_error("Missing chamber fixture");
    }
}

inline std::vector<optics::Cell> Mirrors(const optics::Board& board)
{
    std::vector<optics::Cell> mirrors;
    for (int y = 0; y < board.Height(); ++y)
    {
        for (int x = 0; x < board.Width(); ++x)
        {
            const auto tile = board.At({ x, y });
            if (tile == optics::Tile::Slash || tile == optics::Tile::Backslash)
                mirrors.push_back({ x, y });
        }
    }
    return mirrors;
}
}
