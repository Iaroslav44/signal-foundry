#include "ChamberCases.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>

namespace
{
constexpr unsigned MaxMirrors = 20;
constexpr unsigned Rotations = 1u << MaxMirrors;

std::vector<optics::Cell> TurnCycle(const optics::Board& board)
{
    const auto mirrors = cases::Mirrors(board);
    if (mirrors.empty() || mirrors.size() > MaxMirrors)
        throw std::runtime_error("The benchmark needs between 1 and 20 mirrors per chamber");
    const unsigned states = 1u << static_cast<unsigned>(mirrors.size());
    std::vector<optics::Cell> turns;
    turns.reserve(states);
    for (unsigned i = 0; i < states; ++i)
    {
        const unsigned next = (i + 1) % states;
        const unsigned flipped = (i ^ (i >> 1)) ^ (next ^ (next >> 1));
        unsigned index = 0;
        while ((1u << index) != flipped) ++index;
        turns.push_back(mirrors[index]);
    }
    return turns;
}
}

void RunBenchmark()
{
    using Clock = std::chrono::steady_clock;
    std::cout << "Model only | " << Rotations << " rotations per sample | 9 measured samples\n";
    for (int chamber = 0; chamber < optics::LevelCount(); ++chamber)
    {
        optics::Board board(chamber);
        const auto cycle = TurnCycle(board);
        const auto cyclesPerSample = Rotations / cycle.size();
        std::array<double, 9> samples{};
        std::uint64_t checksum = 0;
        const auto runBatch = [&]()
        {
            for (std::size_t pass = 0; pass < cyclesPerSample; ++pass)
            {
                for (const auto cell : cycle)
                {
                    board.Rotate(cell);
                    checksum += board.Path().size();
                }
            }
        };
        runBatch();
        for (double& sample : samples)
        {
            const auto start = Clock::now();
            runBatch();
            sample = std::chrono::duration<double, std::nano>(Clock::now() - start).count() / Rotations;
        }
        std::sort(samples.begin(), samples.end());
        std::cout << board.Name() << " | " << std::fixed << std::setprecision(1)
                  << samples[samples.size() / 2] << " ns/rotation (median) | checksum " << checksum << '\n';
    }
}
