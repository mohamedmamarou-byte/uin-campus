#include "uincampus/administratif.hpp"

#include <utility>
namespace uin {

Administratif::Administratif(EtatCivil etatCivil, std::string service, std::string fonction)
    : Personne{std::move(etatCivil)}, service_{std::move(service)}, fonction_{std::move(fonction)}
{
    verifierNonVide(service_, "Le service");
    verifierNonVide(fonction_, "La fonction");
}

} // namespace uin
