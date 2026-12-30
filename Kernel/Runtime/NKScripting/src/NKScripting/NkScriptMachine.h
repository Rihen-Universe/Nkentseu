// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Description :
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
// (les noms d'NkUnkenyVocabulary.h, la table NkUnkHostV1). Noge : ses hôtes
// (Engine/Noge/src/Noge/ECS/Scripting) s'appuient sur les fonctions de bas niveau
// des machines (NkLuaMachine.h : ouvrir, appeler protégé).
//
// Les valeurs : réel, entier, booléen, texte, entité (un entier opaque du moteur),
// vec2. Un texte reçu n'est valide que pendant l'appel.
// Une machine n'est PAS multi-fils : un seul fil l'appelle.
// Notre code : aucun std::, zéro avertissement.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
/**
 * @file NkScriptMachine.h
 * @brief L'interface commune des machines de script (Lua, Python, AngelScript, C#), les valeurs échangées, et la
 *        fabrique NkCreateMachine.
 * @ingroup NKScripting
 */

#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h" // (10/12/2026) le texte rendu (CallWithValue)

namespace nkentseu {
	namespace scripting {

		/**
		 * @enum NkValueKind
		 * @brief Le genre d'une NkValue : rien, réel, entier, booléen, texte, entité du moteur, ou vec2.
		 * @ingroup NKScripting
		 */
		enum class NkValueKind : uint8 {
			NK_ValueKind_None = 0, ///< Aucune valeur.
			NK_ValueKind_Real, ///< Un nombre réel, dans `x`.
			NK_ValueKind_Integer, ///< Un entier, dans `x` (converti en réel) et dans `entity`.
			NK_ValueKind_Boolean, ///< Un booléen : `x` vaut 0 ou 1.
			NK_ValueKind_Text, ///< Un texte, dans `text`, non possédé.
			NK_ValueKind_Entity, ///< Une entité du moteur, dans `entity`.
			NK_ValueKind_Vec2 ///< Un vecteur à deux composantes, `x` et `y`.
		};

		/**
		 * @struct NkValue
		 * @brief Une valeur échangée entre le moteur et un script. Un entier reçu d'un script remplit AUSSI `entity`
		 * (le moteur lit ce qu'il attend : `x` pour un nombre, `entity` pour une entité).
		 * @note Un texte reçu n'est valide que pendant l'appel.
		 * @ingroup NKScripting
		 */
		struct NkValue {
				/** @brief Le genre de la valeur. */
				NkValueKind kind = NkValueKind::NK_ValueKind_None;
				/** @brief Le nombre : réel, entier, booléen (0 ou 1), ou la composante x d'un vec2. */
				float64 x = 0.0;
				/** @brief La composante y d'un vec2. */
				float64 y = 0.0;
				/** @brief L'entité du moteur, un entier opaque (un entier reçu d'un script la remplit aussi). */
				uint64 entity = 0u;
				/** @brief Le texte, non possédé : valide pendant l'appel seulement. */
				const char *text = nullptr;

				/**
				 * @fn Real
				 * @brief Fabrique une valeur réelle.
				 * @param v Le nombre.
				 * @return Une valeur de genre NK_ValueKind_Real, `x` = v.
				 */
				static NkValue Real(float64 v) noexcept;
				/**
				 * @fn Integer
				 * @brief Fabrique une valeur entière.
				 * @param v L'entier.
				 * @return Une valeur de genre NK_ValueKind_Integer : `x` = v converti en réel, et `entity` = v (un
				 * entier peut désigner une entité).
				 */
				static NkValue Integer(int64 v) noexcept;
				/**
				 * @fn Boolean
				 * @brief Fabrique un booléen.
				 * @param v Vrai ou faux.
				 * @return Une valeur de genre NK_ValueKind_Boolean, `x` = 1 ou 0.
				 */
				static NkValue Boolean(bool v) noexcept;
				/**
				 * @fn Text
				 * @brief Fabrique un texte, sans le copier.
				 * @param t Le texte (nul devient « »).
				 * @return Une valeur de genre NK_ValueKind_Text qui pointe sur `t`.
				 * @note Le texte n'est pas copié : il doit vivre aussi longtemps que la valeur.
				 */
				static NkValue Text(const char *t) noexcept;
				/**
				 * @fn Entity
				 * @brief Fabrique une entité du moteur (un entier opaque).
				 * @param e L'identifiant de l'entité.
				 * @return Une valeur de genre NK_ValueKind_Entity : `entity` = e, et `x` = e converti en réel.
				 */
				static NkValue Entity(uint64 e) noexcept;
				/**
				 * @fn Vec2
				 * @brief Fabrique un vec2.
				 * @param vx La composante x.
				 * @param vy La composante y.
				 * @return Une valeur de genre NK_ValueKind_Vec2, `x` = vx et `y` = vy.
				 */
				static NkValue Vec2(float64 vx, float64 vy) noexcept;

