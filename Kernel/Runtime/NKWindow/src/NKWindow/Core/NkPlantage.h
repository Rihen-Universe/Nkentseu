#pragma once

// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPlantage.h
// -----------------------------------------------------------------------------
// PREVENIR LA PERSONNE QUAND L'APPLICATION PLANTE (08/12/2026 : l'utilisateur doit etre signale
// lorsqu'une application ou un editeur plante).
//
// Un COMPAGNON est lance d'avance : le meme executable, avec `--nk-vigie`. Il attend la fin du processus
// et lit son code de sortie, donc il voit aussi ce qu'aucun filtre d'exception n'attrape (arret de securite,
// corruption du tas). Quand l'application connait son malheur (filtre d'exception, abort, corruption du
// tas), elle depose le code et l'adresse du contexte dans une section partagee, puis attend quelques
// secondes que le compagnon ait lu la pile de l'EXTERIEUR : le processus malade n'alloue rien.
//
// Le compagnon ecrit un rapport (dossier `Rihen\plantages` des donnees locales), PUIS ouvre une petite
// fenetre : application, heure, cause, et quatre boutons. Rien ne part par le reseau, aucun vidage memoire.
//
// REGLAGES (variables d'environnement)
//   NK_SANS_VIGIE=1          : rien du tout (retour arriere sans reconstruire).
//   NK_PLANTAGES_DOSSIER     : remplace le dossier des rapports ; autorise `--essai-plantage=...`.
//   NK_FENETRE_CACHEE=1      : sans NK_PLANTAGES_DOSSIER, `Activer` ne fait rien ; avec, aucune fenetre.
//
// Hors Windows : des replis vides (la prise en charge Linux viendra apres).
// =============================================================================

namespace nkentseu {

	// La section partagee entre l'application et son compagnon (interne : seul NkPlantage*.cpp la lit).
	// Types de base seulement : `long` est le LONG de Windows, `unsigned long long` son ULONGLONG.
	struct NkPlantagePartage {
			unsigned int magie;
			unsigned int pid;
			volatile long demande; // 1 : le processus malade a depose code et contexte
			volatile long fermeture; // 1 : l'application s'arrete deja
			volatile long finSession; // 1 : le systeme met fin a la session
			volatile long essai; // 1 : lance avec --essai-plantage (le filtre termine lui-meme le processus)
			unsigned int code;
			unsigned int fil;
			unsigned long long contexte; // adresse d'un CONTEXT dans le processus malade
			unsigned long long exception; // adresse d'un EXCEPTION_RECORD
			unsigned int dureeActiverUs;
			volatile long notesN;
			char nom[64];
			char version[32];
			wchar_t relance[512];
			wchar_t phrase[256]; // la phrase de fin de fenetre donnee par l'application (vide : phrase generale)
			wchar_t commande[1024];
			char notes[8][64];
	};

	/// Le corps du compagnon (NkPlantageVigie.cpp) : rend vrai si la ligne de commande est celle d'un compagnon.
	bool NkPlantageVigie(int *code);

	class NkPlantage {
		public:
			/// Au tout debut du point d'entree : vrai si ce processus EST le compagnon (`--nk-vigie`). Il a alors
			/// tout fait, `*code` est le code de sortie a rendre.
			static bool EstCompagnon(int *code);

			/// Lance le compagnon et installe la capture. `nom` et `version` figurent dans le rapport. Sans effet
			/// si NK_SANS_VIGIE=1, sous debogueur, ou en mode cache sans NK_PLANTAGES_DOSSIER. Lit aussi
			/// `--essai-plantage=nul|pile|tas|abort|fil|fastfail` (essais), seulement si NK_PLANTAGES_DOSSIER est posee.
			/// `phrase` (facultative) : la derniere phrase de la fenetre d'alerte, propre a l'application (255 caracteres
			/// au plus) ; sans elle, une phrase generale. Le noyau ne connait le nom d'aucune application.
			static void Activer(const char *nom, const char *version, const wchar_t *phrase = nullptr);

			/// Les arguments (apres le chemin de l'exe) avec lesquels [Rouvrir] relance l'application.
			/// A defaut, les arguments d'origine moins `--essai-plantage`.
			static void PoserRelance(const char *args);

			/// Un repere pour le rapport (littéral court, 63 caracteres au plus) : « scene ouverte »...
			static void Noter(const char *libelleConstant);

			/// L'application commence a s'arreter : un plantage ensuite donne un rapport, sans fenetre.
			static void FermetureEnCours();

			/// Le systeme met fin a la session : l'arret qui suit n'est pas un plantage.
			static void FinDeSession();
	};

} // namespace nkentseu
