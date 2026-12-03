// main.cpp — sosieMD : ligne de commande, lecture du fichier d'entrée, lancement.
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "md.h"

namespace {

void usage(std::ostream& os) {
    os << "Usage: sosieMD [-i fichier] [-n pas] [-s taille] [-nx N] [-ny N] [-nz N] [-h]\n"
       << "  -i fichier  fichier d'entrée (défaut : in.param_analyse)\n"
       << "  -n pas      nombre de pas (remplace celui du fichier)\n"
       << "  -s taille   nx = ny = nz = taille\n"
       << "  -nx N       remplace nx seul (sans -s, ny et nz prennent la même valeur)\n"
       << "  -ny N       remplace ny seul\n"
       << "  -nz N       remplace nz seul\n"
       << "  -h          affiche ce message\n";
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

std::vector<std::string> tokens(const std::string& line) {
    std::vector<std::string> out;
    std::istringstream iss(line);
    std::string t;
    while (iss >> t) out.push_back(t);
    return out;
}

double to_double(const std::string& s, const std::string& what) {
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) throw std::invalid_argument(s);
        return v;
    } catch (...) {
        throw std::runtime_error("valeur numérique invalide pour " + what + " : \"" + s + "\"");
    }
}

long long to_int(const std::string& s, const std::string& what) {
    try {
        size_t pos = 0;
        long long v = std::stoll(s, &pos, 10);
        if (pos != s.size()) throw std::invalid_argument(s);
        return v;
    } catch (...) {
        throw std::runtime_error("valeur entière invalide pour " + what + " : \"" + s + "\"");
    }
}

// Lit le fichier d'entrée. Les 2 premières lignes sont ignorées ; les 12 champs
// suivants (dans l'ordre) peuvent être suivis d'un commentaire libre.
Simulation::Params read_params(const std::string& path) {
    std::ifstream f(path);
    if (!f)
        throw std::runtime_error("fichier d'entrée illisible : " + path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(f, line))
        lines.push_back(line);

    std::vector<std::string> fields;
    for (size_t i = 2; i < lines.size() && fields.size() < 12; ++i) {
        const std::string t = trim(lines[i]);
        if (t.empty() || t[0] == '#')
            continue;  // ligne vide ou commentaire : ignorée
        fields.push_back(t);
    }
    if (fields.size() < 12)
        throw std::runtime_error("fichier d'entrée incomplet : " + path);

    Simulation::Params p;
    auto tok = [&](int i) {
        std::vector<std::string> t = tokens(fields[i]);
        if (t.empty())
            throw std::runtime_error("champ vide dans le fichier d'entrée (ligne " +
                                     std::to_string(i + 3) + ")");
        return t;
    };

    auto t = tok(0);
    if (t[0] != "lj")
        throw std::runtime_error("unités non reconnues (\"lj\" attendu) : \"" + t[0] + "\"");
    t = tok(1);
    if (t[0] != "none")
        throw std::runtime_error("fichier de données non reconnu (\"none\" attendu) : \"" + t[0] + "\"");
    t = tok(2);
    if (t[0] != "lj")
        throw std::runtime_error("type de force non reconnu (\"lj\" attendu) : \"" + t[0] + "\"");

    t = tok(3);
    if (t.size() < 2) throw std::runtime_error("champ \"epsilon sigma\" incomplet");
    p.epsilon = to_double(t[0], "epsilon");
    p.sigma = to_double(t[1], "sigma");

    t = tok(4);
    if (t.size() < 3) throw std::runtime_error("champ \"nx ny nz\" incomplet");
    p.nx = static_cast<int>(to_int(t[0], "nx"));
    p.ny = static_cast<int>(to_int(t[1], "ny"));
    p.nz = static_cast<int>(to_int(t[2], "nz"));

    p.nsteps = static_cast<int>(to_int(tok(5)[0], "nsteps"));
    p.dt = to_double(tok(6)[0], "dt");
    p.T0 = to_double(tok(7)[0], "T0");
    p.rho = to_double(tok(8)[0], "rho");
    p.K = static_cast<int>(to_int(tok(9)[0], "K"));

    t = tok(10);
    if (t.size() < 2) throw std::runtime_error("champ \"rc rs\" incomplet");
    p.rc = to_double(t[0], "rc");
    p.rs = to_double(t[1], "rs");

    p.A = static_cast<int>(to_int(tok(11)[0], "A"));
    return p;
}

int parse_value(const char* opt, int argc, char** argv, int& i, long long& out) {
    if (i + 1 >= argc) {
        std::fprintf(stderr, "erreur : l'option %s nécessite une valeur\n", opt);
        return 2;
    }
    ++i;
    try {
        out = to_int(argv[i], opt);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erreur : %s\n", e.what());
        return 2;
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::string input = "in.param_analyse";
    long long nsteps = 0, s_val = 0, nx_val = 0, ny_val = 0, nz_val = 0;
    bool has_n = false, has_s = false, has_nx = false, has_ny = false, has_nz = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            usage(std::cout);
            return 0;
        } else if (arg == "-i") {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "erreur : l'option -i nécessite un nom de fichier\n");
                return 2;
            }
            input = argv[++i];
        } else if (arg == "-n") {
            if (int rc = parse_value("-n", argc, argv, i, nsteps); rc) return rc;
            has_n = true;
        } else if (arg == "-s") {
            if (int rc = parse_value("-s", argc, argv, i, s_val); rc) return rc;
            has_s = true;
        } else if (arg == "-nx") {
            if (int rc = parse_value("-nx", argc, argv, i, nx_val); rc) return rc;
            has_nx = true;
        } else if (arg == "-ny") {
            if (int rc = parse_value("-ny", argc, argv, i, ny_val); rc) return rc;
            has_ny = true;
        } else if (arg == "-nz") {
            if (int rc = parse_value("-nz", argc, argv, i, nz_val); rc) return rc;
            has_nz = true;
        } else {
            std::fprintf(stderr, "erreur : option inconnue : %s\n\n", arg.c_str());
            usage(std::cerr);
            return 2;
        }
    }

    try {
        Simulation::Params p = read_params(input);

        // Application des remplacements de la ligne de commande.
        if (has_n)
            p.nsteps = static_cast<int>(nsteps);
        if (has_s)
            p.nx = p.ny = p.nz = static_cast<int>(s_val);
        if (has_nx)
            p.nx = static_cast<int>(nx_val);
        if (has_ny)
            p.ny = static_cast<int>(ny_val);
        if (has_nz)
            p.nz = static_cast<int>(nz_val);
        if (!has_s && has_nx && !has_ny && !has_nz)
            p.ny = p.nz = static_cast<int>(nx_val);

        Simulation sim = Simulation::make(std::move(p));
        sim.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erreur : %s\n", e.what());
        return 1;
    }
    return 0;
}
