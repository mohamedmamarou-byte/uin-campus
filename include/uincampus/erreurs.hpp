#pragma once

#include <stdexcept>
#include <type_traits>

namespace uin {

/// Base de toutes les erreurs métier de UIN-Campus.
class ErreurUIN : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// Une donnée entre en conflit avec une donnée existante (matricule ou UE en double…).
class ConflitDonnees final : public ErreurUIN {
public:
    using ErreurUIN::ErreurUIN;
};

/// Une capacité maximale est atteinte (effectif d'une promotion, numéros de matricule…).
class CapaciteAtteinte final : public ErreurUIN {
public:
    using ErreurUIN::ErreurUIN;
};

/// L'entrée standard a été fermée pendant une saisie.
class SaisieInterrompue final : public ErreurUIN {
public:
    SaisieInterrompue() : ErreurUIN{"Saisie interrompue : fin de l'entrée"} {}
};

static_assert(std::is_nothrow_copy_constructible_v<ConflitDonnees>);
static_assert(std::is_nothrow_copy_constructible_v<SaisieInterrompue>);

} // namespace uin
