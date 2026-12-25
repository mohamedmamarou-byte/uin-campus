#include "uincampus/ue.hpp"

#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

namespace {

/// Mode par défaut, unique, partagé par toutes les UE qui n'en précisent pas.
const std::shared_ptr<const ModeEvaluation>& examenSeulParDefaut()
{
    static const std::shared_ptr<const ModeEvaluation> mode = std::make_shared<const ExamenSeul>();
    return mode;
}

} // namespace

UE::UE(std::string code, std::string intitule, int credits, double coefficient,
       std::shared_ptr<const ModeEvaluation> evaluation)
    : code_{std::move(code)}, intitule_{std::move(intitule)}, credits_{credits},
      coefficient_{coefficient},
      evaluation_{evaluation ? std::move(evaluation) : examenSeulParDefaut()}
{
    // On vérifie les ATTRIBUTS : les paramètres code et intitule ont été déplacés.
    if (code_.empty()) {
        throw std::invalid_argument("UE : le code est obligatoire");
    }
    if (intitule_.empty()) {
        throw std::invalid_argument(std::format("UE {} : l'intitulé est obligatoire", code_));
    }
    if (credits_ <= 0) {
        throw std::invalid_argument(
            std::format("UE {} : nombre de crédits invalide ({})", code_, credits_));
    }
    if (!(coefficient_ > 0.0)) {
        throw std::invalid_argument(
            std::format("UE {} : coefficient invalide ({})", code_, coefficient_));
    }
}

UE::UE(std::string code, std::string intitule, int credits)
    : UE(std::move(code), std::move(intitule), credits, static_cast<double>(credits))
{
}

} // namespace uin
