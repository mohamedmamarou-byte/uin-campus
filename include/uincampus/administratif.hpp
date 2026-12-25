#pragma once

#include "uincampus/personne.hpp"

#include <string>

namespace uin {

/// Agent administratif. Classe finale : non conçue pour être dérivée.
/// Invariants : ceux de Personne ; service et fonction non vides.
class Administratif final : public Personne {
public:
    /// @throws std::invalid_argument si une donnée obligatoire est vide
    Administratif(EtatCivil etatCivil, std::string service, std::string fonction);

    [[nodiscard]] const std::string& service() const { return service_; }
    [[nodiscard]] const std::string& fonction() const { return fonction_; }

private:
    std::string service_;
    std::string fonction_;
};

} // namespace uin
