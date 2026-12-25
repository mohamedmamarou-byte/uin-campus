# Fichier de configuration généré dans le répertoire de construction
configure_file(config.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/uincampus/config.hpp
    @ONLY)

add_library(uincampus_core
    version.cpp
    regles.cpp
    saisie.cpp
    calculs.cpp
    note.cpp
    ue.cpp
    etudiant.cpp
    matricule.cpp
    promotion.cpp
    personne.cpp
    enseignant.cpp
    administratif.cpp
    evaluation.cpp
    semestre.cpp
    persistence.cpp)

add_library(uin::core ALIAS uincampus_core)

target_include_directories(uincampus_core
    PUBLIC ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)

target_compile_features(uincampus_core PUBLIC cxx_std_23)

# nlohmann/json est un détail d'implémentation de persistence.cpp : lien PRIVATE
target_link_libraries(uincampus_core
    PRIVATE uincampus_options nlohmann_json::nlohmann_json)
