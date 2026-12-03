#include "parameters.hpp"

#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace {

const char* const usage =
    "Usage : ./sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]\n"
    "  -i   fichier d'entrée (défaut : in.param_analyse)\n"
    "  -n   nombre de pas\n"
    "  -s   nombre de mailles dans les trois directions\n"
    "  -nx, -ny, -nz   nombre de mailles dans une direction, l'emporte sur -s ;\n"
    "                  sans -s, -nx donné seul vaut pour les trois directions\n"
    "  -h   cette aide\n";

struct Options {
    std::string inputFile = "in.param_analyse";
    std::optional<int> steps, size, nx, ny, nz;
    bool help = false;
};

int parseInt(const std::string& option, const std::string& text) {
    try {
        std::size_t used = 0;
        const int value = std::stoi(text, &used);
        if (used == text.size()) return value;
    } catch (const std::exception&) {
        // message commun ci-dessous
    }
    throw std::runtime_error("option " + option + " : entier attendu, « " + text + " » reçu");
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int a = 1; a < argc; ++a) {
        const std::string name = argv[a];
        if (name == "-h") {
            options.help = true;
            continue;
        }
        const bool known = name == "-i" || name == "-n" || name == "-s" ||
                           name == "-nx" || name == "-ny" || name == "-nz";
        if (!known) throw std::runtime_error("option inconnue « " + name + " » (-h pour l'aide)");
        if (++a == argc) throw std::runtime_error("option " + name + " : valeur manquante");

        const std::string value = argv[a];
        if (name == "-i") options.inputFile = value;
        if (name == "-n") options.steps = parseInt(name, value);
        if (name == "-s") options.size = parseInt(name, value);
        if (name == "-nx") options.nx = parseInt(name, value);
        if (name == "-ny") options.ny = parseInt(name, value);
        if (name == "-nz") options.nz = parseInt(name, value);
    }
    return options;
}

// Lit le fichier ligne par ligne ; ce qui suit les valeurs attendues est ignoré.
class InputFile {
public:
    explicit InputFile(const std::string& name) : name_(name), file_(name) {
        if (!file_) throw std::runtime_error("impossible d'ouvrir le fichier « " + name + " »");
    }

    void skipLine() { nextLine(); }

    template <typename... Values>
    void read(const char* what, Values&... values) {
        std::istringstream line(nextLine());
        if (!(line >> ... >> values))
            throw std::runtime_error(position() + " : valeur manquante ou invalide (" + what + ")");
    }

    void expect(const char* what, const std::string& expected) {
        std::string value;
        read(what, value);
        if (value != expected)
            throw std::runtime_error(position() + " : " + what + " « " + value +
                                     " » non géré (seul « " + expected + " » l'est)");
    }

private:
    std::string position() const { return name_ + ", ligne " + std::to_string(lineNumber_); }

    std::string nextLine() {
        std::string line;
        ++lineNumber_;
        if (!std::getline(file_, line)) throw std::runtime_error(position() + " : ligne illisible ou absente");
        return line;
    }

    std::string name_;
    std::ifstream file_;
    int lineNumber_ = 0;
};

Parameters readInputFile(const std::string& name) {
    InputFile input(name);
    Parameters p;
    input.skipLine();
    input.skipLine();
    input.expect("unités", "lj");
    input.expect("fichier de données", "none");
    input.expect("type de force", "lj");
    input.read("epsilon sigma", p.epsilon, p.sigma);
    input.read("nx ny nz", p.nx, p.ny, p.nz);
    input.read("nombre de pas", p.steps);
    input.read("pas de temps", p.dt);
    input.read("température", p.temperature);
    input.read("densité", p.density);
    input.read("pas entre deux listes de voisins", p.rebuildInterval);
    input.read("rayon de coupure, peau", p.cutoff, p.skin);
    input.read("pas entre deux affichages", p.printInterval);
    return p;
}

void applyOptions(const Options& options, Parameters& p) {
    p.steps = options.steps.value_or(p.steps);
    if (options.size) {
        p.nx = p.ny = p.nz = *options.size;
    } else if (options.nx && !options.ny && !options.nz) {
        p.nx = p.ny = p.nz = *options.nx;
    }
    p.nx = options.nx.value_or(p.nx);
    p.ny = options.ny.value_or(p.ny);
    p.nz = options.nz.value_or(p.nz);
}

void check(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void validate(const Parameters& p) {
    check(p.nx > 0 && p.ny > 0 && p.nz > 0, "nx, ny et nz doivent être strictement positifs");
    check(4.0 * p.nx * p.ny * p.nz < 2147483647.0, "trop d'atomes : 4 nx ny nz doit tenir dans un int");
    check(p.steps >= 0, "le nombre de pas doit être positif ou nul");
    check(p.temperature >= 0, "la température doit être positive ou nulle");
    check(p.density > 0, "la densité doit être strictement positive");
    check(p.rebuildInterval > 0, "le nombre de pas entre deux listes doit être strictement positif");
    check(p.cutoff > 0, "le rayon de coupure doit être strictement positif");
    check(p.skin >= 0, "l'épaisseur de peau doit être positive ou nulle");
    check(p.printInterval >= 0, "le nombre de pas entre deux affichages doit être positif ou nul");
}

}  // namespace

bool readParameters(int argc, char** argv, Parameters& params) {
    const Options options = parseOptions(argc, argv);
    if (options.help) {
        std::fputs(usage, stdout);
        return false;
    }
    params = readInputFile(options.inputFile);
    applyOptions(options, params);
    validate(params);
    return true;
}
