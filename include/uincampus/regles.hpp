#pragma once

#include <array>
#include <format>
#include <string_view>

namespace uin {

inline constexpr double noteMin = 0.0;
inline constexpr double noteMax = 20.0;
inline constexpr double seuilValidation = 10.0;

enum class Mention { Ajourne, Passable, AssezBien, Bien, TresBien };

/// Seuils d'accès aux mentions Passable, Assez bien, Bien et Très bien.
inline constexpr std::array seuilsMentions{10.0, 12.0, 14.0, 16.0};

static_assert(seuilsMentions.size() == 4, "Un seuil par mention au-dessus d'Ajourné");
static_assert(seuilsMentions[0] == seuilValidation,
              "La mention Passable commence au seuil de validation");

constexpr bool estNoteValide(double note)
{
    return note >= noteMin && note <= noteMax;
}

Mention mentionPour(double moyenne);
std::string_view libelle(Mention mention);

} // namespace uin

template <> struct std::formatter<uin::Mention> : std::formatter<std::string_view> {
    auto format(uin::Mention mention, std::format_context& ctx) const
    {
        return std::formatter<std::string_view>::format(uin::libelle(mention), ctx);
    }
};
