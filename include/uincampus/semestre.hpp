#pragma once

#include "uincampus/ue.hpp"

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace uin {

/// Programme d'un semestre (ex. « B2 Informatique — S3 »).
/// Invariants : libellé non vide ; codes d'UE uniques.
class Semestre {
public:
    /// @throws std::invalid_argument si le libellé est vide
    explicit Semestre(std::string libelle);

    [[nodiscard]] const std::string& libelle() const { return libelle_; }

    /// Ajoute une UE au programme et renvoie l'UE partagée.
    /// Garantie : forte.
    /// @throws ConflitDonnees si une UE de même code existe déjà
    std::shared_ptr<const UE> ajouterUE(UE ue);

    /// UE de ce code, ou nullptr.
    [[nodiscard]] std::shared_ptr<const UE> chercher(std::string_view code) const;

    [[nodiscard]] std::span<const std::shared_ptr<const UE>> ues() const { return ues_; }
    [[nodiscard]] int totalCredits() const;

private:
    std::string libelle_;
    std::vector<std::shared_ptr<const UE>> ues_;
};

} // namespace uin
