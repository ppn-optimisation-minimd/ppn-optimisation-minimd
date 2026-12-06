#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct CliOptions {
    std::string inputFile = "in.param_analyse";
    bool hasNsteps = false;
    int nsteps = 0;
    bool hasSize = false;
    int size = 0;
    bool hasNx = false;
    bool hasNy = false;
    bool hasNz = false;
    int nx = 0;
    int ny = 0;
    int nz = 0;
};

void printHelp() {
    std::cout
        << "Usage: ./sosieMD [-i fichier] [-n pas] [-s taille] "
           "[-nx N] [-ny N] [-nz N] [-h]\n"
        << "\n"
        << "  -i fichier  fichier d'entree (defaut: in.param_analyse)\n"
        << "  -n pas      nombre de pas (remplace le fichier)\n"
        << "  -s taille   nx = ny = nz = taille\n"
        << "  -nx N       nombre de mailles selon x\n"
        << "  -ny N       nombre de mailles selon y\n"
        << "  -nz N       nombre de mailles selon z\n"
        << "  -h          affiche cette aide\n";
}

int parseInt(const std::string& text, const std::string& option) {
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(text, &pos);
    } catch (const std::exception&) {
        throw std::runtime_error("valeur entière invalide pour " + option +
                                 " : " + text);
    }
    if (pos != text.size()) {
        throw std::runtime_error("valeur entière invalide pour " + option +
                                 " : " + text);
    }
    return value;
}

CliOptions parseCommandLine(int argc, char** argv) {
    CliOptions cli;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h") {
            printHelp();
            std::exit(0);
        }
        if (arg == "-i") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -i sans argument");
            }
            cli.inputFile = argv[++i];
        } else if (arg == "-n") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -n sans argument");
            }
            cli.nsteps = parseInt(argv[++i], "-n");
            cli.hasNsteps = true;
        } else if (arg == "-s") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -s sans argument");
            }
            cli.size = parseInt(argv[++i], "-s");
            cli.hasSize = true;
        } else if (arg == "-nx") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -nx sans argument");
            }
            cli.nx = parseInt(argv[++i], "-nx");
            cli.hasNx = true;
        } else if (arg == "-ny") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -ny sans argument");
            }
            cli.ny = parseInt(argv[++i], "-ny");
            cli.hasNy = true;
        } else if (arg == "-nz") {
            if (i + 1 >= argc) {
                throw std::runtime_error("option -nz sans argument");
            }
            cli.nz = parseInt(argv[++i], "-nz");
            cli.hasNz = true;
        } else {
            throw std::runtime_error("option inconnue : " + arg);
        }
    }
    return cli;
}

bool isBlank(const std::string& line) {
    return line.find_first_not_of(" \t\r\n") == std::string::npos;
}

Params readParams(const std::string& fileName) {
    std::ifstream input(fileName);
    if (!input) {
        throw std::runtime_error("impossible d'ouvrir le fichier d'entree : " +
                                 fileName);
    }

    std::string line;
    // Les deux premières lignes sont ignorées.
    if (!std::getline(input, line) || !std::getline(input, line)) {
        throw std::runtime_error("fichier d'entree trop court : " + fileName);
    }

    std::vector<std::string> lines;
    while (std::getline(input, line)) {
        if (!isBlank(line)) {
            lines.push_back(line);
        }
    }
    if (lines.size() < 12) {
        throw std::runtime_error("fichier d'entree incomplet : " + fileName);
    }

    Params p;
    std::istringstream ss;

    ss.str(lines[0]);
    if (!(ss >> p.units)) {
        throw std::runtime_error("unites manquantes dans " + fileName);
    }

    ss.clear();
    ss.str(lines[1]);
    if (!(ss >> p.dataFile)) {
        throw std::runtime_error("fichier de donnees manquant dans " +
                                 fileName);
    }

    ss.clear();
    ss.str(lines[2]);
    if (!(ss >> p.forceStyle)) {
        throw std::runtime_error("type de force manquant dans " + fileName);
    }

    ss.clear();
    ss.str(lines[3]);
    if (!(ss >> p.epsilon >> p.sigma)) {
        throw std::runtime_error("epsilon/sigma illisibles dans " + fileName);
    }

    ss.clear();
    ss.str(lines[4]);
    if (!(ss >> p.nx >> p.ny >> p.nz)) {
        throw std::runtime_error("nx ny nz illisibles dans " + fileName);
    }

    ss.clear();
    ss.str(lines[5]);
    if (!(ss >> p.nsteps)) {
        throw std::runtime_error("nombre de pas illisible dans " + fileName);
    }

    ss.clear();
    ss.str(lines[6]);
    if (!(ss >> p.dt)) {
        throw std::runtime_error("pas de temps illisible dans " + fileName);
    }

    ss.clear();
    ss.str(lines[7]);
    if (!(ss >> p.temperature)) {
        throw std::runtime_error("temperature illisible dans " + fileName);
    }

    ss.clear();
    ss.str(lines[8]);
    if (!(ss >> p.density)) {
        throw std::runtime_error("densite illisible dans " + fileName);
    }

    ss.clear();
    ss.str(lines[9]);
    if (!(ss >> p.neighborEvery)) {
        throw std::runtime_error("K illisible dans " + fileName);
    }

    ss.clear();
    ss.str(lines[10]);
    if (!(ss >> p.cutoff >> p.skin)) {
        throw std::runtime_error("rayon de coupure / peau illisibles dans " +
                                 fileName);
    }

    ss.clear();
    ss.str(lines[11]);
    if (!(ss >> p.thermoEvery)) {
        throw std::runtime_error("A illisible dans " + fileName);
    }

    return p;
}

