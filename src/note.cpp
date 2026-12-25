#include "uincampus/note.hpp"

#include <format>
#include <ostream>
#include <stdexcept>

namespace uin {

namespace {

std::string messageNoteInvalide(double valeur)
{
    return std::format("Note invalide : {} (attendu entre {} et {})", valeur, noteMin, noteMax);
}

} // namespace

Note::Note(double valeur) : valeur_{valeur}
{
    // estNoteValide renvoie false pour NaN : une note NaN est donc rejetée elle aussi.
    if (!estNoteValide(valeur_)) {
        throw std::invalid_argument(messageNoteInvalide(valeur_));
    }
}

std::expected<Note, std::string> Note::essayer(double valeur)
{
    if (!estNoteValide(valeur)) {
        return std::unexpected(messageNoteInvalide(valeur));
    }
    return Note{valeur};
}

Note Note::depuisBareme(double valeur, double bareme)
{
    if (!(bareme > 0.0)) {
        throw std::invalid_argument(std::format("Barème invalide : {}", bareme));
    }
    return Note{valeur * noteMax / bareme}; // le constructeur vérifie le résultat
}

std::ostream& operator<<(std::ostream& flux, const Note& note)
{
    return flux << note.valeur_;
}

namespace litteraux {

Note operator""_note(long double valeur)
{
    return Note{static_cast<double>(valeur)};
}

Note operator""_note(unsigned long long valeur)
{
    return Note{static_cast<double>(valeur)};
}

} // namespace litteraux

} // namespace uin
