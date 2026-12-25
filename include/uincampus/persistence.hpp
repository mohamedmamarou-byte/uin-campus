#pragma once

#include "uincampus/administratif.hpp"
#include "uincampus/enseignant.hpp"
#include "uincampus/matricule.hpp"
#include "uincampus/promotion.hpp"
#include "uincampus/semestre.hpp"

#include <filesystem>

namespace uin {

/// Ensemble des données d'une session UIN-Campus.
struct DonneesUIN {
    Semestre semestre;
    Promotion promotion;
    Enseignant responsable;
    Administratif agent;
    Matricule::Generateur generateur;
};

/// Version du format des fichiers écrits par sauvegarder().
inline constexpr int versionFormat = 1;

/// Sauvegarde au format JSON : écriture dans un fichier temporaire, puis remplacement.
/// Garantie : forte vis-à-vis du fichier (l'ancien fichier reste intact en cas d'échec).
/// @throws ErreurFichier si l'écriture échoue
void sauvegarder(const DonneesUIN& donnees, const std::filesystem::path& chemin);

/// Recharge des données sauvegardées ; tous les objets sont reconstruits par leurs
/// constructeurs.
/// @throws FormatInvalide si le fichier est illisible, incohérent ou d'une autre version
[[nodiscard]] DonneesUIN charger(const std::filesystem::path& chemin);

/// Exporte les notes au format CSV pour tableur (BOM UTF-8, « ; », virgule décimale).
/// @throws ErreurFichier si l'écriture échoue
void exporterNotesCsv(const Promotion& promotion, const std::filesystem::path& chemin);

} // namespace uin
