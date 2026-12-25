#include "uincampus/uincampus.hpp"

#include <cstdlib>
#include <exception>
#include <format>
#include <memory>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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

[[nodiscard]] uin::EtatCivil saisirEtatCivil()
{
    return {
        .nom = uin::lireTexteNonVide(" Nom : "),
        .prenom = uin::lireTexteNonVide(" Prénom : "),
    };
}

[[nodiscard]] uin::Grade saisirGrade()
{
    std::println(" 1. Assistant 2. Maître-assistant 3. Maître de conférences 4. Professeur");
    return static_cast<uin::Grade>(uin::lireEntier(" Grade (1 à 4) : ", 1, 4) - 1);
}

void afficherSignataire(std::string_view role, const uin::Personne& personne)
{
    std::println("{:<26}{} ({})", role, personne.nomComplet(), personne.statut());
}

void afficherReleve(const uin::Etudiant& etudiant, const uin::Enseignant& responsable,
                    const uin::Administratif& agent)
{
    std::println("\n{:=<72}", "");
    std::println("Relevé de notes — {} ({})", etudiant.nomComplet(), etudiant.matricule());
    std::println("{:=<72}", "");
    std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}", "Code", "Intitulé", "Coef", "Crédits", "Note",
                 "Statut");
    std::println("{:-<72}", "");

    for (const auto& [ue, note] : etudiant.resultats()) {
        std::println("{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}", ue->code(), ue->intitule(),
                     ue->coefficient(), ue->credits(), note,
                     note.estValidante() ? "Validée" : "Non validée");
    }

    std::println("{:-<72}", "");
    if (etudiant.aDesResultats()) {
        const auto& meilleur = etudiant.meilleurResultat();
        std::println("Moyenne : {:.2f}   Crédits : {} / {}   Mention : {}",
                     uin::arrondir(etudiant.moyenne()), etudiant.creditsObtenus(),
                     etudiant.creditsInscrits(), etudiant.mention());
        std::println("Meilleur résultat : {} ({:.2f})", meilleur.ue->code(), meilleur.note);
    }
    std::println("{:-<72}", "");
    afficherSignataire("Visa du responsable :", responsable);
    afficherSignataire("Établi par :", agent);
}

