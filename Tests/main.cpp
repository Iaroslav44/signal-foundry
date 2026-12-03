#include "OpticsModel.h"

#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

void RunChecks();
void RunBenchmark();
void WriteReplay(std::ostream& out, int chamber);

int main(int argc, char** argv)
{
    try
    {
        if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == "--test"))
        {
            RunChecks();
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--benchmark")
        {
            RunBenchmark();
            return 0;
        }
        if (argc == 3 && std::string_view(argv[1]) == "--replay")
        {
            const std::string_view argument(argv[2]);
            int chamber = 0;
            const auto parsed = std::from_chars(argument.data(), argument.data() + argument.size(), chamber);
            if (parsed.ec != std::errc{} || parsed.ptr != argument.data() + argument.size()
                || chamber < 1 || chamber > optics::LevelCount())
                throw std::runtime_error("Expected a chamber number from 1 to 3");
            WriteReplay(std::cout, chamber - 1);
            if (!std::cout.flush()) throw std::runtime_error("Could not write replay to standard output");
            return 0;
        }
        std::cerr << "Usage: optics_lab [--test | --benchmark | --replay 1|2|3]\n";
        return 2;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
