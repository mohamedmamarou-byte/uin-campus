#pragma once

#include "uincampus/note.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace uin {

/// Nature d'un mode d'évaluation.
enum class TypeEvaluation { ExamenSeul, ControleContinuEtExamen, MoyenneDesDevoirs };

/// Description complète d'un mode d'évaluation (pour le reconstruire, le sauvegarder…).
struct ParametresEvaluation {
    TypeEvaluation type{TypeEvaluation::ExamenSeul};
    double poidsControleContinu{0.4}; // utilisé par ControleContinuEtExamen
    int nombreDevoirs{2};             // utilisé par MoyenneDesDevoirs
};

/// Mode de calcul de la note finale d'une UE à partir des notes de ses épreuves.
/// Idiome NVI : les fonctions publiques garantissent le contrat, les dérivées fournissent le
/// calcul.
class ModeEvaluation {
public:
    virtual ~ModeEvaluation() = default;

    /// Note finale de l'UE.
    /// @throws std::invalid_argument si le nombre de notes ne correspond pas au mode
    [[nodiscard]] Note noteFinale(std::span<const Note> epreuves) const;

    /// Libellé de l'épreuve d'indice donné (« Contrôle continu », « Devoir 2 »…).
    /// @pre indice < nombreEpreuves()
    [[nodiscard]] std::string libelleEpreuve(std::size_t indice) const;

    [[nodiscard]] virtual std::size_t nombreEpreuves() const = 0;
    [[nodiscard]] virtual std::string description() const = 0;
    [[nodiscard]] virtual std::unique_ptr<ModeEvaluation> cloner() const = 0;
    [[nodiscard]] virtual ParametresEvaluation parametres() const = 0;

protected:
    ModeEvaluation() = default;
    ModeEvaluation(const ModeEvaluation&) = default;
    ModeEvaluation& operator=(const ModeEvaluation&) = default;
    ModeEvaluation(ModeEvaluation&&) noexcept = default;
    ModeEvaluation& operator=(ModeEvaluation&&) noexcept = default;

private:
    /// Calcul propre au mode. Appelée seulement avec le bon nombre d'épreuves.
    [[nodiscard]] virtual double calculer(std::span<const Note> epreuves) const = 0;

    /// Libellé propre au mode. Appelée seulement avec un indice valide.
    [[nodiscard]] virtual std::string libelle(std::size_t indice) const = 0;
};

/// Une seule épreuve : l'examen final.
class ExamenSeul final : public ModeEvaluation {
public:
    [[nodiscard]] std::size_t nombreEpreuves() const override { return 1; }
    [[nodiscard]] std::string description() const override { return "Examen final"; }
    [[nodiscard]] std::unique_ptr<ModeEvaluation> cloner() const override;
    [[nodiscard]] ParametresEvaluation parametres() const override
    {
        return {.type = TypeEvaluation::ExamenSeul};
    }

private:
    [[nodiscard]] double calculer(std::span<const Note> epreuves) const override;
    [[nodiscard]] std::string libelle(std::size_t indice) const override;
};

/// Contrôle continu et examen, pondérés.
/// Invariant : 0 < poidsControleContinu() < 1.
class ControleContinuEtExamen final : public ModeEvaluation {
public:
    /// @throws std::invalid_argument si le poids n'est pas dans ]0 ; 1[
    explicit ControleContinuEtExamen(double poidsControleContinu = 0.4);

    [[nodiscard]] double poidsControleContinu() const { return poidsControleContinu_; }

    [[nodiscard]] std::size_t nombreEpreuves() const override { return 2; }
    [[nodiscard]] std::string description() const override;
    [[nodiscard]] std::unique_ptr<ModeEvaluation> cloner() const override;
    [[nodiscard]] ParametresEvaluation parametres() const override
    {
        return {.type = TypeEvaluation::ControleContinuEtExamen,
                .poidsControleContinu = poidsControleContinu_};
    }

private:
    [[nodiscard]] double calculer(std::span<const Note> epreuves) const override;
    [[nodiscard]] std::string libelle(std::size_t indice) const override;

    static constexpr std::array<std::string_view, 2> libelles_{"Contrôle continu", "Examen"};
    double poidsControleContinu_;
};

/// Moyenne arithmétique de plusieurs devoirs.
/// Invariant : nombreEpreuves() >= 2.
class MoyenneDesDevoirs final : public ModeEvaluation {
public:
    /// @throws std::invalid_argument si nombreDevoirs < 2
    explicit MoyenneDesDevoirs(int nombreDevoirs);

    [[nodiscard]] std::size_t nombreEpreuves() const override { return nombreDevoirs_; }
    [[nodiscard]] std::string description() const override;
    [[nodiscard]] std::unique_ptr<ModeEvaluation> cloner() const override;
    [[nodiscard]] ParametresEvaluation parametres() const override
    {
        return {.type = TypeEvaluation::MoyenneDesDevoirs,
                .nombreDevoirs = static_cast<int>(nombreDevoirs_)};
    }

private:
    [[nodiscard]] double calculer(std::span<const Note> epreuves) const override;
    [[nodiscard]] std::string libelle(std::size_t indice) const override;

    std::size_t nombreDevoirs_;
};

/// Fabrique : reconstruit un mode d'évaluation à partir de ses paramètres.
/// @throws std::invalid_argument si les paramètres sont invalides
[[nodiscard]] std::unique_ptr<ModeEvaluation> creerModeEvaluation(const ParametresEvaluation& p);

} // namespace uin
