// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkMachineScript : LA MACHINE d'un langage de script, commune aux moteurs (Noge,
// Unkeny), sans rien d'un moteur (01/12/2026, scripts-communs ; Rodolf, « oui » à
// « un hôte de scripts commun à Noge et Unkeny »).
//
// Une machine sait cinq choses, les mêmes pour Lua, Python, AngelScript et C# :
//   - recevoir des fonctions NATIVES (le moteur les écrit une fois, en NkValeur) ;
//   - CHARGER un texte source qui déclare des classes ;
//   - CRÉER une instance d'une classe par son nom, et la LIBÉRER ;
//   - APPELER une méthode d'une instance PAR SON NOM, avec des NkValeur (absente :
//     rien ne se passe, ce n'est pas une erreur) ;
//   - dire sa dernière ERREUR, en texte.
// Le moteur garde le reste : QUAND appeler quoi (son vocabulaire), et ce que font
// ses natives. Unkeny : Engine/Unkeny/src/Unkeny/Script/NkUnkenyScriptsTexte.*
// (les noms d'NkUnkenyVocabulaire.h, la table NkUnkHoteV1). Noge : ses hôtes
// (Engine/Noge/src/Noge/ECS/Scripting) s'appuient sur les fonctions de bas niveau
// des machines (NkMachineLua.h : ouvrir, appeler protégé).
//
// Les valeurs : réel, entier, booléen, texte, entité (un entier opaque du moteur),
// vec2. Un texte reçu n'est valide que pendant l'appel.
// Une machine n'est PAS multi-fils : un seul fil l'appelle.
// Notre code : aucun std::, zéro avertissement.
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h" // (10/12/2026, nkora-lua-7) le texte rendu (AppelerAvecValeur)

namespace nkentseu {
	namespace scripting {

		enum class NkGenreValeur : uint8 { NK_RIEN = 0, NK_REEL, NK_ENTIER, NK_BOOLEEN, NK_TEXTE, NK_ENTITE, NK_VEC2 };

		/// Une valeur échangée entre le moteur et un script. Un entier reçu d'un script remplit AUSSI `entite`
		/// (le moteur lit ce qu'il attend : `x` pour un nombre, `entite` pour une entité).
		struct NkValeur {
				NkGenreValeur genre = NkGenreValeur::NK_RIEN;
				float64 x = 0.0; ///< réel, entier, booléen (0 ou 1), vec2.x
				float64 y = 0.0; ///< vec2.y
				uint64 entite = 0u;
				const char *texte = nullptr;

				static NkValeur Reel(float64 v) noexcept;
				static NkValeur Entier(int64 v) noexcept;
				static NkValeur Booleen(bool v) noexcept;
				static NkValeur Texte(const char *t) noexcept;
				static NkValeur Entite(uint64 e) noexcept;
				static NkValeur Vec2(float64 vx, float64 vy) noexcept;
				[[nodiscard]] bool EstVrai() const noexcept {
					return genre == NkGenreValeur::NK_TEXTE ? (texte != nullptr && texte[0] != '\0') : (x != 0.0 || entite != 0u);
				}
		};

		/// Une fonction NATIVE : lit `args`, écrit `resultat` (NK_RIEN : rien à rendre). false : une erreur, que la
		/// machine lève dans le script (le texte : `resultat.texte` s'il est posé).
		using NkFonctionNative = bool (*)(void *donnees, const NkValeur *args, uint32 nbArgs, NkValeur &resultat);

		struct NkNative {
				const char *nom = nullptr;
				NkFonctionNative fonction = nullptr;
				void *donnees = nullptr;
		};

		enum class NkAppel : int8 { NK_ERREUR = -1, NK_ABSENTE = 0, NK_FAITE = 1 };

		class NkMachineScript {
			public:
				static constexpr uint32 kTailleErreur = 512u;
				/// (06/12/2026, ukblob-langages-2) 96 -> 160 : la table d'Unkeny en compte 100 ; au-dela du plafond, une
				/// native est ignoree EN SILENCE (Unkeny.DrawCircle valait nil).
				/// (14/12/2026, nkora-vitesse-4) 160 -> 192 : la table d'Unkeny en compte 156 avec les mineures 31 et 32 de l'ABI
				/// (données du joueur, préchargement), et la 33 arrive. Coût : 32 places de NkNative (24 octets) par machine Lua,
				/// AngelScript, C# et Python, et 32 relais de plus dans la table de PocketPy (TableNativesPy).
				// static constexpr uint32 kMaxNatives = 160u; (avant le 14/12/2026)
				static constexpr uint32 kMaxNatives = 192u;

				virtual ~NkMachineScript() noexcept = default;

				/// « lua », « py », « as », « cs ».
				[[nodiscard]] virtual const char *Langage() const noexcept = 0;
				/// Faux : la machine n'a pas pu naître (DerniereErreur dit pourquoi).
				[[nodiscard]] virtual bool Prete() const noexcept = 0;

