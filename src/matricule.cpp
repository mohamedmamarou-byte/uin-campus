#include "uincampus/matricule.hpp"

#include "uincampus/erreurs.hpp"

#include <format>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace uin {

namespace {

/// Convertit une suite de chiffres (déjà vérifiée) en entier.
int versEntier(std::string_view chiffres)
{
    int valeur{0};
    for (char c : chiffres) {
        valeur = valeur * 10 + (c - '0');
    }
    return valeur;
}

constexpr bool estChiffre(char c)
{
    return c >= '0' && c <= '9';
}

} // namespace

bool Matricule::estValide(std::string_view texte)
{
    // Forme attendue : PREFIXE + "-AAAA-NNN"
    if (texte.size() != prefixe.size() + 9 || !texte.starts_with(prefixe)) {
        return false;
    }
    const std::string_view suite = texte.substr(prefixe.size()); // "-AAAA-NNN"
    if (suite[0] != '-' || suite[5] != '-') {
        return false;
    }
    for (std::size_t i{1}; i < suite.size(); ++i) {
        if (i != 5 && !estChiffre(suite[i])) {
            return false;
        }
    }
    return versEntier(suite.substr(6, 3)) >= 1; // le numéro 000 n'existe pas
}

Matricule::Matricule(std::string texte) : texte_{std::move(texte)}
{
    if (!estValide(texte_)) {
        throw std::invalid_argument(std::format(
            "Matricule invalide : « {} » (format attendu : {}-AAAA-NNN)", texte_, prefixe));
    }
}

int Matricule::annee() const
{
    return versEntier(std::string_view{texte_}.substr(prefixe.size() + 1, 4));
}

int Matricule::numero() const
{
    return versEntier(std::string_view{texte_}.substr(prefixe.size() + 6, 3));
}

std::ostream& operator<<(std::ostream& flux, const Matricule& m)
{
    return flux << m.texte_;
}

Matricule::Generateur::Generateur(int annee, int dernierNumero)
    : annee_{annee}, dernierNumero_{dernierNumero}
{
    if (annee_ < 1000 || annee_ > 9999) {
        throw std::invalid_argument(std::format("Générateur : année invalide ({})", annee_));
    }
    if (dernierNumero_ < 0 || dernierNumero_ > numeroMax) {
        throw std::invalid_argument(
            std::format("Générateur : dernier numéro invalide ({})", dernierNumero_));
    }
}

Matricule Matricule::Generateur::suivant()
{
    if (dernierNumero_ >= numeroMax) {
        throw CapaciteAtteinte{
            std::format("Plus aucun numéro de matricule disponible pour {}", annee_)};
    }
    // Peut échouer : rien n'est modifié.
    Matricule m{std::format("{}-{:04}-{:03}", prefixe, annee_, dernierNumero_ + 1)};
    ++dernierNumero_; // ne peut pas échouer
    return m;
}

} // namespace uin
