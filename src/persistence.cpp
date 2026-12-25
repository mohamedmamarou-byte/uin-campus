#include "uincampus/persistence.hpp"

#include "uincampus/erreurs.hpp"
#include "uincampus/evaluation.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace uin {

namespace {

using json = nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view identifiantFormat = "uin-campus";

// ---------------------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------------------

/// Écriture sûre : fichier temporaire, vérification, renommage.
void ecrireFichier(const fs::path& chemin, std::string_view contenu)
{
    fs::path temporaire = chemin;
    temporaire += ".tmp";
    {
        std::ofstream flux{temporaire, std::ios::binary};
        if (!flux) {
            throw ErreurFichier{std::format("Impossible de créer {}", temporaire.string())};
        }
        flux << contenu;
        flux.close();
        if (!flux) {
            throw ErreurFichier{std::format("Échec de l'écriture de {}", temporaire.string())};
        }
    }
    std::error_code ec;
    fs::rename(temporaire, chemin, ec);
    if (ec) {
        fs::remove(temporaire, ec);
        throw ErreurFichier{std::format("Impossible de remplacer {}", chemin.string())};
    }
}

/// Instant présent en UTC, au format ISO 8601.
std::string horodatage()
{
    const auto maintenant = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    return std::format("{:%Y-%m-%dT%H:%M:%SZ}", maintenant);
}

std::string_view versTexte(TypeEvaluation type)
{
    switch (type) {
    case TypeEvaluation::ExamenSeul:              return "examen-seul";
    case TypeEvaluation::ControleContinuEtExamen: return "controle-continu-examen";
    case TypeEvaluation::MoyenneDesDevoirs:       return "moyenne-devoirs";
    }
    return "inconnu";
}

TypeEvaluation typeDepuisTexte(std::string_view texte)
{
    if (texte == "examen-seul")             { return TypeEvaluation::ExamenSeul; }
    if (texte == "controle-continu-examen") { return TypeEvaluation::ControleContinuEtExamen; }
    if (texte == "moyenne-devoirs")         { return TypeEvaluation::MoyenneDesDevoirs; }
    throw FormatInvalide{std::format("Mode d'évaluation inconnu : « {} »", texte)};
}

// ---------------------------------------------------------------------------
// Écriture : objets → JSON (interfaces publiques seulement)
// ---------------------------------------------------------------------------

json versJson(const UE& ue)
{
    const ParametresEvaluation p = ue.evaluation().parametres();
    json evaluation{{"type", std::string{versTexte(p.type)}}};
    if (p.type == TypeEvaluation::ControleContinuEtExamen) {
        evaluation["poidsControleContinu"] = p.poidsControleContinu;
    }
    if (p.type == TypeEvaluation::MoyenneDesDevoirs) {
        evaluation["nombreDevoirs"] = p.nombreDevoirs;
    }
    return {
        {"code", ue.code()},
        {"intitule", ue.intitule()},
        {"credits", ue.credits()},
        {"coefficient", ue.coefficient()},
        {"evaluation", std::move(evaluation)},
    };
}

json versJson(const Etudiant& e)
{
    json resultats = json::array();
    for (const auto& [ue, note] : e.resultats()) {
        resultats.push_back({{"ue", ue->code()}, {"note", note.valeur()}});
    }
    return {
        {"matricule", e.matricule().texte()},
        {"nom", e.nom()},
        {"prenom", e.prenom()},
        {"resultats", std::move(resultats)},
    };
}

json versJson(const Enseignant& e)
{
    return {
        {"nom", e.nom()},
        {"prenom", e.prenom()},
        {"grade", std::to_underlying(e.grade())},
        {"specialite", e.specialite()},
    };
}

json versJson(const Administratif& a)
{
    return {{"nom", a.nom()}, {"prenom", a.prenom()}, {"service", a.service()},
            {"fonction", a.fonction()}};
}

json versJson(const DonneesUIN& d)
{
    json ues = json::array();
    for (const auto& ue : d.semestre.ues()) {
        ues.push_back(versJson(*ue));
    }
    json etudiants = json::array();
    for (const Etudiant& e : d.promotion.etudiants()) {
        etudiants.push_back(versJson(e));
    }
    return {
        {"format", std::string{identifiantFormat}},
        {"version", versionFormat},
        {"exporteLe", horodatage()},
        {"semestre", {{"libelle", d.semestre.libelle()}, {"ues", std::move(ues)}}},
        {"promotion", {{"nom", d.promotion.nom()}, {"etudiants", std::move(etudiants)}}},
        {"responsable", versJson(d.responsable)},
        {"agent", versJson(d.agent)},
        {"generateurMatricules",
         {{"annee", d.generateur.annee()}, {"dernierNumero", d.generateur.dernierNumero()}}},
    };
}

// ---------------------------------------------------------------------------
// Lecture : JSON → objets, reconstruits par leurs constructeurs (qui valident)
// ---------------------------------------------------------------------------

UE ueDepuisJson(const json& j)
{
    const json& ev = j.at("evaluation");
    ParametresEvaluation p{.type = typeDepuisTexte(ev.at("type").get<std::string>())};
    if (p.type == TypeEvaluation::ControleContinuEtExamen) {
        p.poidsControleContinu = ev.at("poidsControleContinu").get<double>();
    }
    if (p.type == TypeEvaluation::MoyenneDesDevoirs) {
        p.nombreDevoirs = ev.at("nombreDevoirs").get<int>();
    }
    return UE{j.at("code").get<std::string>(), j.at("intitule").get<std::string>(),
              j.at("credits").get<int>(), j.at("coefficient").get<double>(),
              creerModeEvaluation(p)};
}

Etudiant etudiantDepuisJson(const json& j, const Semestre& semestre)
{
    Etudiant etudiant{{
        .matricule = Matricule{j.at("matricule").get<std::string>()},
        .nom = j.at("nom").get<std::string>(),
        .prenom = j.at("prenom").get<std::string>(),
    }};
    for (const json& r : j.at("resultats")) {
        const std::string code = r.at("ue").get<std::string>();
        auto ue = semestre.chercher(code);
        if (!ue) {
            throw FormatInvalide{
                std::format("Étudiant {} : UE inconnue « {} »", etudiant.matricule(), code)};
        }
        etudiant.enregistrerResultat(std::move(ue), Note{r.at("note").get<double>()});
    }
    return etudiant;
}

Enseignant enseignantDepuisJson(const json& j)
{
    const int grade = j.at("grade").get<int>();
    if (grade < 0 || grade > std::to_underlying(Grade::Professeur)) {
        throw FormatInvalide{std::format("Grade inconnu : {}", grade)};
    }
    return Enseignant{
        {.nom = j.at("nom").get<std::string>(), .prenom = j.at("prenom").get<std::string>()},
        static_cast<Grade>(grade), j.at("specialite").get<std::string>()};
}

Administratif administratifDepuisJson(const json& j)
{
    return Administratif{
        {.nom = j.at("nom").get<std::string>(), .prenom = j.at("prenom").get<std::string>()},
        j.at("service").get<std::string>(), j.at("fonction").get<std::string>()};
}

DonneesUIN donneesDepuisJson(const json& j)
{
    if (j.at("format").get<std::string>() != identifiantFormat) {
        throw FormatInvalide{"Ce fichier n'est pas un fichier UIN-Campus"};
    }
    if (const int version = j.at("version").get<int>(); version != versionFormat) {
        throw FormatInvalide{std::format("Version de format non prise en charge : {}", version)};
    }

    const json& js = j.at("semestre");
    Semestre semestre{js.at("libelle").get<std::string>()};
    for (const json& ue : js.at("ues")) {
        semestre.ajouterUE(ueDepuisJson(ue));
    }

    const json& jp = j.at("promotion");
    Promotion promotion{jp.at("nom").get<std::string>()};
    for (const json& e : jp.at("etudiants")) {
        promotion.inscrire(etudiantDepuisJson(e, semestre));
    }

    const json& jg = j.at("generateurMatricules");
    Matricule::Generateur generateur{jg.at("annee").get<int>(), jg.at("dernierNumero").get<int>()};
    const bool incoherent =
        std::ranges::any_of(promotion.etudiants(), [&generateur](const Etudiant& e) {
            return e.matricule().annee() == generateur.annee() &&
                   e.matricule().numero() > generateur.dernierNumero();
        });
    if (incoherent) {
        throw FormatInvalide{"Générateur de matricules en retard sur les étudiants enregistrés"};
    }

    return DonneesUIN{
        .semestre = std::move(semestre),
        .promotion = std::move(promotion),
        .responsable = enseignantDepuisJson(j.at("responsable")),
        .agent = administratifDepuisJson(j.at("agent")),
        .generateur = generateur,
    };
}

// ---------------------------------------------------------------------------
// CSV
// ---------------------------------------------------------------------------

std::string champCsv(std::string_view texte)
{
    if (texte.find_first_of(";\"\r\n") == std::string_view::npos) {
        return std::string{texte};
    }
    std::string resultat{"\""};
    for (char c : texte) {
        if (c == '"') {
            resultat += '"';
        }
        resultat += c;
    }
    resultat += '"';
    return resultat;
}

std::string reelCsv(double valeur)
{
    std::string texte = std::format("{:.2f}", valeur);
    std::ranges::replace(texte, '.', ',');
    return texte;
}

} // namespace

