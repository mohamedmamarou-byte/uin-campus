#pragma once

#include <compare>
#include <format>
#include <iosfwd>
#include <string>
#include <string_view>

namespace uin {

/// Matricule d'étudiant au format PREFIXE-AAAA-NNN (ex. UIN-2026-001).
/// Invariant : estValide(texte()).
class Matricule {
public:
    class Generateur; // classe imbriquée, définie plus bas

    static constexpr std::string_view prefixe = "UIN"; // constante de classe
    static constexpr int numeroMax = 999;

    /// @throws std::invalid_argument si le format est invalide
    explicit Matricule(std::string texte);

    /// Vérifie le format sans construire de matricule.
    [[nodiscard]] static bool estValide(std::string_view texte);

    [[nodiscard]] const std::string& texte() const { return texte_; }
    [[nodiscard]] int annee() const;
    [[nodiscard]] int numero() const;

    /// Ordre alphabétique, donc chronologique par année puis par numéro.
    friend auto operator<=>(const Matricule&, const Matricule&) = default; // strong_ordering
    friend bool operator==(const Matricule&, const Matricule&) = default;

    /// Comparaison directe avec un texte : m == "UIN-2026-001" et "UIN-2026-001" == m.
    friend bool operator==(const Matricule& m, std::string_view texte) { return m.texte_ == texte; }

    friend std::ostream& operator<<(std::ostream& flux, const Matricule& m);

private:
    std::string texte_;
};

/// Attribue des matricules consécutifs pour une année d'inscription.
/// Invariant : 0 <= dernierNumero() <= Matricule::numeroMax.
class Matricule::Generateur {
public:
    /// @param dernierNumero numéro déjà attribué (pour reprendre une numérotation)
    /// @throws std::invalid_argument si l'année ou le numéro sont invalides
    explicit Generateur(int annee, int dernierNumero = 0);

    /// Garantie : forte.
    /// @throws CapaciteAtteinte si tous les numéros de l'année sont épuisés
    [[nodiscard]] Matricule suivant();

    [[nodiscard]] int annee() const { return annee_; }
    [[nodiscard]] int dernierNumero() const { return dernierNumero_; }

private:
    int annee_;
    int dernierNumero_;
};

} // namespace uin

template <> struct std::formatter<uin::Matricule> : std::formatter<std::string_view> {
    auto format(const uin::Matricule& m, std::format_context& ctx) const
    {
        return std::formatter<std::string_view>::format(m.texte(), ctx);
    }
};
