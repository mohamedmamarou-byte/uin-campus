#include "uincampus/uincampus.hpp"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <print>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Options de la ligne de commande (chapitres 5, 6 et 20)
// ---------------------------------------------------------------------------

enum class Suite { Continuer, Terminer, Erreur };

struct Options {
    Suite suite{Suite::Continuer};
    std::optional<std::filesystem::path> donnees;
    std::optional<std::filesystem::path> exportCsv;
};

void afficherAide()
{
    std::println("Usage : uin-campus [--version] [--aide] [--donnees FICHIER.json] "
                 "[--export-csv FICHIER.csv]");
    std::println("  --version                 affiche la version et les informations de construction");
    std::println("  --aide                    affiche cette aide");
    std::println("  --donnees FICHIER         charge les données si le fichier existe, sinon les saisit ;");
    std::println("                            dans les deux cas, les sauvegarde dans ce fichier à la fin");
    std::println("  --export-csv FICHIER      exporte les notes au format CSV (tableur)");
}

[[nodiscard]] Options traiterOptions(std::span<char*> arguments)
{
    Options options;
    for (std::size_t i{1}; i < arguments.size(); ++i) {
        const std::string_view option = arguments[i];
        if (option == "--version") {
            std::println("{}", uin::informationsConstruction());
            options.suite = Suite::Terminer;
            return options;
        }
        if (option == "--aide") {
            afficherAide();
            options.suite = Suite::Terminer;
            return options;
        }
        if (option == "--donnees" || option == "--export-csv") {
            if (i + 1 >= arguments.size()) {
                std::println(stderr, "L'option {} attend un chemin de fichier", option);
                options.suite = Suite::Erreur;
                return options;
            }
            std::filesystem::path chemin{arguments[++i]};
            (option == "--donnees" ? options.donnees : options.exportCsv) = std::move(chemin);
            continue;
        }
        std::println(stderr, "Option inconnue : {}", option);
        afficherAide();
        options.suite = Suite::Erreur;
        return options;
    }
    return options;
}

// ---------------------------------------------------------------------------
// Affichages
// ---------------------------------------------------------------------------

/// Affiche le rôle et le nom d'un signataire, quel que soit son type de personne
/// (liaison dynamique : le titre de l'enseignant apparaît grâce à nomComplet() virtuelle).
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
    std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}", "Code", "Intitulé", "Coef", "Crédits",
                 "Note", "Statut");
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

/// Statistiques de chaque UE du semestre sur l'ensemble de la promotion.
void afficherStatistiquesParUE(const uin::Promotion& promotion, const uin::Semestre& semestre)
{
    std::println("\n{:=<72}", "");
    std::println("Statistiques par UE");
    std::println("{:=<72}", "");
    std::println("{:<8} {:>4} {:>7} {:>7} {:>7} {:>11} {:>9}", "UE", "Nb", "Min", "Max", "Moy.",
                 "Écart-type", "Validées");
    for (const auto& ueSemestre : semestre.ues()) {
        std::vector<double> notes;
        for (const uin::Etudiant& e : promotion.etudiants()) {
            for (const auto& [ue, note] : e.resultats()) {
                if (ue->code() == ueSemestre->code()) {
                    notes.push_back(note.valeur());
                }
            }
        }
        if (notes.empty()) {
            std::println("{:<8} {:>4}", ueSemestre->code(), 0);
            continue;
        }
        const auto [mini, maxi, moy, ecartType] = uin::calculerStatistiques(notes);
        std::println("{:<8} {:>4} {:>7.2f} {:>7.2f} {:>7.2f} {:>11.2f} {:>9}", ueSemestre->code(),
                     notes.size(), mini, maxi, moy, ecartType, uin::compterValidees(notes));
    }
}

/// Histogramme horizontal des mentions obtenues (moyenne générale de chaque étudiant).
void afficherRepartitionMentions(const uin::Promotion& promotion)
{
    std::array<int, 5> repartition{};
    for (const uin::Etudiant& e : promotion.etudiants()) {
        if (e.aDesResultats()) {
            ++repartition[static_cast<std::size_t>(e.mention())];
        }
    }
    std::println("\nRépartition par mention");
    for (std::size_t i{0}; i < repartition.size(); ++i) {
        std::println("{:<12} {} ({})", static_cast<uin::Mention>(i),
                     std::string(static_cast<std::size_t>(repartition[i]), '*'), repartition[i]);
    }
}

