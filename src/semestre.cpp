#include "uincampus/semestre.hpp"

#include "uincampus/erreurs.hpp"

#include <format>
#include <stdexcept>
#include <utility>

namespace uin {

Semestre::Semestre(std::string libelle) : libelle_{std::move(libelle)}
{
    if (libelle_.empty()) {
        throw std::invalid_argument("Semestre : le libellé est obligatoire");
    }
}

std::shared_ptr<const UE> Semestre::ajouterUE(UE ue)
{
    if (chercher(ue.code()) != nullptr) {
        throw ConflitDonnees{
            std::format("L'UE {} figure déjà au programme de {}", ue.code(), libelle_)};
    }
    auto partagee = std::make_shared<const UE>(std::move(ue));
    ues_.push_back(partagee);
    return partagee;
}

std::shared_ptr<const UE> Semestre::chercher(std::string_view code) const
{
    for (const auto& ue : ues_) {
        if (ue->code() == code) {
            return ue;
        }
    }
    return nullptr;
}

int Semestre::totalCredits() const
{
    int total{0};
    for (const auto& ue : ues_) {
        total += ue->credits();
    }
    return total;
}

} // namespace uin
