#include "uincampus/promotion.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace uin {

// Les classes du fil rouge appliquent la règle du zéro : leurs déplacements générés
// doivent être noexcept, sinon std::vector copierait lors des réallocations.
static_assert(std::is_nothrow_move_constructible_v<Note>);
static_assert(std::is_nothrow_move_constructible_v<UE>);
static_assert(std::is_nothrow_move_constructible_v<Etudiant>);
static_assert(std::is_nothrow_move_assignable_v<Etudiant>);

Promotion::Promotion(std::string nom) : nom_{std::move(nom)}
{
    if (nom_.empty()) {
        throw std::invalid_argument("Promotion : le nom est obligatoire");
    }
}

void Promotion::inscrire(Etudiant etudiant)
{
    if (estInscrit(etudiant.matricule())) {
        throw std::invalid_argument(
            std::format("Le matricule {} est déjà inscrit en {}", etudiant.matricule(), nom_));
    }
    etudiants_.push_back(std::move(etudiant)); // transfert : aucune copie
}

bool Promotion::estInscrit(std::string_view matricule) const
{
    return chercher(matricule) != nullptr;
}

const Etudiant* Promotion::chercher(std::string_view matricule) const
{
    for (const Etudiant& e : etudiants_) {
        if (e.matricule() == matricule) {
            return &e;
        }
    }
    return nullptr;
}

Etudiant Promotion::retirer(std::string_view matricule)
{
    for (auto it = etudiants_.begin(); it != etudiants_.end(); ++it) {
        if (it->matricule() == matricule) {
            Etudiant retire = std::move(*it); // l'élément du vecteur devient « déplacé »
            etudiants_.erase(it);             // puis il est supprimé
            return retire;                    // NRVO ou déplacement implicite
        }
    }
    throw std::out_of_range(std::format("Aucun étudiant de matricule {} en {}", matricule, nom_));
}

std::vector<const Etudiant*> Promotion::classement() const
{
    std::vector<const Etudiant*> resultat;
    resultat.reserve(etudiants_.size());
    for (const Etudiant& e : etudiants_) {
        if (e.aDesResultats()) {
            resultat.push_back(&e);
        }
    }
    std::ranges::stable_sort(
        resultat, [](const Etudiant* a, const Etudiant* b) { return a->moyenne() > b->moyenne(); });
    return resultat;
}

} // namespace uin
