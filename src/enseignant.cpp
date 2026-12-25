#include "uincampus/enseignant.hpp"

#include <algorithm>
#include <format>
#include <utility>

namespace uin {

std::string_view libelle(Grade grade)
{
    using enum Grade;
    switch (grade) {
    case Assistant:
        return "Assistant";
    case MaitreAssistant:
        return "Maître-assistant";
    case MaitreDeConferences:
        return "Maître de conférences";
    case Professeur:
        return "Professeur titulaire";
    }
    return "Inconnu";
}

std::string_view titre(Grade grade)
{
    using enum Grade;
    switch (grade) {
    case Assistant:
        return "";
    case MaitreAssistant:
        return "Dr";
    case MaitreDeConferences:
        return "Dr";
    case Professeur:
        return "Pr";
    }
    return "";
}

Enseignant::Enseignant(EtatCivil etatCivil, Grade grade, std::string specialite)
    : Personne{std::move(etatCivil)}, grade_{grade}, specialite_{std::move(specialite)}
{
    verifierNonVide(specialite_, "La spécialité"); // méthode protégée de la base
}

std::string Enseignant::nomComplet() const
{
    const std::string_view t = titre(grade_);
    if (t.empty()) {
        return Personne::nomComplet(); // version de la base
    }
    return std::format("{} {}", t, Personne::nomComplet());
}

void Enseignant::attribuerUE(std::string codeUE)
{
    verifierNonVide(codeUE, "Le code de l'UE");
    if (!assure(codeUE)) {
        uesAssurees_.push_back(std::move(codeUE));
    }
}

bool Enseignant::assure(std::string_view codeUE) const
{
    return std::ranges::find(uesAssurees_, codeUE) != uesAssurees_.end();
}

} // namespace uin