				/// Pose les natives dans le module `module` (Lua : une table globale ; Python : un module), et la
				/// fonction `declarer` (« Script ») qui DÉCLARE une classe là où le langage en a besoin (Lua :
				/// `local Porte = unkeny.Script("Porte")`). À appeler avant Charger.
				virtual bool PoserNatives(const char *module, const char *declarer, const NkNative *natives,
										  uint32 nombre) noexcept = 0;
				/// Exécute `source` : ses classes deviennent connues. `nomSection` nomme le texte dans les erreurs.
				virtual bool Charger(const char *nomSection, const char *source) noexcept = 0;
				[[nodiscard]] virtual bool ConnaitClasse(const char *classe) const noexcept = 0;
				/// Une instance de `classe` ; nul : inconnue ou son constructeur a échoué (DerniereErreur).
				virtual void *Creer(const char *classe) noexcept = 0;
				virtual void Liberer(void *instance) noexcept = 0;
				/// Appelle `methode` de `instance` ; NK_ABSENTE si la classe ne l'a pas.
				virtual NkAppel Appeler(void *instance, const char *methode, const NkValeur *args,
										uint32 nombre) noexcept = 0;
				/// @brief (10/12/2026, nkora-lua-7) Appelle `methode` comme Appeler, et rend dans `sortie` la VALEUR que la
				///        méthode rend (le Blueprint lit ainsi une valeur calculée par un script Lua, Python, AngelScript ou
				///        C#). NK_RIEN : la méthode ne rend rien, ou un genre que NkValeur ne dit pas (une table, un objet).
				///        Un texte rendu est COPIÉ par la machine : valide jusqu'à son prochain AppelerAvecValeur.
				///        Par défaut (une machine qui ne sait pas lire le retour) : Appeler, et NK_RIEN.
				///        Contre-épreuve : NK_WS_MUTATION=av_valeur_muette (toujours NK_RIEN : l'état d'avant).
				virtual NkAppel AppelerAvecValeur(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
												  NkValeur &sortie) noexcept {
					sortie = NkValeur();
					return Appeler(instance, methode, args, nombre);
				}

				[[nodiscard]] const char *DerniereErreur() const noexcept {
					return mErreur;
				}
				/// @brief (02/12/2026, scripts-communs-12) La LIGNE du script qui appelle la native en cours (1 = la
				///        première) ; 0 : aucune, ou une machine qui ne sait pas la dire. L'hôte la met dans un refus
				///        nommé (Unkeny : Send vers une cible introuvable). Lua et AngelScript la disent.
				[[nodiscard]] virtual int32 LigneCourante() const noexcept {
					return 0;
				}

			protected:
				void NoterErreur(const char *texte) noexcept;
				/// @brief (07/12/2026, ukblob-langages-8) LE PLAFOND DES NATIVES, BRUYANT. Chaque PoserNatives l'appelle
				///        AVANT de poser quoi que ce soit : faux (et DerniereErreur nomme la premiere native qui n'aurait pas
				///        existe, le nombre demande et le plafond) si les `nombre` natives valides (nom et fonction non nuls)
				///        ne tiennent pas dans kMaxNatives apres les `dejaPosees`. La machine n'en pose alors AUCUNE : un
				///        langage a moitie branche ne se fait pas passer pour un langage complet. Avant, les natives
				///        au-dela etaient ignorees en silence (Unkeny.DrawCircle valait nil, ukblob-langages-2).
				///        Contre-epreuve : NK_WS_MUTATION=natives_plafond_muet (toujours vrai : l'ancien silence).
				bool AccepterNatives(const char *module, const NkNative *natives, uint32 nombre, uint32 dejaPosees) noexcept;
				/// @brief (10/12/2026, nkora-lua-7) La valeur RENDUE par une méthode (AppelerAvecValeur), gardée par la
				///        machine : un texte est copié dans mTexteRendu (le texte du script meurt avec sa pile). Sous la
				///        mutation av_valeur_muette : NK_RIEN.
				NkValeur GarderRendu(const NkValeur &v) noexcept;
				char mErreur[kTailleErreur] = {};
				NkString mTexteRendu; ///< (nkora-lua-7) le texte rendu par le dernier AppelerAvecValeur
		};

		/// Une machine du langage `langage` (« lua »... ; aussi l'extension d'un fichier : « .lua », « .py »).
		/// nul : langage inconnu, ou absent de cette construction.
		NkMachineScript *NkCreerMachine(const char *langage) noexcept;
		void NkDetruireMachine(NkMachineScript *machine) noexcept;
		/// Le langage d'un nom de script : « lua:Porte » ou « Contenu/Scripts/Porte.lua » -> « lua » ; nul sinon.
		const char *NkLangageDuNom(const char *nom) noexcept;

		/// @brief (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS : la classe PARENTE que `source` donne à
		///        `classe`, écrite à la manière du langage : Python « class Classe(Parent): », C# et AngelScript
		///        « class Classe : Parent ». Lua n'écrit pas de parent dans la déclaration (une métatable, posée par le
		///        script : `setmetatable(Classe, {__index = Unkeny.Class("Parent")})`) : toujours faux.
		/// @param source le texte du script.
		/// @param classe le nom de la classe cherchée (le mot entier : « Porte » ne prend pas « PorteBase »).
		/// @param langage « py », « cs », « as » (ou « lua »).
		/// @param parent reçoit le nom du parent (terminé par un zéro).
		/// @param taille la place de `parent`.
		/// @return vrai : un parent écrit par le script. Faux : aucun, ou la BASE DU MOTEUR (un nom qualifié,
		///         « Unkeny.Script », « Unkeny::Script », ou « Script » seul), ou un nom trop long.
		bool NkParentDeClasse(const char *source, const char *classe, const char *langage, char *parent, uint32 taille) noexcept;

		/// @brief Le nom de CLASSE d'une section : « Contenu/Scripts/Porte.lua » -> « Porte » ; « lua:Porte » -> « Porte ».
		void NkClasseDeSection(const char *section, char *classe, uint32 taille) noexcept;

	} // namespace scripting
} // namespace nkentseu