				/**
				 * @fn IsTrue
				 * @brief Dit si la valeur compte pour vraie.
				 * @return Pour un texte : non nul et non vide. Sinon : `x` non nul ou `entity` non nulle.
				 */
				[[nodiscard]] bool IsTrue() const noexcept {
					return kind == NkValueKind::NK_ValueKind_Text ? (text != nullptr && text[0] != '\0')
																  : (x != 0.0 || entity != 0u);
				}
		};

		/**
		 * @typedef NkNativeFunction
		 * @brief Une fonction NATIVE : lit `args`, écrit `result` (NK_ValueKind_None : rien à rendre). false : une
		 * erreur, que la machine lève dans le script (le texte : `result.text` s'il est posé).
		 * @ingroup NKScripting
		 */
		using NkNativeFunction = bool (*)(void *data, const NkValue *args, uint32 argCount, NkValue &result);

		/**
		 * @struct NkNative
		 * @brief Une native à poser dans une machine : son nom dans le script, sa fonction, et une donnée rendue à
		 *        chaque appel.
		 * @ingroup NKScripting
		 */
		struct NkNative {
				/** @brief Le nom de la native dans le script. */
				const char *name = nullptr;
				/** @brief La fonction appelée. */
				NkNativeFunction function = nullptr;
				/** @brief La donnée rendue à chaque appel, premier argument de la fonction (non possédée). */
				void *data = nullptr;
		};

		/**
		 * @enum NkCallResult
		 * @brief Le résultat d'un appel de méthode : erreur (-1), méthode absente (0), méthode faite (1).
		 * @note Une méthode absente n'est pas une erreur : le moteur appelle sans savoir ce que la classe déclare.
		 * @ingroup NKScripting
		 */
		enum class NkCallResult : int8 { NK_CallResult_Error = -1, NK_CallResult_Missing = 0, NK_CallResult_Done = 1 };

		/**
		 * @class NkScriptMachine
		 * @brief La machine d'un langage de script (Lua, Python, AngelScript, C#) : natives, chargement, instances,
		 *        appels par nom, dernière erreur.
		 * @note Une machine n'est pas multi-fils : un seul fil l'appelle.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKScripting/deux_langages.cpp (le même code pilote Lua et
		 * Python).
		 * @ingroup NKScripting
		 */
		class NkScriptMachine {
			public:
				/** @brief La place du texte de LastError, en octets. */
				static constexpr uint32 kErrorSize = 512u;
				// static constexpr uint32 kMaxNatives = 160u; (avant le 14/12/2026)
				/// @brief Le plafond des natives d'une machine : SetNatives refuse au-delà, en le disant.
				/// @note (06/12/2026) 96 -> 160 : la table d'Unkeny en compte 100 ; au-dela du plafond, une
				/// native est ignoree EN SILENCE (Unkeny.DrawCircle valait nil).
				/// @note (14/12/2026) 160 -> 192 : la table d'Unkeny en compte 156 avec les mineures 31 et 32 de l'ABI
				/// (données du joueur, préchargement), et la 33 arrive. Coût : 32 places de NkNative (24 octets) par
				/// machine Lua, AngelScript, C# et Python, et 32 relais de plus dans la table de PocketPy
				/// (NkPyNativeTable).
				static constexpr uint32 kMaxNatives = 192u;

				/// @brief Détruit la machine ; NkDestroyMachine passe par lui.
				virtual ~NkScriptMachine() noexcept = default;

				/**
				 * @fn Language
				 * @brief Le nom court du langage de la machine.
				 * @return « lua », « py », « as » ou « cs ».
				 */
				[[nodiscard]] virtual const char *Language() const noexcept = 0;
				/**
				 * @fn IsReady
				 * @brief Dit si la machine est née (son langage s'est ouvert).
				 * @return Faux : la machine n'a pas pu naître (LastError dit pourquoi).
				 */
				[[nodiscard]] virtual bool IsReady() const noexcept = 0;

