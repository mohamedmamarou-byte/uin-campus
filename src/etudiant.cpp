#include "uincampus/etudiant.hpp"

#include <algorithm>
#include <cassert>
#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

Etudiant::Etudiant(Identite identite)
    : Personne{EtatCivil{.nom = std::move(identite.nom), .prenom = std::move(identite.prenom)}},
      matricule_{std::move(identite.matricule)}
{
    // la validation du nom et du prénom est faite par Personne
}

Etudiant::Etudiant(Identite identite, std::initializer_list<ResultatUE> resultats)
    : Etudiant(std::move(identite)) // délégation : vérification de l'identité
{
    for (const auto& [ue, note] : resultats) {
        enregistrerResultat(ue, note); // préserve l'invariant « un résultat par UE »
    }
}

void Etudiant::enregistrerResultat(std::shared_ptr<const UE> ue, Note note)
{
    if (!ue) {
        throw std::invalid_argument("Etudiant::enregistrerResultat : UE absente");
    }
    for (ResultatUE& resultat : resultats_) {
        if (resultat.ue->code() == ue->code()) {
            resultat.note = note; // l'invariant « un résultat par UE » est préservé
            return;
        }
    }
    resultats_.push_back(ResultatUE{.ue = std::move(ue), .note = note});
}

double Etudiant::moyenne() const
{
    assert(aDesResultats() && "Etudiant::moyenne() : aucun résultat");

    double sommePonderee{0.0};
    double sommeCoefficients{0.0};
    for (const auto& [ue, note] : resultats_) {
        sommePonderee += note.valeur() * ue->coefficient();
        sommeCoefficients += ue->coefficient();
    }
    return sommePonderee / sommeCoefficients;
}

int Etudiant::creditsObtenus() const
{
    int total{0};
    for (const auto& [ue, note] : resultats_) {
        if (note.estValidante()) {
            total += ue->credits();
        }
    }
    return total;
}

int Etudiant::creditsInscrits() const
{
    int total{0};
    for (const auto& resultat : resultats_) {
        total += resultat.ue->credits();
    }
    return total;
}

Mention Etudiant::mention() const
{
    return mentionPour(moyenne());
}

const ResultatUE& Etudiant::meilleurResultat() const
{
    assert(aDesResultats() && "Etudiant::meilleurResultat() : aucun résultat");
    return *std::ranges::max_element(resultats_, {}, &ResultatUE::note);
}

} // namespace uin
