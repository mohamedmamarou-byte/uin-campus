#include "uincampus/uincampus.hpp"

#include <cstdlib>
#include <exception>
#include <format>
#include <print>
#include <span>
#include <string>
#include <string_view>

namespace {

enum class Suite { Continuer, Terminer, Erreur };

void afficherAide()
{
    std::println("Usage : uin-campus [--version] [--aide]");
    std::println(" --version    affiche la version et les informations de construction");
    std::println(" --aide       affiche cette aide");
}

[[nodiscard]] Suite traiterOptions(std::span<char*> arguments)
{
    if (arguments.size() <= 1) {
        return Suite::Continuer;
    }
    for (const std::string_view option : arguments.subspan(1)) {
        if (option == "--version") {
            std::println("{}", uin::informationsConstruction());
            return Suite::Terminer;
        }
        if (option == "--aide") {
            afficherAide();
            return Suite::Terminer;
        }
        std::println(stderr, "Option inconnue : {}", option);
        afficherAide();
        return Suite::Erreur;
    }
    return Suite::Continuer;
}

void afficherReleve(const uin::Etudiant& etudiant)
{
    std::println("\n{:=<72}", "");
    std::println("Relevé de notes — {} ({})", etudiant.nomComplet(), etudiant.matricule());
    std::println("{:=<72}", "");
    std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}", "Code", "Intitulé", "Coef", "Crédits", "Note",
                 "Statut");
    std::println("{:-<72}", "");
    for (const auto& [ue, note] : etudiant.resultats()) {
        std::println("{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}", ue.code(), ue.intitule(),
                     ue.coefficient(), ue.credits(), note.valeur(),
                     note.estValidante() ? "Validée" : "Non validée");
    }

    std::println("{:-<72}", "");
    if (etudiant.aDesResultats()) {
        std::println("Moyenne : {:.2f}   Crédits : {} / {}   Mention : {}",
                     uin::arrondir(etudiant.moyenne()), etudiant.creditsObtenus(),
                     etudiant.creditsInscrits(), uin::libelle(etudiant.mention()));
    }
}

[[nodiscard]] uin::UE saisirUE(int numero)
{
    std::println("\nUE {}", numero);
    std::string code = uin::lireTexteNonVide(" Code : ");
    std::string intitule = uin::lireTexteNonVide(" Intitulé : ");
    const int credits = uin::lireEntier(" Crédits (1 à 30) : ", 1, 30);
    const int coefficient =
        uin::lireEntier(" Coefficient (1 à 10, 0 = égal aux crédits) : ", 0, 10);

    if (coefficient == 0) {
        return uin::UE{std::move(code), std::move(intitule), credits};
    }
    return uin::UE{std::move(code), std::move(intitule), credits, static_cast<double>(coefficient)};
}

} // namespace

int main(int argc, char* argv[])
{
    switch (traiterOptions(std::span{argv, static_cast<std::size_t>(argc)})) {
    case Suite::Terminer:
        return EXIT_SUCCESS;
    case Suite::Erreur:
        return EXIT_FAILURE;
    case Suite::Continuer:
        break;
    }

    try {
        std::println("UIN-Campus {} — Relevé d'un étudiant\n", uin::version());

        // Dans une liste entre accolades, les initialiseurs sont évalués dans l'ordre :
        // les questions sont posées de haut en bas.
        uin::Etudiant etudiant{{
            .matricule = uin::lireTexteNonVide("Matricule : "),
            .nom = uin::lireTexteNonVide("Nom : "),
            .prenom = uin::lireTexteNonVide("Prénom : "),
        }};

        const int nbUE = uin::lireEntier("Nombre d'UE (1 à 30) : ", 1, 30);
        for (int i{1}; i <= nbUE; ++i) {
            const uin::UE ue = saisirUE(i);
            etudiant.enregistrerResultat(ue, uin::Note{uin::lireNote(" Note : ")});
        }

        afficherReleve(etudiant);
    } catch (const std::exception& e) {
        std::println(stderr, "Erreur : {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
