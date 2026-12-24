#include <iostream>
#include "Outbreak.h"

#define NUMBER_OF_INPUTS 4
#define NUMBER_OF_OUTPUTS 3

int main(int argc, char **argv)
{
    if (argc < (NUMBER_OF_INPUTS + NUMBER_OF_OUTPUTS + 1))
    {
        std::cout << "[Main] " << "Usage: " << argv[0]
                  << " config.txt network.txt people.txt commands.txt log.txt current_network.txt current_triage.txt"
                  << std::endl;
        return 1;
    }

    Outbreak outbreak;
    outbreak.loadConfig(argv[1]);
    outbreak.loadNetwork(argv[2]);
    outbreak.loadPeople(argv[3]);
    outbreak.refreshTriage();

    outbreak.runCommandsFile(argv[4], argv[5]);
    outbreak.writeOutputs(argv[6], argv[7]);

    // For debugging:
    // outbreak.getTree('R').display();
    // outbreak.getTriage().display();
    return 0;
}
