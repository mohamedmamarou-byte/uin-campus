#pragma once

#include <string>
#include <string_view>

namespace uin {

/// État civil commun à toutes les personnes (agrégat).
struct EtatCivil {
    std::string nom;
    std::string prenom;
};

/// Classe de base abstraite de toutes les personnes de l'université.
/// Invariants : nom et prénom non vides.
class Personne {
public:
    virtual ~Personne() = default; // public et virtuel (C.35)

    [[nodiscard]] const std::string& nom() const { return etatCivil_.nom; }
    [[nodiscard]] const std::string& prenom() const { return etatCivil_.prenom; }

    /// « Prénom Nom » ; les classes dérivées peuvent ajouter un titre.
    [[nodiscard]] virtual std::string nomComplet() const;

    /// Statut dans l'université (« Étudiant », « Enseignant »…).
    [[nodiscard]] virtual std::string_view statut() const = 0;

protected:
    explicit Personne(EtatCivil etatCivil);

    Personne(const Personne&) = default; // protégées : pas de découpage (C.67)
    Personne& operator=(const Personne&) = default;
    Personne(Personne&&) noexcept = default;
    Personne& operator=(Personne&&) noexcept = default;

    static void verifierNonVide(std::string_view valeur, std::string_view description);

private:
    EtatCivil etatCivil_;
};

} // namespace uin
