#pragma once

#include "uincampus/matricule.hpp"
#include "uincampus/note.hpp"
#include "uincampus/regles.hpp"
#include "uincampus/ue.hpp"

#include <initializer_list>
#include <string>
#include <vector>

namespace uin {

/// Identité civile d'un étudiant (agrégat : à initialiser avec des initialiseurs désignés).
struct Identite {
    Matricule matricule; // type fort : un matricule est forcément bien formé
    std::string nom;
    std::string prenom;
};

/// Note obtenue par un étudiant dans une UE.
struct ResultatUE {
    UE ue;
    Note note;
};

/// Étudiant inscrit à l'UIN.
/// Invariants : matricule, nom et prénom non vides ; au plus un résultat par code d'UE.
class Etudiant {
public:
    /// @throws std::invalid_argument si le matricule, le nom ou le prénom est vide
    explicit Etudiant(Identite identite);

    /// Étudiant et ses premiers résultats (un résultat en double remplace le précédent).
    /// @throws std::invalid_argument si l'identité est invalide
    Etudiant(Identite identite, std::initializer_list<ResultatUE> resultats);

    [[nodiscard]] const Matricule& matricule() const { return identite_.matricule; }
    [[nodiscard]] const std::string& nom() const { return identite_.nom; }
    [[nodiscard]] const std::string& prenom() const { return identite_.prenom; }
    [[nodiscard]] std::string nomComplet() const;

    /// Enregistre la note obtenue dans une UE (remplace la note si l'UE est déjà présente).
    void enregistrerResultat(UE ue, Note note);

    [[nodiscard]] const std::vector<ResultatUE>& resultats() const { return resultats_; }
    /// Résultat dont la note est la plus haute (le premier en cas d'égalité).
    /// @pre aDesResultats()
    [[nodiscard]] const ResultatUE& meilleurResultat() const;

    [[nodiscard]] bool aDesResultats() const { return !resultats_.empty(); }

    /// @pre aDesResultats()
    [[nodiscard]] double moyenne() const;
    [[nodiscard]] int creditsObtenus() const;
    [[nodiscard]] int creditsInscrits() const;
    /// @pre aDesResultats()
    [[nodiscard]] Mention mention() const;

private:
    Identite identite_;
    std::vector<ResultatUE> resultats_;
};
} // namespace uin
