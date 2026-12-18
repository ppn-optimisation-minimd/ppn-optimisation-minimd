import matplotlib.pyplot as plt


def generer_graphique(
    nom_programme, versions, valeurs, critere="Temps d'exécution", unite="s", couleur="blue"
):
    plt.figure(figsize=(8, 4.5))
    plt.plot(versions, valeurs, marker="o", linewidth=2, color=couleur)
    plt.ylim(0, 100)

    plt.title(f"{critere} — {nom_programme}")
    plt.xlabel("Version")
    plt.ylabel(f"{critere} ({unite})")
    plt.grid(True, linestyle="--", alpha=0.5)
    plt.tight_layout()

    nom_fichier = (
        f"{nom_programme}_{critere}.png"
        .lower()
        .replace(" ", "_")
        .replace("'", "_")
    )
    plt.savefig(nom_fichier, dpi=150)
    plt.close()
    print(f"Image générée : {nom_fichier}")


if __name__ == "__main__":
    benchmarks = {
        "MiniMD": {
            "critere": "Temps d'exécution",
            "unite": "s",
            "versions": ["baseline", "opti 1", "opti 2", "opti 3", "opti 4", "opti 5", "opti 6"],
            "valeurs": [49.65, 48.28, 47.77, 45.58, 57.25, 45.55, 45.54],
            "couleur": "blue",
        },
        "MiniMD": {
            "critere": "Efficacité des accès aux tableaux",
            "unite": "%",
            "versions": ["baseline", "opti 1", "opti 2", "opti 3", "opti 4", "opti 5", "opti 6"],
            "valeurs": [23.2, 29.1, 27.2, 65.5, 45.1, 65.4, 37.3],
            "couleur": "red",
        },
        # "MiniMD": {
        #     "critere": "Compléxité du flot",
        #     "unite": "",
        #     "versions": ["baseline", "opti 1", "opti 2", "opti 3", "opti 4", "opti 5", "opti 6"],
        #     "valeurs": [1.20, 1.21, 1.02, 1.65, 1.18, 1.66, 1.65],
        #     "couleur": "green",
        # }
    }

    for programme, donnees in benchmarks.items():
        generer_graphique(
            programme,
            donnees["versions"],
            donnees["valeurs"],
            donnees["critere"],
            donnees["unite"],
            donnees["couleur"]
        )