void applyOverrides(Params& p, const CliOptions& cli) {
    if (cli.hasNsteps) {
        p.nsteps = cli.nsteps;
    }

    if (cli.hasSize) {
        p.nx = cli.size;
        p.ny = cli.size;
        p.nz = cli.size;
    }

    if (cli.hasNx) {
        p.nx = cli.nx;
    }
    if (cli.hasNy) {
        p.ny = cli.ny;
    }
    if (cli.hasNz) {
        p.nz = cli.nz;
    }

    // Sans -s, une seule dimension fournie impose sa valeur aux deux autres.
    if (!cli.hasSize) {
        const int provided = static_cast<int>(cli.hasNx) +
                             static_cast<int>(cli.hasNy) +
                             static_cast<int>(cli.hasNz);
        if (provided == 1) {
            if (cli.hasNx) {
                p.ny = p.nx;
                p.nz = p.nx;
            } else if (cli.hasNy) {
                p.nx = p.ny;
                p.nz = p.ny;
            } else {
                p.nx = p.nz;
                p.ny = p.nz;
            }
        }
    }
}

void validateParams(const Params& p) {
    if (p.units != "lj") {
        throw std::runtime_error("unites non supportees : " + p.units +
                                 " (seul 'lj' est accepte)");
    }
    if (p.dataFile != "none") {
        throw std::runtime_error("fichier de donnees non supporte : " +
                                 p.dataFile + " (seul 'none' est accepte)");
    }
    if (p.forceStyle != "lj") {
        throw std::runtime_error("type de force non supporte : " +
                                 p.forceStyle + " (seul 'lj' est accepte)");
    }
    if (!(p.epsilon > 0.0) || !(p.sigma > 0.0)) {
        throw std::runtime_error("epsilon et sigma doivent etre positifs");
    }
    if (p.nx <= 0 || p.ny <= 0 || p.nz <= 0) {
        throw std::runtime_error("nx, ny et nz doivent etre positifs");
    }
    if (p.nsteps < 0) {
        throw std::runtime_error("le nombre de pas doit etre positif ou nul");
    }
    if (!(p.dt > 0.0)) {
        throw std::runtime_error("dt doit etre strictement positif");
    }
    if (p.temperature < 0.0) {
        throw std::runtime_error("la temperature doit etre positive ou nulle");
    }
    if (!(p.density > 0.0)) {
        throw std::runtime_error("la densite doit etre strictement positive");
    }
    if (p.neighborEvery <= 0) {
        throw std::runtime_error("K doit etre strictement positif");
    }
    if (!(p.cutoff > 0.0)) {
        throw std::runtime_error("le rayon de coupure doit etre positif");
    }
    if (p.skin < 0.0) {
        throw std::runtime_error("l'epaisseur de peau doit etre positive ou nulle");
    }
    if (p.thermoEvery < 0) {
        throw std::runtime_error("A doit etre positif ou nul");
    }

    const double a = std::cbrt(4.0 / p.density);
    const double minBox = a * static_cast<double>(std::min({p.nx, p.ny, p.nz}));
    if (p.cutoff >= 0.5 * minBox) {
        throw std::runtime_error(
            "boite trop petite : le rayon de coupure doit etre inferieur a "
            "la demi-longueur minimale de la boite");
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const CliOptions cli = parseCommandLine(argc, argv);
        Params p = readParams(cli.inputFile);
        applyOverrides(p, cli);
        validateParams(p);

        System system = initializeSystem(p);
        runSimulation(system);
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << '\n';
        return 1;
    }
    return 0;
}
