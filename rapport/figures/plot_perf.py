from pathlib import Path
import matplotlib.pyplot as plt


def generer_graphique_performance(
    nom_programme: str,
    versions: list[str],
    temps_execution: list[float],
    dossier_sortie: str = ".",
    unite: str = "s",
    afficher_valeurs: bool = True,
) -> Path:
    """Génère un graphique PNG de l'évolution du temps d'exécution par version."""
    if len(versions) != len(temps_execution):
        raise ValueError(
            "Les listes 'versions' et 'temps_execution' doivent avoir la même longueur."
        )
    if not versions:
        raise ValueError("Les données ne peuvent pas être vides.")

    dossier = Path(dossier_sortie)
    dossier.mkdir(parents=True, exist_ok=True)

    fig, ax = plt.subplots(figsize=(9, 5))

    # Indices entiers pour préserver l'ordre exact des versions (évite le tri alphabétique)
    indices = list(range(len(versions)))
    ax.plot(
        indices,
        temps_execution,
        marker="o",
        linewidth=2,
        markersize=7,
        color="#1f77b4",
        label=f"Temps d'exécution ({unite})",
    )
    ax.fill_between(indices, temps_execution, alpha=0.12, color="#1f77b4")

    # Affichage des valeurs numériques au-dessus de chaque point
    if afficher_valeurs:
        for x, y in zip(indices, temps_execution):
            ax.annotate(
                f"{y:.2f} {unite}",
                xy=(x, y),
                xytext=(0, 8),
                textcoords="offset points",
                ha="center",
                fontsize=9,
                color="#222222",
            )

    y_max = max(temps_execution)
    ax.set_xticks(indices)
    ax.set_xticklabels(versions, rotation=25, ha="right")
    ax.set_ylim(bottom=0, top=y_max * 1.18 if y_max > 0 else 1.0)

    ax.set_title(
        f"Évolution du temps d'exécution — {nom_programme}",
        fontsize=13,
        fontweight="bold",
        pad=14,
    )
    ax.set_xlabel("Version", fontsize=11)
    ax.set_ylabel(f"Temps d'exécution ({unite})", fontsize=11)
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.legend(loc="upper right")

    fig.tight_layout()

    nom_fichier = "".join(
        c if c.isalnum() or c in ("-", "_") else "_" for c in nom_programme.lower()
    ).strip("_")
    chemin_png = dossier / f"{nom_fichier}_perf.png"
    fig.savefig(chemin_png, format="png", dpi=150, bbox_inches="tight")
    plt.close(fig)  # Libère la mémoire entre chaque image

    return chemin_png


if __name__ == "__main__":
    # Données d'exemple (remplacez-les par vos propres mesures)
    benchmarks = {
        "MonProgramme": {
            "unite": "s",
            "versions": ["v1.0.0", "v1.1.0", "v1.2.0", "v1.5.0", "v1.10.0", "v2.0.0"],
            "temps": [12.4, 10.8, 9.5, 11.2, 6.3, 4.1],
        },
        "ParseurCSV": {
            "unite": "ms",
            "versions": ["0.1", "0.2", "0.3", "1.0", "1.1"],
            "temps": [840.0, 620.5, 410.0, 295.2, 240.8],
        },
    }

    for programme, donnees in benchmarks.items():
        fichier = generer_graphique_performance(
            nom_programme=programme,
            versions=donnees["versions"],
            temps_execution=donnees["temps"],
            unite=donnees["unite"],
        )
        print(f"Image générée : {fichier}")