				/**
				 * @fn SetNatives
				 * @brief Pose les natives dans le module `module` (Lua : une table globale ; Python : un module), et la
				 * fonction `declare` (« Script ») qui DÉCLARE une classe là où le langage en a besoin (Lua :
				 * `local Porte = unkeny.Script("Porte")`). À appeler avant Load.
				 * @param module Le nom du module (ou de la table) qui reçoit les natives.
				 * @param declare Le nom de la fonction qui déclare une classe (« Script »).
				 * @param natives Le tableau des natives ; la machine garde nom, fonction et donnée de chacune.
				 * @param count Le nombre de natives du tableau (au plus kMaxNatives).
				 * @return Faux : machine non née, module nul, ou plafond kMaxNatives dépassé (aucune native n'est alors
				 *         posée, et LastError nomme la première de trop).
				 */
				virtual bool SetNatives(const char *module, const char *declare, const NkNative *natives,
										uint32 count) noexcept = 0;
				/**
				 * @fn Load
				 * @brief Exécute `source` : ses classes deviennent connues. `nameSection` nomme le texte dans les
				 * erreurs.
				 * @param nameSection Le nom du texte, repris dans les messages d'erreur (souvent le chemin du fichier).
				 * @param source Le texte source, terminé par un zéro.
				 * @return Faux : une erreur de syntaxe ou d'exécution (LastError).
				 */
				virtual bool Load(const char *nameSection, const char *source) noexcept = 0;
				/**
				 * @fn HasClass
				 * @brief Dit si un texte chargé a déclaré cette classe.
				 * @param className Le nom de la classe.
				 * @return Vrai si la classe est connue de la machine.
				 */
				[[nodiscard]] virtual bool HasClass(const char *className) const noexcept = 0;
				/**
				 * @fn Create
				 * @brief Crée une instance de la classe `className`.
				 * @param className Le nom de la classe.
				 * @return L'instance, opaque, à rendre par Release ; nul : classe inconnue ou constructeur en échec
				 *         (LastError).
				 */
				virtual void *Create(const char *className) noexcept = 0;
				/**
				 * @fn Release
				 * @brief Libère une instance créée par Create.
				 * @param instance L'instance rendue par Create ; elle ne sert plus après l'appel.
				 */
				virtual void Release(void *instance) noexcept = 0;
				/**
				 * @fn Call
				 * @brief Appelle la méthode `method` de `instance`, par son nom.
				 * @param instance L'instance (rendue par Create).
				 * @param method Le nom de la méthode.
				 * @param args Les arguments (peut être nul si `count` vaut 0).
				 * @param count Le nombre d'arguments.
				 * @return NK_CallResult_Done : faite ; NK_CallResult_Missing : la classe ne l'a pas ;
				 * NK_CallResult_Error : une erreur du script (LastError).
				 */
				virtual NkCallResult Call(void *instance, const char *method, const NkValue *args,
										  uint32 count) noexcept = 0;

				/**
				 * @fn CallWithValue
				 * @brief (10/12/2026) Appelle `method` comme Call, et rend dans `output` la VALEUR que la
				 *        méthode rend (le Blueprint lit ainsi une valeur calculée par un script Lua, Python,
				 * AngelScript ou C#). NK_ValueKind_None : la méthode ne rend rien, ou un genre que NkValue ne dit pas
				 * (une table, un objet). Un texte rendu est COPIÉ par la machine : valide jusqu'à son prochain
				 * CallWithValue. Par défaut (une machine qui ne sait pas lire le retour) : Call, et NK_ValueKind_None.
				 *        Contre-épreuve : NK_WS_MUTATION=av_valeur_muette (toujours NK_ValueKind_None : l'état
				 * d'avant).
				 * @param instance L'instance (rendue par Create).
				 * @param method Le nom de la méthode.
				 * @param args Les arguments (peut être nul si `count` vaut 0).
				 * @param count Le nombre d'arguments.
				 * @param output Reçoit la valeur rendue (NK_ValueKind_None si aucune).
				 * @return Comme Call : faite, absente ou erreur.
				 */
				virtual NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args,
												   uint32 count, NkValue &output) noexcept {
					output = NkValue();
					return Call(instance, method, args, count);
				}

				/**
				 * @fn LastError
				 * @brief La dernière erreur de la machine, en texte.
				 * @return Un texte gardé par la machine (vide si aucune erreur), au plus kErrorSize octets.
				 */
				[[nodiscard]] const char *LastError() const noexcept {
					return mError;
				}

				/**
				 * @fn CurrentLine
				 * @brief (02/12/2026) La LIGNE du script qui appelle la native en cours (1 = la
				 *        première) ; 0 : aucune, ou une machine qui ne sait pas la dire. L'hôte la met dans un refus
				 *        nommé (Unkeny : Send vers une cible introuvable). Lua et AngelScript la disent.
				 * @return Le numéro de ligne (1 = la première), ou 0.
				 */
				[[nodiscard]] virtual int32 CurrentLine() const noexcept {
					return 0;
				}

