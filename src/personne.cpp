#include "uincampus/personne.hpp"

#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

Personne::Personne(EtatCivil etatCivil) : etatCivil_{std::move(etatCivil)}
{
    verifierNonVide(etatCivil_.nom, "Le nom");
    verifierNonVide(etatCivil_.prenom, "Le prénom");
}

std::string Personne::nomComplet() const
{
    return std::format("{} {}", prenom(), nom());
}

void Personne::verifierNonVide(std::string_view valeur, std::string_view description)
{
    if (valeur.find_first_not_of(" \t") == std::string_view::npos) {
        throw std::invalid_argument(std::format("{} est obligatoire", description));
    }
}

} // namespace uin