[[nodiscard]] std::unique_ptr<uin::ModeEvaluation> saisirModeEvaluation()
{
    std::println(
        " Mode d'évaluation : 1. Examen seul 2. Contrôle continu + examen 3. Moyenne de devoirs");
    switch (uin::lireEntier(" Choix (1 à 3) : ", 1, 3)) {
    case 1:
        return std::make_unique<uin::ExamenSeul>();
    case 2: {
        const int pourcentage =
            uin::lireEntier(" Poids du contrôle continu en % (10 à 90) : ", 10, 90);
        return std::make_unique<uin::ControleContinuEtExamen>(pourcentage / 100.0);
    }
    default: {
        const int nombre = uin::lireEntier(" Nombre de devoirs (2 à 10) : ", 2, 10);
        return std::make_unique<uin::MoyenneDesDevoirs>(nombre);
    }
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
    auto evaluation = saisirModeEvaluation(); // std::unique_ptr<ModeEvaluation>

    return uin::UE{std::move(code), std::move(intitule), credits,
                   static_cast<double>(coefficient == 0 ? credits : coefficient),
                   std::move(evaluation)}; // unique_ptr → shared_ptr<const ...>
}

[[nodiscard]] uin::Note saisirNoteFinale(const uin::UE& ue)
{
    const uin::ModeEvaluation& evaluation = ue.evaluation();
    std::vector<uin::Note> epreuves;
    epreuves.reserve(evaluation.nombreEpreuves());
    for (std::size_t k{0}; k < evaluation.nombreEpreuves(); ++k) {
        epreuves.emplace_back(
            uin::lireNote(std::format(" {} — {} : ", ue.code(), evaluation.libelleEpreuve(k))));
    }
    return ue.noteFinale(epreuves); // loi de Déméter
}

[[nodiscard]] uin::Matricule saisirMatricule(uin::Matricule::Generateur& generateur)
{
    while (true) {
        const std::string saisie =
            uin::lireTexte(" Matricule (Entrée = attribution automatique) : ");
        if (saisie.empty()) {
            uin::Matricule attribue = generateur.suivant();
            std::println(" → matricule attribué : {}", attribue);
            return attribue;
        }
        if (uin::Matricule::estValide(saisie)) {
            return uin::Matricule{saisie};
        }
        std::println(" Format attendu : {}-AAAA-NNN (ex. {}-2026-001)", uin::Matricule::prefixe,
                     uin::Matricule::prefixe);
    }
}

void afficherClassement(const uin::Promotion& promotion, const uin::Enseignant& responsable)
{
    std::println("\n{:=<64}", "");
    std::println("Classement — {} ({} étudiant(s))", promotion.nom(), promotion.effectif());
    std::println("Responsable : {} ({})", responsable.nomComplet(), responsable.grade());
    std::println("{:=<64}", "");
    for (const auto& [rang, etudiant] : promotion.classement()) {
        std::println("{:>3}. {:<32} {:>6.2f} {}", rang, etudiant->nomComplet(),
                     uin::arrondir(etudiant->moyenne()), etudiant->mention());
    }
}

void afficherAnnuaire(std::span<const uin::Personne* const> personnes)
{
    std::println("\n{:=<64}", "");
    std::println("Annuaire ({} personnes)", personnes.size());
    std::println("{:=<64}", "");
    for (const uin::Personne* p : personnes) {
        std::println("{:<26}{}", p->statut(), p->nomComplet()); // liaison dynamique
    }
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
        std::println("UIN-Campus {} — Saisie d'une promotion\n", uin::version());

        uin::Promotion promotion{uin::lireTexteNonVide("Nom de la promotion : ")};

        std::println("\nResponsable pédagogique");
        uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
        const uin::Grade grade = saisirGrade();
        const uin::Enseignant responsable{std::move(etatCivilResponsable), grade,
                                          uin::lireTexteNonVide("   Spécialité : ")};

        std::println("\nAgent de scolarité");
        const uin::Administratif agent{saisirEtatCivil(), "Scolarité",
                                       uin::lireTexteNonVide("   Fonction : ")};

        // 1. Programme du semestre
        uin::Semestre semestre{uin::lireTexteNonVide("Semestre (ex. B2 Informatique — S3) : ")};
        const int nbUE = uin::lireEntier("Nombre d'UE (1 à 30) : ", 1, 30);
        for (int i{1}; i <= nbUE; ++i) {
            try {
                semestre.ajouterUE(saisirUE(i));
            } catch (const uin::ConflitDonnees& e) {
                std::println(stderr, " {} — UE ignorée", e.what());
            }
        }

        std::println("\nProgramme — {} ({} crédits)", semestre.libelle(), semestre.totalCredits());
        for (const auto& ue : semestre.ues()) {
            std::println(" {:<8} {:<30} {:>2} cr. {}", ue->code(), ue->intitule(), ue->credits(),
                         ue->evaluation().description());
        }

        // 2. Les étudiants et leurs notes
        const int annee = uin::lireEntier("Année d'inscription (2000 à 2100) : ", 2000, 2100);
        uin::Matricule::Generateur generateur{annee};

        const int nbEtudiants = uin::lireEntier("\nNombre d'étudiants (1 à 100) : ", 1, 100);
        for (int i{1}; i <= nbEtudiants; ++i) {
            std::println("\nÉtudiant {}", i);
            uin::Etudiant etudiant{{
                .matricule = saisirMatricule(generateur),
                .nom = uin::lireTexteNonVide(" Nom : "),
                .prenom = uin::lireTexteNonVide(" Prénom : "),
            }};
            for (const auto& ue : semestre.ues()) {
                etudiant.enregistrerResultat(ue, saisirNoteFinale(*ue)); // l'UE est partagée
            }

            try {
                promotion.inscrire(std::move(etudiant)); // transfert dans la promotion
            } catch (const uin::ConflitDonnees& e) {
                std::println(stderr, " {} — étudiant ignoré", e.what());
            }
        }

        // 3. Relevés individuels et classement
        for (const uin::Etudiant& e : promotion.etudiants()) {
            afficherReleve(e, responsable, agent);
        }
        afficherClassement(promotion, responsable);

        std::vector<const uin::Personne*> annuaire{&responsable, &agent};
        for (const uin::Etudiant& e : promotion.etudiants()) {
            annuaire.push_back(&e);
        }
        afficherAnnuaire(annuaire);
    } catch (const uin::SaisieInterrompue& e) {
        std::println(stderr, "\n{}", e.what());
        return 2; // code spécifique : saisie incomplète
    } catch (const uin::ErreurUIN& e) {
        std::println(stderr, "Erreur : {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::println(stderr, "Erreur inattendue : {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
