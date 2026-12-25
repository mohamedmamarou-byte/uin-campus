#pragma once

#include "uincampus/personne.hpp"

#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace uin {

/// Grades des enseignants-chercheurs (nomenclature CAMES).
enum class Grade { Assistant, MaitreAssistant, MaitreDeConferences, Professeur };

[[nodiscard]] std::string_view libelle(Grade grade);

/// Titre d'usage dans UIN-Campus : « Pr », « Dr » ou aucun.
[[nodiscard]] std::string_view titre(Grade grade);

/// Enseignant de l'université.
/// Invariants : ceux de Personne ; spécialité non vide ; UE assurées sans doublon.
class Enseignant : public Personne {
public:
    /// @throws std::invalid_argument si l'état civil ou la spécialité est invalide
    Enseignant(EtatCivil etatCivil, Grade grade, std::string specialite);

    [[nodiscard]] Grade grade() const { return grade_; }
    [[nodiscard]] const std::string& specialite() const { return specialite_; }

    /// Nom précédé du titre (« Dr Ibrahim Garba »).
    /// attention : masque Personne::nomComplet() : appelée à travers un Personne&,
    ///    c'est la version sans titre qui s'exécute (voir chapitre 13).
    [[nodiscard]] std::string nomComplet() const;

    /// Ajoute une UE aux enseignements assurés (sans effet si elle y est déjà).
    /// @throws std::invalid_argument si le code est vide
    void attribuerUE(std::string codeUE);

    [[nodiscard]] bool assure(std::string_view codeUE) const;
    [[nodiscard]] const std::vector<std::string>& uesAssurees() const { return uesAssurees_; }

private:
    Grade grade_;
    std::string specialite_;
    std::vector<std::string> uesAssurees_;
};

} // namespace uin

template <> struct std::formatter<uin::Grade> : std::formatter<std::string_view> {
    auto format(uin::Grade grade, std::format_context& ctx) const
    {
        return std::formatter<std::string_view>::format(uin::libelle(grade), ctx);
    }
};
