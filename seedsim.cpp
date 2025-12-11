#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <cstdlib>

class VcRand {
public:
    explicit VcRand(std::uint32_t seed = 0) : seed_(seed) {}

    std::uint32_t next() {
        seed_ = seed_ * 0x343fdu + 0x269ec3u;
        return (seed_ >> 16) & 0x7fffu;
    }

private:
    std::uint32_t seed_;
};

std::array<int, 22> makeDoors(std::uint32_t seed = 0) {
    std::array<int, 22> doors;
    doors.fill(-1);

    VcRand rng(seed);

    int c = 0;
    while (c < 22) {
        std::uint32_t a = rng.next();

        int i = static_cast<int>(((a << 16) | (a >> 1)) % 22);

        if (doors[i] == -1) {
            doors[i] = c + 10;
            ++c;
        }
    }

    return doors;
}

float oneTruthRandomFloat(VcRand &rng)
{
    const float INV_2POW31 = 4.6566129e-10f;
    const float MIN_VALUE  = 0.0f;
    const float MAX_VALUE  = 0.99f;

    std::uint32_t rand15 = rng.next(); 

    std::uint32_t mixed = ((rand15 << 11) | rand15) & 0x7FFFFFFFu;

    float val = static_cast<float>(static_cast<int32_t>(mixed)) * INV_2POW31;

    if (val < MIN_VALUE) val = MIN_VALUE;
    if (val > MAX_VALUE) val = MAX_VALUE;

    return val;
}

int chooseRealOneTruthIndex(VcRand &rng, int candidateCount)
{
    if (candidateCount <= 0) return 0;

    float candidateCountF = static_cast<float>(candidateCount);
    float scaled          = oneTruthRandomFloat(rng) * candidateCountF;

    float passesF   = scaled - 0.49f;
    int   passesLeft = static_cast<int>(passesF);

    if (passesLeft < 0)
        passesLeft = 0;

    int idx = 0;
    while (true)
    {
        int prev = passesLeft--;
        if (prev <= 0)
            return idx;

        ++idx;
        if (idx >= candidateCount)
            idx = 0;
    }
}


