#include "bloom_filter.hpp"

#include <iostream>
#include <memory>
#include <string>

void printHelp() {
    std::cout
        << "\nCommands:\n"
        << "  add <value>       Insert a value\n"
        << "  check <value>     Check whether a value may exist\n"
        << "  stats             Display filter statistics\n"
        << "  save <filename>   Save filter to a file\n"
        << "  load <filename>   Load filter from a file\n"
        << "  help              Show commands\n"
        << "  quit              Exit\n\n";
}

int main() {
    std::size_t expected_items;
    double false_positive_rate;

    std::cout << "=================================\n";
    std::cout << "       FASTSET BLOOM FILTER\n";
    std::cout << "=================================\n";

    std::cout << "Expected number of items: ";
    if (!(std::cin >> expected_items)) {
        std::cerr << "Invalid item count.\n";
        return 1;
    }

    std::cout << "Desired false-positive rate (e.g. 0.01): ";
    if (!(std::cin >> false_positive_rate)) {
        std::cerr << "Invalid false-positive rate.\n";
        return 1;
    }

    std::cin.ignore();

    std::unique_ptr<BloomFilter> filter;

    try {
        filter = std::make_unique<BloomFilter>(
            expected_items,
            false_positive_rate
        );
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    std::cout << "\nFilter initialized successfully.\n";
    std::cout << "Bits: " << filter->bitCount() << '\n';
    std::cout << "Hash functions: " << filter->hashCount() << '\n';

    printHelp();

    std::string line;

    while (true) {
        std::cout << "FastSet> ";

        if (!std::getline(std::cin, line)) {
            break;
        }

        const std::size_t separator = line.find(' ');

        const std::string command =
            line.substr(0, separator);

        std::string argument;

        if (separator != std::string::npos) {
            argument = line.substr(separator + 1);
        }

        if (command == "add") {
            if (argument.empty()) {
                std::cout << "Usage: add <value>\n";
                continue;
            }

            filter->add(argument);
            std::cout << "Inserted: " << argument << '\n';
        }

        else if (command == "check") {
            if (argument.empty()) {
                std::cout << "Usage: check <value>\n";
                continue;
            }

            if (filter->possiblyContains(argument)) {
                std::cout
                    << "POSSIBLY PRESENT (could be a false positive)\n";
            } else {
                std::cout << "DEFINITELY NOT PRESENT\n";
            }
        }

        else if (command == "stats") {
            std::cout << "\n--- FastSet Statistics ---\n";
            std::cout << "Total bits: "
                      << filter->bitCount() << '\n';

            std::cout << "Memory: "
                      << filter->bitCount() / 8.0
                      << " bytes\n";

            std::cout << "Hash functions: "
                      << filter->hashCount() << '\n';

            std::cout << "Insertion operations: "
                      << filter->insertedCount() << '\n';

            std::cout << "Set bits: "
                      << filter->setBitCount() << '\n';

            std::cout << "Bit occupancy: "
                      << filter->occupancy() * 100.0
                      << "%\n";

            std::cout << "Estimated false-positive rate: "
                      << filter->estimatedFalsePositiveRate() * 100.0
                      << "%\n\n";
        }

        else if (command == "save") {
            if (argument.empty()) {
                std::cout << "Usage: save <filename>\n";
                continue;
            }

            if (filter->save(argument)) {
                std::cout << "Filter saved to " << argument << '\n';
            } else {
                std::cout << "Could not save filter.\n";
            }
        }

        else if (command == "load") {
            if (argument.empty()) {
                std::cout << "Usage: load <filename>\n";
                continue;
            }

            if (filter->load(argument)) {
                std::cout << "Filter loaded from " << argument << '\n';
            } else {
                std::cout << "Could not load filter.\n";
            }
        }

        else if (command == "help") {
            printHelp();
        }

        else if (command == "quit" || command == "exit") {
            std::cout << "Exiting FastSet.\n";
            break;
        }

        else if (command.empty()) {
            continue;
        }

        else {
            std::cout << "Unknown command. Type 'help'.\n";
        }
    }

    return 0;
}