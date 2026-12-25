#include "uincampus/evaluation.hpp"

#include <cassert>
#include <format>
#include <stdexcept>

namespace uin {

// ---------- ModeEvaluation : le contrat, écrit une seule fois ----------

Note ModeEvaluation::noteFinale(std::span<const Note> epreuves) const
{
    if (epreuves.size() != nombreEpreuves()) {
        throw std::invalid_argument(std::format("{} : {} note(s) attendue(s), {} reçue(s)",
                                                description(), nombreEpreuves(), epreuves.size()));
    }
    return Note{calculer(epreuves)}; // le constructeur de Note garantit un résultat dans [0 ; 20]
}

std::string ModeEvaluation::libelleEpreuve(std::size_t indice) const
{
    assert(indice < nombreEpreuves() && "ModeEvaluation::libelleEpreuve : indice invalide");
    return libelle(indice);
}

// ---------- ExamenSeul ----------

std::unique_ptr<ModeEvaluation> ExamenSeul::cloner() const
{
    return std::make_unique<ExamenSeul>(*this);
}

double ExamenSeul::calculer(std::span<const Note> epreuves) const
{
    return epreuves[0].valeur();
}

std::string ExamenSeul::libelle(std::size_t) const
{
    return "Examen";
}

// ---------- ControleContinuEtExamen ----------

ControleContinuEtExamen::ControleContinuEtExamen(double poidsControleContinu)
    : poidsControleContinu_{poidsControleContinu}
{
    if (!(poidsControleContinu_ > 0.0 && poidsControleContinu_ < 1.0)) {
        throw std::invalid_argument(
            std::format("Poids du contrôle continu invalide : {}", poidsControleContinu_));
    }
}

std::string ControleContinuEtExamen::description() const
{
    return std::format("Contrôle continu {:.0f} % + examen {:.0f} %",
                       100.0 * poidsControleContinu_, 100.0 * (1.0 - poidsControleContinu_));
}

std::unique_ptr<ModeEvaluation> ControleContinuEtExamen::cloner() const
{
    return std::make_unique<ControleContinuEtExamen>(*this);
}

double ControleContinuEtExamen::calculer(std::span<const Note> epreuves) const
{
    return poidsControleContinu_ * epreuves[0].valeur() +
           (1.0 - poidsControleContinu_) * epreuves[1].valeur();
}

std::string ControleContinuEtExamen::libelle(std::size_t indice) const
{
    return std::string{libelles_[indice]};
}

// ---------- MoyenneDesDevoirs ----------

MoyenneDesDevoirs::MoyenneDesDevoirs(int nombreDevoirs)
    : nombreDevoirs_{nombreDevoirs < 2 ? 0 : static_cast<std::size_t>(nombreDevoirs)}
{
    if (nombreDevoirs_ < 2) {
        throw std::invalid_argument(std::format("Nombre de devoirs invalide : {}", nombreDevoirs));
    }
}

std::string MoyenneDesDevoirs::description() const
{
    return std::format("Moyenne de {} devoirs", nombreDevoirs_);
}

std::unique_ptr<ModeEvaluation> MoyenneDesDevoirs::cloner() const
{
    return std::make_unique<MoyenneDesDevoirs>(*this);
}

double MoyenneDesDevoirs::calculer(std::span<const Note> epreuves) const
{
    double somme{0.0};
    for (const Note& n : epreuves) {
        somme += n.valeur();
    }
    return somme / static_cast<double>(epreuves.size());
}

std::string MoyenneDesDevoirs::libelle(std::size_t indice) const
{
    return std::format("Devoir {}", indice + 1);
}

// ---------- Fabrique ----------

std::unique_ptr<ModeEvaluation> creerModeEvaluation(const ParametresEvaluation& p)
{
    switch (p.type) {
    case TypeEvaluation::ExamenSeul:
        return std::make_unique<ExamenSeul>();
    case TypeEvaluation::ControleContinuEtExamen:
        return std::make_unique<ControleContinuEtExamen>(p.poidsControleContinu);
    case TypeEvaluation::MoyenneDesDevoirs:
        return std::make_unique<MoyenneDesDevoirs>(p.nombreDevoirs);
    }
    throw std::invalid_argument("Type d'évaluation inconnu");
}

} // namespace uin
