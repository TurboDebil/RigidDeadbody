#include <iostream>
#include "CCD.h"
#include "Multirate.h"

int main() {
    int choice = 0;

    std::cout << "Chose mode:" << std::endl;
    std::cout << "1 - Discrete (60 Hz) vs CCD (60 Hz)" << std::endl;
    std::cout << "2 - Multi-rate simulation (60 Hz vs 240 Hz)" << std::endl;
    std::cin >> choice;

    switch (choice) {
    case 1:
        runSim();
        break;
    case 2:
        runMultirate();
        break;
    default:
        std::cout << "incorrect input";
        break;
    }

    return 0;
}