// ---------------------------------------------------------------------------
// Interface publique
// ---------------------------------------------------------------------------

void sauvegarder(const DonneesUIN& donnees, const std::filesystem::path& chemin)
{
    ecrireFichier(chemin, versJson(donnees).dump(2) + "\n");
}

DonneesUIN charger(const std::filesystem::path& chemin)
{
    std::ifstream flux{chemin, std::ios::binary};
    if (!flux) {
        throw FormatInvalide{std::format("Impossible d'ouvrir {}", chemin.string())};
    }
    try {
        return donneesDepuisJson(json::parse(flux));
    } catch (const json::exception& e) { // syntaxe, champ absent, mauvais type
        throw FormatInvalide{
            std::format("{} : fichier JSON invalide ({})", chemin.string(), e.what())};
    } catch (const std::invalid_argument& e) { // invariant violé : note hors barème, matricule…
        throw FormatInvalide{std::format("{} : donnée invalide ({})", chemin.string(), e.what())};
    } catch (const ConflitDonnees& e) { // doublon dans le fichier
        throw FormatInvalide{std::format("{} : {}", chemin.string(), e.what())};
    }
}

void exporterNotesCsv(const Promotion& promotion, const std::filesystem::path& chemin)
{
    std::string contenu{"\xEF\xBB\xBF"}; // BOM : Excel reconnaît l'UTF-8
    contenu += "matricule;nom;prenom;ue;note\n";
    for (const Etudiant& e : promotion.etudiants()) {
        for (const auto& [ue, note] : e.resultats()) {
            contenu += std::format("{};{};{};{};{}\n", champCsv(e.matricule().texte()),
                                   champCsv(e.nom()), champCsv(e.prenom()), champCsv(ue->code()),
                                   reelCsv(note.valeur()));
        }
    }
    ecrireFichier(chemin, contenu);
}

} // namespace uin