void afficherAdmis(const uin::Promotion& promotion)
{
    int total{0};
    std::vector<const uin::Etudiant*> admis;
    for (const uin::Etudiant& e : promotion.etudiants()) {
        if (!e.aDesResultats()) {
            continue;
        }
        ++total;
        if (uin::arrondir(e.moyenne()) >= uin::seuilValidation) {
            admis.push_back(&e);
        }
    }
    std::println("\nAdmis : {} / {}", admis.size(), total);
    for (const uin::Etudiant* e : admis) {
        std::println("  {} ({})", e->nomComplet(), e->matricule());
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

void afficherRapports(const uin::DonneesUIN& d)
{
    for (const uin::Etudiant& e : d.promotion.etudiants()) {
        afficherReleve(e, d.responsable, d.agent);
    }
    afficherClassement(d.promotion, d.responsable);
    afficherStatistiquesParUE(d.promotion, d.semestre);
    afficherRepartitionMentions(d.promotion);
    afficherAdmis(d.promotion);

    // L'annuaire contient des pointeurs observateurs : il ne possède rien.
    std::vector<const uin::Personne*> annuaire{&d.responsable, &d.agent};
    for (const uin::Etudiant& e : d.promotion.etudiants()) {
        annuaire.push_back(&e);
    }
    afficherAnnuaire(annuaire);
}

// ---------------------------------------------------------------------------
// Saisies
// ---------------------------------------------------------------------------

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

[[nodiscard]] std::unique_ptr<uin::ModeEvaluation> saisirModeEvaluation()
{
    std::println(
        " Mode d'évaluation : 1. Examen seul 2. Contrôle continu + examen 3. Moyenne de devoirs");
    uin::ParametresEvaluation p;
    switch (uin::lireEntier(" Choix (1 à 3) : ", 1, 3)) {
    case 1:
        p.type = uin::TypeEvaluation::ExamenSeul;
        break;
    case 2:
        p.type = uin::TypeEvaluation::ControleContinuEtExamen;
        p.poidsControleContinu =
            uin::lireEntier(" Poids du contrôle continu en % (10 à 90) : ", 10, 90) / 100.0;
        break;
    default:
        p.type = uin::TypeEvaluation::MoyenneDesDevoirs;
        p.nombreDevoirs = uin::lireEntier(" Nombre de devoirs (2 à 10) : ", 2, 10);
        break;
    }
    return uin::creerModeEvaluation(p);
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
            uin::lireNote(std::format("   {} — {} : ", ue.code(), evaluation.libelleEpreuve(k))));
    }
    return ue.noteFinale(epreuves); // loi de Déméter : l'UE délègue à son mode d'évaluation
}

[[nodiscard]] uin::DonneesUIN saisirDonnees()
{
    uin::Promotion promotion{uin::lireTexteNonVide("Nom de la promotion : ")};

    std::println("\nResponsable pédagogique");
    uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
    const uin::Grade grade = saisirGrade();
    uin::Enseignant responsable{std::move(etatCivilResponsable), grade,
                                uin::lireTexteNonVide(" Spécialité : ")};

    std::println("\nAgent de scolarité");
    uin::Administratif agent{saisirEtatCivil(), "Scolarité", uin::lireTexteNonVide(" Fonction : ")};

    // 1. Programme du semestre
    uin::Semestre semestre{uin::lireTexteNonVide("\nSemestre (ex. B2 Informatique — S3) : ")};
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

    // 2. Étudiants
    const int annee = uin::lireEntier("\nAnnée d'inscription (2000 à 2100) : ", 2000, 2100);
    uin::Matricule::Generateur generateur{annee};

    const int nbEtudiants = uin::lireEntier("Nombre d'étudiants (1 à 100) : ", 1, 100);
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
            promotion.inscrire(std::move(etudiant));
        } catch (const uin::ConflitDonnees& e) {
            std::println(stderr, " {} — étudiant ignoré", e.what());
        }
    }

    return uin::DonneesUIN{
        .semestre = std::move(semestre),
        .promotion = std::move(promotion),
        .responsable = std::move(responsable),
        .agent = std::move(agent),
        .generateur = generateur,
    };
}

} // namespace

int main(int argc, char* argv[])
{
    const Options options = traiterOptions(std::span{argv, static_cast<std::size_t>(argc)});
    if (options.suite == Suite::Terminer) {
        return EXIT_SUCCESS;
    }
    if (options.suite == Suite::Erreur) {
        return EXIT_FAILURE;
    }

    try {
        std::println("UIN-Campus {}\n", uin::version());

        const bool fichierExistant = options.donnees && std::filesystem::exists(*options.donnees);
        uin::DonneesUIN donnees = fichierExistant ? uin::charger(*options.donnees) : saisirDonnees();
        if (fichierExistant) {
            std::println("Données chargées depuis {}", options.donnees->string());
        }

        afficherRapports(donnees);

        if (options.donnees) {
            uin::sauvegarder(donnees, *options.donnees);
            std::println("\nDonnées sauvegardées dans {}", options.donnees->string());
        }
        if (options.exportCsv) {
            uin::exporterNotesCsv(donnees.promotion, *options.exportCsv);
            std::println("Notes exportées dans {}", options.exportCsv->string());
        }
    } catch (const uin::SaisieInterrompue& e) {
        std::println(stderr, "\n{}", e.what());
        return 2; // code spécifique : saisie incomplète
    } catch (const uin::ErreurUIN& e) { // dont FormatInvalide et ErreurFichier
        std::println(stderr, "Erreur : {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::println(stderr, "Erreur inattendue : {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