int main(int argc, char* argv[]) {
    while (true) {
        std::cout << "\nChoose an option:\n";
        std::cout << "1. Simulate doors for a seed\n";
        std::cout << "2. Find seeds for L1/R1\n";
        std::cout << "3. Simulate One Truth index for a seed\n";
        std::cout << "4. Find seeds for a given One Truth index (0-11)\n";
        std::cout << "Enter 1, 2, 3 or 4 (blank to exit): ";

        std::string choice;
        if (!std::getline(std::cin, choice) || choice.empty()) break;

        if (choice == "1") {
            std::cout << "Enter seed (decimal or hex, blank to exit): ";
            std::string line;
            if (!std::getline(std::cin, line) || line.empty()) continue;
            std::uint32_t seed = 0;
            try {
                if (line.find("0x") == 0 || line.find("0X") == 0)
                    seed = static_cast<std::uint32_t>(std::stoul(line, nullptr, 16));
                else
                    seed = static_cast<std::uint32_t>(std::stoul(line));
            } catch (...) {
                std::cout << "Invalid seed.\n";
                continue;
            }
            auto doors = makeDoors(seed);
            for (int i = 0; i < 22; ++i) {
                if (i < 11) {
                    std::cout << "L" << (11 - i) << ":" << doors[i] << ' ';
                } else {
                    if (i == 11) std::cout << '\n';
                    std::cout << "R" << (22 - i) << ":" << doors[i] << ' ';
                }
            }
            std::cout << '\n';
        }

        else if (choice == "2") {
            std::cout << "Enter lowest seed to search from (decimal or hex): ";
            std::string seedStr;
            if (!std::getline(std::cin, seedStr) || seedStr.empty()) continue;
            std::uint32_t lowestSeed = 0;
            try {
                if (seedStr.find("0x") == 0 || seedStr.find("0X") == 0)
                    lowestSeed = static_cast<std::uint32_t>(std::stoul(seedStr, nullptr, 16));
                else
                    lowestSeed = static_cast<std::uint32_t>(std::stoul(seedStr));
            } catch (...) {
                std::cout << "Invalid seed.\n";
                continue;
            }
            std::cout << "Enter number of results to show: ";
            std::string numStr;
            if (!std::getline(std::cin, numStr) || numStr.empty()) continue;
            int maxResults = 10;
            try {
                maxResults = std::stoi(numStr);
                if (maxResults <= 0) maxResults = 10;
            } catch (...) {
                std::cout << "Invalid number, using 10.\n";
                maxResults = 10;
            }
            std::cout << "Searching for seeds... (showing first " << maxResults << " matches)\n";
            int found = 0;
            std::uint32_t seed = lowestSeed;
            while (seed < 0xFFFFFFFFu && found < maxResults) {
                auto doors = makeDoors(seed);
                int L1 = doors[10];
                int R1 = doors[21];
                if ((L1 == 10 && R1 == 14) || (L1 == 14 && R1 == 10)) {
                    std::cout << "Seed: 0x" << std::hex << seed << std::dec
                              << " | L1=" << L1 << " R1=" << R1 << "\n";
                    ++found;
                }
                seed = seed * 0x343fdu + 0x269ec3u;
            }
            if (found == 0) std::cout << "No seeds found in range.\n";
        }

        else if (choice == "3") {
            std::cout << "Enter seed (decimal or hex, blank to exit): ";
            std::string line;
            if (!std::getline(std::cin, line) || line.empty()) continue;
            std::uint32_t seed = 0;
            try {
                if (line.find("0x") == 0 || line.find("0X") == 0)
                    seed = static_cast<std::uint32_t>(std::stoul(line, nullptr, 16));
                else
                    seed = static_cast<std::uint32_t>(std::stoul(line));
            } catch (...) {
                std::cout << "Invalid seed.\n";
                continue;
            }

            int candidateCount = 12;

            VcRand rng(seed);
            int index = chooseRealOneTruthIndex(rng, candidateCount);

            std::cout << "Seed 0x" << std::hex << seed << std::dec
                      << " chooses One Truth index " << index
                      << " (0-based in [0, " << (candidateCount - 1) << "])\n";
        }

        else if (choice == "4") {
            std::cout << "Enter lowest seed to search from (decimal or hex): ";
            std::string seedStr;
            if (!std::getline(std::cin, seedStr) || seedStr.empty()) continue;
            std::uint32_t lowestSeed = 0;
            try {
                if (seedStr.find("0x") == 0 || seedStr.find("0X") == 0)
                    lowestSeed = static_cast<std::uint32_t>(std::stoul(seedStr, nullptr, 16));
                else
                    lowestSeed = static_cast<std::uint32_t>(std::stoul(seedStr));
            } catch (...) {
                std::cout << "Invalid seed.\n";
                continue;
            }
            std::cout << "      6          5      \n";
            std::cout << "  +--------  --------+  \n";
            std::cout << "  |     Entrance     |  \n";
            std::cout << " 7|                  |4 \n";
            std::cout << " 8|     One Truth    |3 \n";
            std::cout << " 9|                  |2 \n";
            std::cout << "10|                  |1 \n";
            std::cout << "  |       Exit       |  \n";
            std::cout << "  +--------  --------+ \n";
            std::cout << "      11         0      \n";
            std::cout << "Enter target One Truth index (0-11): ";
            std::string idxStr;
            if (!std::getline(std::cin, idxStr) || idxStr.empty()) continue;
            int targetIndex = 0;
            try {
                targetIndex = std::stoi(idxStr);
            } catch (...) {
                std::cout << "Invalid index.\n";
                continue;
            }

            int candidateCount = 12;

            if (targetIndex < 0 || targetIndex >= candidateCount) {
                std::cout << "Target index must be in [0, " << (candidateCount - 1) << "].\n";
                continue;
            }

            std::cout << "Enter number of results to show: ";
            std::string numStr;
            if (!std::getline(std::cin, numStr) || numStr.empty()) continue;
            int maxResults = 10;
            try {
                maxResults = std::stoi(numStr);
                if (maxResults <= 0) maxResults = 10;
            } catch (...) {
                std::cout << "Invalid number, using 10.\n";
                maxResults = 10;
            }

            std::cout << "Searching for seeds where One Truth index == "
                      << targetIndex << " (showing first " << maxResults << " matches)\n";

            int found = 0;
            std::uint32_t seed = lowestSeed;
            while (seed < 0xFFFFFFFFu && found < maxResults) {
                VcRand rng(seed);
                int index = chooseRealOneTruthIndex(rng, candidateCount);

                if (index == targetIndex) {
                    std::cout << "Seed: 0x" << std::hex << seed << std::dec
                              << " -> index " << index << "\n";
                    ++found;
                }

                seed = seed * 0x343fdu + 0x269ec3u;
            }

            if (found == 0) std::cout << "No seeds found in range.\n";
        }

        else {
            std::cout << "Invalid choice.\n";
        }
    }

    return 0;
}