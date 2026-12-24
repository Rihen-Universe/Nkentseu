// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkScriptMachine : LA MACHINE d'un langage de script, commune aux moteurs (Noge,
// Unkeny), sans rien d'un moteur (01/12/2026, scripts-communs ; Rodolf, « oui » à
// « un hôte de scripts commun à Noge et Unkeny »).
//
// Une machine sait cinq choses, les mêmes pour Lua, Python, AngelScript et C# :
//   - recevoir des fonctions NATIVES (le moteur les écrit une fois, en NkValue) ;
//   - CHARGER un texte source qui déclare des classes ;
//   - CRÉER une instance d'une classe par son nom, et la LIBÉRER ;
//   - APPELER une méthode d'une instance PAR SON NOM, avec des NkValue (absente :
//     rien ne se passe, ce n'est pas une erreur) ;
//   - dire sa dernière ERREUR, en texte.
// Le moteur garde le reste : QUAND appeler quoi (son vocabulaire), et ce que font
// ses natives. Unkeny : Engine/Unkeny/src/Unkeny/Script/NkUnkenyScriptsTexte.*
// (les noms d'NkUnkenyVocabulaire.h, la table NkUnkHoteV1). Noge : ses hôtes
// (Engine/Noge/src/Noge/ECS/Scripting) s'appuient sur les fonctions de bas niveau
// des machines (NkLuaMachine.h : ouvrir, appeler protégé).
//
// Les valeurs : réel, entier, booléen, texte, entité (un entier opaque du moteur),
// vec2. Un texte reçu n'est valide que pendant l'appel.
// Une machine n'est PAS multi-fils : un seul fil l'appelle.
// Notre code : aucun std::, zéro avertissement.
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h" // (10/12/2026, nkora-lua-7) le texte rendu (CallWithValue)

namespace nkentseu {
	namespace scripting {

		enum class NkValueKind : uint8 { NK_ValueKind_None = 0, NK_ValueKind_Real, NK_ValueKind_Integer, NK_ValueKind_Boolean, NK_ValueKind_Text, NK_ValueKind_Entity, NK_ValueKind_Vec_2 };

		/// Une valeur échangée entre le moteur et un script. Un entier reçu d'un script remplit AUSSI `entite`
		/// (le moteur lit ce qu'il attend : `x` pour un nombre, `entite` pour une entité).
		struct NkValue {
				NkValueKind kind = NkValueKind::NK_ValueKind_None;
				float64 x = 0.0; ///< réel, entier, booléen (0 ou 1), vec2.x
				float64 y = 0.0; ///< vec2.y
				uint64 entity = 0u;
				const char *text = nullptr;

				static NkValue Real(float64 v) noexcept;
				static NkValue Integer(int64 v) noexcept;
				static NkValue Boolean(bool v) noexcept;
				static NkValue Text(const char *t) noexcept;
				static NkValue Entity(uint64 e) noexcept;
				static NkValue Vec2(float64 vx, float64 vy) noexcept;
				[[nodiscard]] bool IsTrue() const noexcept {
					return kind == NkValueKind::NK_ValueKind_Text ? (text != nullptr && text[0] != '\0') : (x != 0.0 || entity != 0u);
				}
		};

		/// Une fonction NATIVE : lit `args`, écrit `resultat` (NK_ValueKind_None : rien à rendre). false : une erreur, que la
		/// machine lève dans le script (le texte : `resultat.texte` s'il est posé).
		using NkNativeFunction = bool (*)(void *data, const NkValue *args, uint32 argCount, NkValue &result);

		struct NkNative {
				const char *name = nullptr;
				NkNativeFunction function = nullptr;
				void *data = nullptr;
		};

		enum class NkCallResult : int8 { NK_CallResult_Error = -1, NK_CallResult_Missing = 0, NK_CallResult_Done = 1 };

		class NkScriptMachine {
			public:
				static constexpr uint32 kErrorSize = 512u;
				/// (06/12/2026, ukblob-langages-2) 96 -> 160 : la table d'Unkeny en compte 100 ; au-dela du plafond, une
				/// native est ignoree EN SILENCE (Unkeny.DrawCircle valait nil).
				/// (14/12/2026, nkora-vitesse-4) 160 -> 192 : la table d'Unkeny en compte 156 avec les mineures 31 et 32 de l'ABI
				/// (données du joueur, préchargement), et la 33 arrive. Coût : 32 places de NkNative (24 octets) par machine Lua,
				/// AngelScript, C# et Python, et 32 relais de plus dans la table de PocketPy (PyNativeTable).
				// static constexpr uint32 kMaxNatives = 160u; (avant le 14/12/2026)
				static constexpr uint32 kMaxNatives = 192u;

				virtual ~NkScriptMachine() noexcept = default;

				/// « lua », « py », « as », « cs ».
				[[nodiscard]] virtual const char *Language() const noexcept = 0;
				/// Faux : la machine n'a pas pu naître (LastError dit pourquoi).
				[[nodiscard]] virtual bool IsReady() const noexcept = 0;

