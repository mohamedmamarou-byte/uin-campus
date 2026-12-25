#pragma once

#include "uincampus/evaluation.hpp"
#include "uincampus/note.hpp"

#include <memory>
#include <span>
#include <string>

namespace uin {

/// Unité d'enseignement.
/// Invariants : code et intitulé non vides ; credits() > 0 ; coefficient() > 0 ;
///              un mode d'évaluation est toujours présent.
/// Objet valeur immuable ; son mode d'évaluation, lui aussi immuable, est partagé entre les
/// copies.
class UE {
public:
    /// @param evaluation mode d'évaluation ; s'il est nul, l'UE est évaluée par un examen seul
    /// @throws std::invalid_argument si un invariant n'est pas respecté
    UE(std::string code, std::string intitule, int credits, double coefficient,
       std::shared_ptr<const ModeEvaluation> evaluation = nullptr);

    /// UE évaluée par un examen seul, de coefficient égal au nombre de crédits.
    UE(std::string code, std::string intitule, int credits);

    [[nodiscard]] const std::string& code() const { return code_; }
    [[nodiscard]] const std::string& intitule() const { return intitule_; }
    [[nodiscard]] int credits() const { return credits_; }
    [[nodiscard]] double coefficient() const { return coefficient_; }
    [[nodiscard]] const ModeEvaluation& evaluation() const { return *evaluation_; }

    /// Note finale de l'UE à partir des notes de ses épreuves (délègue au mode d'évaluation).
    /// @throws std::invalid_argument si le nombre de notes ne correspond pas au mode
    [[nodiscard]] Note noteFinale(std::span<const Note> epreuves) const
    {
        return evaluation_->noteFinale(epreuves);
    }

private:
    std::string code_;
    std::string intitule_;
    int credits_;
    double coefficient_;
    std::shared_ptr<const ModeEvaluation> evaluation_;
};

} // namespace uin