			protected:
				void SetError(const char *text) noexcept;
				/// @brief (07/12/2026) LE PLAFOND DES NATIVES, BRUYANT. Chaque SetNatives l'appelle
				///        AVANT de poser quoi que ce soit : faux (et LastError nomme la premiere native qui n'aurait
				///        pas existe, le nombre demande et le plafond) si les `nombre` natives valides (nom et fonction
				///        non nuls) ne tiennent pas dans kMaxNatives apres les `alreadySet`. La machine n'en pose alors
				///        AUCUNE : un langage a moitie branche ne se fait pas passer pour un langage complet. Avant,
				///        les natives au-dela etaient ignorees en silence (Unkeny.DrawCircle valait nil).
				///        Contre-epreuve : NK_WS_MUTATION=natives_plafond_muet (toujours vrai : l'ancien silence).
				bool AcceptNatives(const char *module, const NkNative *natives, uint32 count,
								   uint32 alreadySet) noexcept;
				/// @brief (10/12/2026) La valeur RENDUE par une méthode (CallWithValue), gardée par la
				///        machine : un texte est copié dans mReturnedText (le texte du script meurt avec sa pile). Sous
				///        la mutation av_valeur_muette : NK_ValueKind_None.
				NkValue KeepReturnedValue(const NkValue &v) noexcept;
				char mError[kErrorSize] = {};
				NkString mReturnedText; ///< le texte rendu par le dernier CallWithValue
		};

		/**
		 * @fn NkCreateMachine
		 * @brief Crée une machine du langage `language`.
		 * @param language « lua », « py », « as » ou « cs » ; un point devant est accepté (« .lua », « .py »).
		 * @return La machine, à rendre par NkDestroyMachine ; nul : langage inconnu, ou absent de cette construction.
		 * @ingroup NKScripting
		 */
		NkScriptMachine *NkCreateMachine(const char *language) noexcept;
		/**
		 * @fn NkDestroyMachine
		 * @brief Détruit une machine créée par NkCreateMachine.
		 * @param machine La machine (nul : rien à faire).
		 * @ingroup NKScripting
		 */
		void NkDestroyMachine(NkScriptMachine *machine) noexcept;
		/**
		 * @fn NkLanguageFromName
		 * @brief Le langage d'un nom de script : « lua:Porte » ou « Contenu/Scripts/Porte.lua » -> « lua ».
		 * @param name Le nom : un préfixe « lua: », « py: », « as: », « cs: », ou un chemin avec son extension.
		 * @return « lua », « py », « as » ou « cs » (texte constant) ; nul si le nom ne dit aucun langage.
		 * @ingroup NKScripting
		 */
		const char *NkLanguageFromName(const char *name) noexcept;

		/**
		 * @fn NkClassParent
		 * @brief (02/12/2026) L'HÉRITAGE ENTRE FICHIERS : la classe PARENTE que `source` donne à
		 *        `className`, écrite à la manière du langage : Python « class Classe(Parent): », C# et AngelScript
		 *        « class Classe : Parent ». Lua n'écrit pas de parent dans la déclaration (une métatable, posée par le
		 *        script : `setmetatable(Classe, {__index = Unkeny.Class("Parent")})`) : toujours faux.
		 * @param source Le texte du script.
		 * @param className Le nom de la classe cherchée (le mot entier : « Porte » ne prend pas « PorteBase »).
		 * @param language « py », « cs », « as » (ou « lua »).
		 * @param parent Reçoit le nom du parent (terminé par un zéro).
		 * @param size La place de `parent`, en octets.
		 * @return Vrai : un parent écrit par le script. Faux : aucun, ou la BASE DU MOTEUR (un nom qualifié,
		 *         « Unkeny.Script », « Unkeny::Script », ou « Script » seul), ou un nom trop long.
		 * @ingroup NKScripting
		 */
		bool NkClassParent(const char *source, const char *className, const char *language, char *parent,
						   uint32 size) noexcept;

		/**
		 * @fn NkSectionClassName
		 * @brief Le nom de CLASSE d'une section : « Contenu/Scripts/Porte.lua » -> « Porte » ; « lua:Porte » -> « Porte
		 * ».
		 * @param section Le nom de la section (chemin ou « langage:Classe ») ; nul donne un nom vide.
		 * @param className Reçoit le nom de la classe (terminé par un zéro).
		 * @param size La place de `className`, en octets (0 : rien n'est écrit).
		 * @ingroup NKScripting
		 */
		void NkSectionClassName(const char *section, char *className, uint32 size) noexcept;

	} // namespace scripting
} // namespace nkentseu