				/// Pose les natives dans le module `module` (Lua : une table globale ; Python : un module), et la
				/// fonction `declarer` (« Script ») qui DÉCLARE une classe là où le langage en a besoin (Lua :
				/// `local Porte = unkeny.Script("Porte")`). À appeler avant Charger.
				virtual bool SetNatives(const char *module, const char *declare, const NkNative *natives,
										  uint32 count) noexcept = 0;
				/// Exécute `source` : ses classes deviennent connues. `nameSection` nomme le texte dans les erreurs.
				virtual bool Load(const char *nameSection, const char *source) noexcept = 0;
				[[nodiscard]] virtual bool HasClass(const char *className) const noexcept = 0;
				/// Une instance de `classe` ; nul : inconnue ou son constructeur a échoué (LastError).
				virtual void *Create(const char *className) noexcept = 0;
				virtual void Release(void *instance) noexcept = 0;
				/// Appelle `methode` de `instance` ; NK_CallResult_Missing si la classe ne l'a pas.
				virtual NkCallResult Call(void *instance, const char *method, const NkValue *args,
										uint32 count) noexcept = 0;
				/// @brief (10/12/2026, nkora-lua-7) Appelle `methode` comme Appeler, et rend dans `sortie` la VALEUR que la
				///        méthode rend (le Blueprint lit ainsi une valeur calculée par un script Lua, Python, AngelScript ou
				///        C#). NK_ValueKind_None : la méthode ne rend rien, ou un genre que NkValue ne dit pas (une table, un objet).
				///        Un texte rendu est COPIÉ par la machine : valide jusqu'à son prochain CallWithValue.
				///        Par défaut (une machine qui ne sait pas lire le retour) : Appeler, et NK_ValueKind_None.
				///        Contre-épreuve : NK_WS_MUTATION=av_valeur_muette (toujours NK_ValueKind_None : l'état d'avant).
				virtual NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args, uint32 count,
												  NkValue &output) noexcept {
					output = NkValue();
					return Call(instance, method, args, count);
				}

				[[nodiscard]] const char *LastError() const noexcept {
					return mError;
				}
				/// @brief (02/12/2026, scripts-communs-12) La LIGNE du script qui appelle la native en cours (1 = la
				///        première) ; 0 : aucune, ou une machine qui ne sait pas la dire. L'hôte la met dans un refus
				///        nommé (Unkeny : Send vers une cible introuvable). Lua et AngelScript la disent.
				[[nodiscard]] virtual int32 CurrentLine() const noexcept {
					return 0;
				}

			protected:
				void SetError(const char *text) noexcept;
				/// @brief (07/12/2026, ukblob-langages-8) LE PLAFOND DES NATIVES, BRUYANT. Chaque SetNatives l'appelle
				///        AVANT de poser quoi que ce soit : faux (et LastError nomme la premiere native qui n'aurait pas
				///        existe, le nombre demande et le plafond) si les `nombre` natives valides (nom et fonction non nuls)
				///        ne tiennent pas dans kMaxNatives apres les `alreadySet`. La machine n'en pose alors AUCUNE : un
				///        langage a moitie branche ne se fait pas passer pour un langage complet. Avant, les natives
				///        au-dela etaient ignorees en silence (Unkeny.DrawCircle valait nil, ukblob-langages-2).
				///        Contre-epreuve : NK_WS_MUTATION=natives_plafond_muet (toujours vrai : l'ancien silence).
				bool AcceptNatives(const char *module, const NkNative *natives, uint32 count, uint32 alreadySet) noexcept;
				/// @brief (10/12/2026, nkora-lua-7) La valeur RENDUE par une méthode (CallWithValue), gardée par la
				///        machine : un texte est copié dans mReturnedText (le texte du script meurt avec sa pile). Sous la
				///        mutation av_valeur_muette : NK_ValueKind_None.
				NkValue KeepReturnedValue(const NkValue &v) noexcept;
				char mError[kErrorSize] = {};
				NkString mReturnedText; ///< (nkora-lua-7) le texte rendu par le dernier CallWithValue
		};

		/// Une machine du langage `langage` (« lua »... ; aussi l'extension d'un fichier : « .lua », « .py »).
		/// nul : langage inconnu, ou absent de cette construction.
		NkScriptMachine *NkCreateMachine(const char *language) noexcept;
		void NkDestroyMachine(NkScriptMachine *machine) noexcept;
		/// Le langage d'un nom de script : « lua:Porte » ou « Contenu/Scripts/Porte.lua » -> « lua » ; nul sinon.
		const char *NkLanguageFromName(const char *name) noexcept;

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
		bool NkClassParent(const char *source, const char *className, const char *language, char *parent, uint32 size) noexcept;

		/// @brief Le nom de CLASSE d'une section : « Contenu/Scripts/Porte.lua » -> « Porte » ; « lua:Porte » -> « Porte ».
		void NkSectionClassName(const char *section, char *className, uint32 size) noexcept;

	} // namespace scripting
} // namespace nkentseu
