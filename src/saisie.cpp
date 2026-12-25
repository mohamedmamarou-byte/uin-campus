#include "uincampus/saisie.hpp"

#include "uincampus/erreurs.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <sstream>

namespace uin {

namespace {

std::string lireLigne(std::string_view invite)
{
    std::cout << invite;
    std::string ligne;
    if (!std::getline(std::cin, ligne)) {
        throw SaisieInterrompue{}; // plus de valeur de repli : l'erreur est signalée
    }
    return ligne;
}

} // namespace

std::optional<int> versEntier(std::string_view texte)
{
    std::istringstream flux{std::string{texte}};
    int valeur{};
    char reste{};
    if (!(flux >> valeur) || (flux >> reste)) {
        return std::nullopt;
    }
    return valeur;
}

std::expected<double, std::string> versReel(std::string_view texte)
{
    std::string copie{texte};
    std::ranges::replace(copie, ',', '.');
    std::istringstream flux{copie};
    double valeur{};
    char reste{};
    if (!(flux >> valeur) || (flux >> reste)) {
        return std::unexpected(std::format("« {} » n'est pas un nombre (ex. 12.5 ou 12,5)", texte));
    }
    return valeur;
}

std::string lireTexte(std::string_view invite)
{
    return lireLigne(invite);
}

std::string lireTexteNonVide(std::string_view invite)
{
    while (true) {
        std::string ligne = lireLigne(invite);
        if (ligne.find_first_not_of(" \t") != std::string::npos) {
            return ligne;
        }
        std::cout << " Ce champ est obligatoire.\n";
    }
}

int lireEntier(std::string_view invite, int min, int max)
{
    while (true) {
        const std::optional<int> valeur = versEntier(lireLigne(invite));
        if (!valeur) {
            std::cout << " Saisie invalide : entrez un nombre entier.\n";
        } else if (*valeur < min || *valeur > max) {
            std::cout << std::format(" La valeur doit être comprise entre {} et {}.\n", min, max);
        } else {
            return *valeur;
        }
    }
}

Note lireNote(std::string_view invite)
{
    while (true) {
        const std::expected<Note, std::string> note =
            versReel(lireLigne(invite)).and_then(Note::essayer);
        if (note) {
            return *note;
        }
        std::cout << " " << note.error() << '\n';
    }
}

} // namespace uin
