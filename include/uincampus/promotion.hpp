#pragma once

#include "uincampus/etudiant.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace uin {

/// Ensemble des étudiants d'une promotion (ex. « B2 Informatique 2026-2027 »).
/// Invariants : nom non vide ; matricules uniques ; effectif <= effectifMax.
class Promotion {
public:
    static constexpr std::size_t effectifMax = 200;

    /// Une ligne du classement. Les ex æquo partagent le même rang (1, 2, 2, 4…).
    struct LigneClassement {
        int rang;
        const Etudiant* etudiant;
    };

    /// @throws std::invalid_argument si le nom est vide
    explicit Promotion(std::string nom);

    [[nodiscard]] const std::string& nom() const { return nom_; }
    [[nodiscard]] std::size_t effectif() const { return etudiants_.size(); }
    [[nodiscard]] const std::vector<Etudiant>& etudiants() const { return etudiants_; }

    /// Inscrit un étudiant (paramètre puits : passer un temporaire ou utiliser std::move).
    /// Garantie : forte.
    /// @throws CapaciteAtteinte si l'effectif maximal est atteint
    /// @throws ConflitDonnees si le matricule est déjà inscrit
    void inscrire(Etudiant etudiant);

    [[nodiscard]] bool estInscrit(std::string_view matricule) const;

    /// Étudiant de ce matricule, ou nullptr.
    /// Le pointeur est invalidé par toute inscription ou tout retrait.
    [[nodiscard]] const Etudiant* chercher(std::string_view matricule) const;

    /// Retire l'étudiant de la promotion et le renvoie.
    /// Garantie : forte.
    /// @throws std::out_of_range si le matricule est inconnu
    [[nodiscard]] Etudiant retirer(std::string_view matricule);

    /// Étudiants ayant des résultats, du meilleur au moins bon.
    /// Deux moyennes égales au centième près donnent le même rang.
    /// Les pointeurs sont invalidés par toute inscription ou tout retrait.
    [[nodiscard]] std::vector<LigneClassement> classement() const;

private:
    std::string nom_;
    std::vector<Etudiant> etudiants_;
};

} // namespace uin
