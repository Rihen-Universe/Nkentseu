// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkGuiArchive.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le lecteur et l'écrivain .nkgui, côté NkArchive, qui gardent la forme écrite du fichier.
 * @ingroup NKSerialization
 */
// =============================================================================
// NKSerialization/NkGui/NkGuiArchive.h
// Le LECTEUR et l'ECRIVAIN `.nkgui`, cote NkArchive.
//
// =============================================================================
//  CE QUE CETTE COUCHE EST, ET CE QU'ELLE N'EST PAS
// =============================================================================
//  Elle est PUREMENT SYNTAXIQUE. Elle ne connait ni `widgets`, ni `Button`, ni
//  `appearance`, ni aucun mot-cle du langage : elle ne connait que la FORME du
//  fichier -- un en-tete de version, puis des blocs `Type "id" { ... }` dont les
//  membres sont des proprietes `cle = valeur` ou d'autres blocs.
//
//  C'est le choix central, et il n'est pas esthetique. `NkGuiFormat.h` (v0.3,
//  4185 lignes) modelise CHAQUE section -- geometry, widgets, behavior,
//  controller, callback, animation, fonts -- et doit donc etre RETOUCHE a chaque
//  ajout du langage. La regle (d) de la compatibilite ascendante (« ce qu'on ne
//  comprend pas, on le preserve tel quel ») y est un mecanisme d'exception
//  (`NkGRaw`) qu'il faut se souvenir de cabler section par section.
//
//  Ici la regle (d) n'est plus un mecanisme : c'est le REGIME NORMAL. Une
//  section de la v0.4 se lit, se represente et se reemet sans qu'une seule ligne
//  de cette couche change, parce que rien ici ne sait ce qu'est une section.
//  Le SENS vit au-dessus : c'est le modele (`NkUIDocument`, la validation par
//  role) qui va chercher dans l'archive les blocs qu'il comprend.
//
//  Consequence assumee : ce qui n'entre PAS dans la forme « bloc / propriete »
//  -- les instructions de `behavior` (`set x = a + b`, `if ... { }`), les fils
//  (`a.b -> c.d`), les signatures de callback -- est conserve en TRANCHE DE
//  SOURCE VERBATIM (T11). Le fichier fait l'aller-retour a l'octet ; le sens de
//  ces constructions, lui, n'est pas modelise ici. Ce n'est pas un repli : c'est
//  la meme regle, appliquee uniformement au lieu d'etre cablee au cas par cas.
//
// =============================================================================
//  LA REPRESENTATION  (elle sort de T9, T10 et T11 -- SandboxNKArchive)
// =============================================================================
//  Rien n'a ete ajoute a `NkArchive` pour ecrire cette couche. Les trois
//  prerequis de representation avaient ete mesures avant :
//
//   - T9  : l'ordre ENTRELACE proprietes/enfants tient, parce que le rang
//           (`SourceOrder`) vit sur le NOEUD -- donc aussi sur chaque element
//           d'un tableau -- et pas sur l'entree ;
//   - T10 : l'identite d'un noeud (`VBox "v"`) n'est PAS une propriete. Elle
//           passe par des CLES RESERVEES `$type` / `$id` que l'ecrivain consomme
//           pour composer l'en-tete du bloc au lieu de les emettre ;
//   - T11 : une tranche de source inconnue se represente par un simple noeud
//           CHAINE -- la forme canonique d'une chaine est la chaine elle-meme.
//           Aucun litteral, aucune trivia, aucun mecanisme.
//
//  ROOT (l'archive rendue par Read) :
//    HeaderTrivia          les lignes AVANT `nkgui X.Y`
//    "$version"            chaine = "0.2", rang 0 ; sa trivia de fin = le reste
//                          de la ligne d'en-tete
//    "$body"               tableau des constructions de premier niveau
//    FooterTrivia          les lignes APRES la derniere construction
//
//  UN BLOC (element OBJET d'un `$body`) :
//    trivia de tete        les lignes qui le precedent
//    trivia de fin         ce qui suit son `{` sur la MEME ligne
//    rang                  sa place parmi les membres de son parent
//    "$type"               le mot qui l'ouvre, rang 0
//    "$id"                 son nom entre guillemets s'il en a un, rang 1
//    <proprietes>          noeuds scalaires, rang >= 2, litteral + trivia
//    "$body"               tableau de ses membres non-scalaires
//    FooterTrivia          les lignes avant son `}`
//
//  UNE TRANCHE BRUTE (element SCALAIRE d'un `$body`) :
//    la chaine EST la tranche de source. Dans un `$body`, un element OBJET est
//    un bloc et un element SCALAIRE est une tranche brute : le discriminant est
//    deja la, il n'y a rien a inventer.
//
// =============================================================================
//  LE JETON NU  --  ET POURQUOI C'EST UNE OPERATION DE PREMIERE CLASSE
// =============================================================================
//  Une valeur `.nkgui` s'ecrit soit ENTRE GUILLEMETS (`label = "Envoyer"`), soit
//  NUE (`enabled = false`, `color = #F79A28`, `size = (12, 4)`, `mode = A | B`).
//  `NkArchive` n'a pas de type pour « symbole nu » : les deux sont des chaines.
//
//  La regle d'impression est donc : **litteral encore valable -> on imprime le
//  litteral tel quel ; sinon on met des guillemets et on echappe.** Elle est
//  complete a une condition -- que poser un jeton nu soit POSSIBLE. C'est
//  `SetToken()`, et ce n'est pas un contournement : c'est la moitie manquante de
//  `SetString()`. Sans elle, un modele qui reecrit une couleur produirait
//  `color = "#F79A28"`, une chaine la ou le langage attend une couleur.
//
//  Le garde-fou anti-perime de `NkArchiveNode::SetLiteral` reste actif : un
//  jeton nu dont on change la valeur SANS repasser par `SetToken()` perd son
//  litteral et repart entre guillemets. C'est visible, et une validation par
//  role le rattrape -- au contraire d'une sortie qui aurait l'air correcte.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date : 2024-2026
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#pragma once

#ifndef NKENTSEU_SERIALIZATION_NKGUIARCHIVE_H
#define NKENTSEU_SERIALIZATION_NKGUIARCHIVE_H

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/NkSchemaVersioning.h"
#include "NKSerialization/NkSerializationApi.h"

namespace nkentseu {

	// =========================================================================
	// STRUCTURE : NkGuiDiag
	// =========================================================================
	/**
	 * @struct NkGuiDiag
	 * @brief Ce qui a empeche la lecture, avec de quoi le retrouver dans le fichier
	 *
	 * Un refus sans ligne ni colonne oblige a chercher a la main dans un document
	 * de trois mille noeuds. Les codes sont ceux du format : `E-PARSE`,
	 * `E-VERSION-INCOMPATIBLE`.
	 */
	struct NKENTSEU_SERIALIZATION_API NkGuiDiag {
			NkString code;
			NkString message;
			nk_uint32 line = 0;
			nk_uint32 column = 0;
	};

	// =========================================================================
	// STRUCTURE : NkGuiStyle
	// =========================================================================
	/**
	 * @struct NkGuiStyle
	 * @brief La mise en forme LUE dans le fichier source, rendue a l'ecriture
	 *
	 * Ce n'est pas du confort. Sans elle, reecrire un document indente a deux
	 * espaces le rendrait indente a quatre, et le diff porterait sur chaque ligne
	 * du fichier au lieu de porter sur ce qui a change.
	 *
	 * @note `finalNewline` existe parce qu'un fichier peut ne PAS finir par un
	 *       saut de ligne, et qu'en ajouter un serait deja une modification. Il
	 *       vit ici et pas dans l'archive : c'est de la mise en forme, pas du
	 *       contenu.
	 */
	struct NKENTSEU_SERIALIZATION_API NkGuiStyle {
			nk_uint32 indent = 2;		  ///< espaces par cran
			bool crlf = false;			  ///< fins de ligne CRLF
			bool bom = false;			  ///< le fichier commencait par un BOM UTF-8
			bool finalNewline = true;	  ///< le fichier finit par un saut de ligne
			bool inlineEmptyBlock = true; ///< `Button "x" { }` sur une ligne
	};

	// =========================================================================
	// ENUMERATION : NkGuiValueKind
	// =========================================================================
	/**
	 * @enum NkGuiValueKind
	 * @brief Le TYPE SYNTAXIQUE d'une valeur `.nkgui`
	 *
	 * POURQUOI CE CLASSIFICATEUR EXISTE, ET POURQUOI IL NE CONSTRUIT RIEN.
	 *    La couche garde une liste ou un dictionnaire en JETON NU (voir
	 *    `SetToken`). La question s'est donc posee de les transformer en noeuds
	 *    TABLEAU / OBJET pour que la validation puisse les juger. Mesure faite
	 *    AVANT d'ecrire : `NKUIDesign` ne lit les ELEMENTS d'une liste NULLE PART
	 *    -- sa validation ne demande que le KIND (« un nombre attendu, une liste
	 *    lue »). Construire des tableaux aurait donc ete du code jamais exerce,
	 *    et il aurait fallu poser un litteral sur un noeud non-scalaire, ce que
	 *    `HasUsableLiteral()` refuse.
	 *
	 *    Ce classificateur repond a la question posee, et a aucune autre.
	 *
	 * ET IL PORTE `Invalid`, QUI N'EST PAS UNE COMMODITE. En passant a un lecteur
	 *    purement syntaxique, quatre refus que l'ancien lecteur produisait
	 *    (`#12345`, une liste a virgule finale, une cle de dictionnaire qui n'en
	 *    est pas une) ont cesse d'exister : ces textes sont des jetons nus
	 *    parfaitement lisibles. **La frontiere a bouge, elle n'a pas disparu** --
	 *    ils redeviennent des fautes ici, au moment de JUGER. C'est d'ailleurs ce
	 *    que le format demandait deja : « lire n'est pas juger, et un document
	 *    invalide doit rester LISIBLE ». Un editeur qui refuse d'ouvrir le fichier
	 *    dont il signale la faute rend cette faute incorrigible.
	 */
	enum class NkGuiValueKind : nk_uint8 {
		NK_GuiValueKind_Invalid = 0, ///< ne correspond a AUCUNE forme de valeur du format
		NK_GuiValueKind_Null,
		NK_GuiValueKind_Number, ///< -?[0-9]+(.[0-9]+)?
		NK_GuiValueKind_String, ///< "..."
		NK_GuiValueKind_Color,	///< #RRGGBB ou #RRGGBBAA, et rien d'autre
		NK_GuiValueKind_Vec2,	///< (x, y)
		NK_GuiValueKind_Ident,	///< un identifiant, eventuellement pointe ; `true`/`false` compris
		NK_GuiValueKind_Flags,	///< A | B | C
		NK_GuiValueKind_List,	///< [ ... ]
		NK_GuiValueKind_Dict	///< { cle = valeur, ... }
	};

	/// Le TYPE au nom duquel les migrations `.nkgui` sont enregistrees. Il n'a pas
	/// de definition et n'en aura pas : `NkTypeOf<T>()` ne demande qu'un type, et
	/// un document n'est pas une structure C++.
	struct NkGuiDocumentTag;

	// =========================================================================
	// CLASSE : NkGuiArchive
	// =========================================================================
	/**
	 * @class NkGuiArchive
	 * @brief Le pont `.nkgui` <-> `NkArchive` : lecteur, ecrivain, et les cles reservees
	 */
	class NKENTSEU_SERIALIZATION_API NkGuiArchive {
		public:
			// -----------------------------------------------------------------
			// LA VERSION QUE CE LECTEUR COMPREND
			// -----------------------------------------------------------------
			/// Regle (c) : au-dela de la MAJEURE on refuse ; au-dela de la MINEURE on
			/// lit et on preserve. Ici la regle (d) ne coute rien : la couche etant
			/// purement syntaxique, une section de la v0.4 se lit deja.
			///
			/// 🔴 PASSE A 0.4 LE 27/09 (decision D8), ET L'ORDRE A COMPTE. Ce chiffre
			///    n'est pas qu'une etiquette : le validateur s'en sert pour decider
			///    si un fichier est « plus recent que moi ». Tant qu'il valait 3, un
			///    `nkgui 0.4` beneficiait de la regle (d) et ses sections inconnues
			///    etaient tolerees EN SILENCE. En le passant a 4, cette indulgence
			///    tombe et tout ce que le validateur ne connait pas devient une
			///    ERREUR.
			///
			///    Le bumper d'abord aurait donc transforme des fichiers valides en
			///    fichiers fautifs. Les ecarts ont ete combles AVANT, et chacun etait
			///    MESURE : l'effet `text` (11 erreurs sur `DemoNkGui/BarreOutils`),
			///    la propriete `shortcut` (7 sur `NKUIDesign/Interface`), les
			///    sections `theme` / `layout` / `application` / `test`, et cinq roles
			///    montes que le validateur ignorait.
			///
			/// ⚠️ ET LE LECTEUR NE REESTAMPILLE RIEN. La version d'un fichier est
			///    reemise TELLE QUELLE (`NkGuiArchive.cpp` : « un outil qui
			///    reestampille en silence les fichiers qu'il touche rend tout
			///    diagnostic de version impossible »). Les documents 0.3 existants
			///    restent 0.3 et continuent de s'ouvrir : ce chiffre dit ce que la
			///    bibliotheque CONNAIT, pas ce qu'elle impose.
			static const nk_int32 kMajor = 0;
			static const nk_int32 kMinor = 4;

			// -----------------------------------------------------------------
			// LES CLES RESERVEES
			// -----------------------------------------------------------------
			/**
			 * @fn KeyType
			 * @brief Le mot qui ouvre un bloc (`VBox`, `widgets`, `fill`...)
			 * @return La cle reservee "$type".
			 */
			static const char *KeyType() noexcept {
				return "$type";
			}

			/**
			 * @fn KeyId
			 * @brief Le nom entre guillemets qui suit le type, quand il y en a un
			 * @return La cle reservee "$id".
			 */
			static const char *KeyId() noexcept {
				return "$id";
			}

			/**
			 * @fn KeyBody
			 * @brief Les membres non-scalaires d'un bloc, dans l'ordre du fichier
			 * @return La cle reservee "$body".
			 */
			static const char *KeyBody() noexcept {
				return "$body";
			}

			/**
			 * @fn KeyLayout
			 * @brief La DISPOSITION du bloc, telle que le fichier l'ecrivait
			 *
			 * Quatre etats, et un seul endroit :
			 *  - absente     : un bloc vide s'ecrit `{ }`, un bloc plein sur plusieurs
			 *                  lignes. C'est la forme de tres loin la plus courante,
			 *                  et elle ne coute donc aucune entree ;
			 *  - `block`     : plusieurs lignes MEME VIDE (`{` puis `}`) ;
			 *  - `inline`    : tout sur une ligne, membres separes par une espace ;
			 *  - `inline,`   : tout sur une ligne, membres separes par `, ` -- la
			 *                  forme du document 9 (`shadow { offset = (0, 2), blur = 6 }`).
			 *
			 * ⚠️ POURQUOI UNE CLE ET PAS UN BIT IMPLICITE. La premiere version disait
			 *    « bloc vide sur deux lignes » en POSANT un bloc de trivia vide, et
			 *    lisait la reponse dans `HasTrivia()`. Ca marchait, et c'etait le
			 *    debut d'un empilement : il a suffi qu'un second fait de disposition
			 *    apparaisse (le bloc PLEIN sur une ligne, mesure sur les exemples des
			 *    documents de grammaire) pour qu'il faille un deuxieme bit implicite,
			 *    puis un troisieme pour les virgules. Une cle reservee les porte tous,
			 *    elle se lit, elle se pose, et elle se voit.
			 * @return La cle reservee "$layout".
			 */
			static const char *KeyLayout() noexcept {
				return "$layout";
			}

			/**
			 * @fn KeyPad
			 * @brief L'ESPACEMENT ecrit entre l'en-tete d'un bloc et son `{`
			 *
			 * ⚠️ ABSENTE dans l'immense majorite des blocs, et c'est voulu : elle ne
			 *    se pose que lorsque le fichier a mis AUTRE CHOSE qu'une seule
			 *    espace. Un bloc ordinaire ne coute donc aucune entree.
			 *
			 * Pourquoi elle existe : les documents ecrits a la main ALIGNENT leurs
			 * accolades, et c'est ce qui les rend lisibles --
			 *
			 *     MenuItem "design.enregistrer" { label = "Enregistrer" }
			 *     MenuItem "design.recharger"   { label = "Recharger" }
			 *     MenuItem "design.nouveau"     { label = "Nouveau" }
			 *
			 * L'ecrivain reemettait une espace unique. Consequence MESUREE le
			 * 27/09 sur `Interface.nkgui` : poser UNE propriete deplacait
			 * **21 lignes** au lieu d'une -- vingt d'entre elles n'etant que
			 * l'alignement detruit au passage. Or le temoin de R1 (NKUIDesign
			 * doc 5 §2.3) exige qu'un enregistrement ne touche QUE ses lignes, et
			 * un editeur qui reformate le fichier de son auteur a chaque
			 * sauvegarde est un editeur qu'on cesse d'ouvrir.
			 *
			 * Meme doctrine que `$state` plus bas : **le modele ne canonise pas**.
			 * La valeur est une, la forme ecrite appartient au fichier.
			 *
			 * @note Ne retient QUE des espaces et des tabulations. Un saut de ligne
			 *       entre l'en-tete et le `{` releve de la trivia, qui a deja son
			 *       mecanisme -- confondre les deux ferait reemettre un bloc la ou
			 *       l'auteur ne l'avait pas mis.
			 * @return La cle reservee "$pad".
			 */
			static const char *KeyPad() noexcept {
				return "$pad";
			}

			/**
			 * @fn KeyEmpty
			 * @brief L'INTERIEUR d'un bloc VIDE, tel que le fichier l'a ecrit
			 *
			 * `{}` et `{ }` sont le meme bloc vide ; le fichier a choisi une
			 * graphie, et l'archive retient LAQUELLE. Meme doctrine que `$state` et
			 * `$pad` : **le modele ne canonise pas.**
			 *
			 * ⚠️ ABSENTE quand le bloc vide s'ecrit `{ }`, qui est la forme que
			 *    l'ecrivain pose par defaut. Elle ne coute donc rien aux documents
			 *    fabriques par le code.
			 * @return La cle reservee "$vide".
			 */
			static const char *KeyEmpty() noexcept {
				return "$vide";
			}

			/**
			 * @fn KeyVersion
			 * @brief La version du fichier, telle qu'ecrite
			 * @return La cle reservee "$version".
			 */
			static const char *KeyVersion() noexcept {
				return "$version";
			}

			/**
			 * @fn KeyState
			 * @brief L'ETAT d'un bloc d'apparence : le `Hover` de `appearance(Hover)`
			 *
			 * ⚠️ ABSENTE quand le fichier n'ecrit pas de parentheses, et c'est LE
			 *    point. `appearance { }` et `appearance(Normal) { }` designent le
			 *    MEME etat -- le repos, tranche par Rodolf le 2026-08-27 -- mais le
			 *    fichier a choisi une graphie, et l'archive retient LAQUELLE.
			 *    **Le modele ne canonise pas.**
			 *
			 *    C'est ce qui rend l'aller-retour sur pour les DEUX graphies : sans
			 *    ca, l'ecrivain devrait en REGENERER une, et tous les documents qui
			 *    emploient l'autre cesseraient de revenir a l'octet. Meme
			 *    raisonnement que `0.50` contre `0.5` : la valeur est une, la forme
			 *    ecrite appartient au fichier.
			 *
			 * Son LITTERAL porte la parenthese entiere telle qu'ecrite -- espaces
			 * interieurs compris (`appearance(  Normal  )` revient a l'octet).
			 * @return La cle reservee "$state".
			 */
			static const char *KeyState() noexcept {
				return "$state";
			}

			/**
			 * @fn IsReservedKey
			 * @brief Vrai si la cle porte de la SYNTAXE et non une propriete du modele
			 *
			 * ⚠️ CETTE GARANTIE EST EMPRUNTEE AU LEXEUR, elle n'est pas produite ici.
			 *    Une cle reservee n'est sure que parce qu'un identifiant `.nkgui` est
			 *    `[A-Za-z_][A-Za-z0-9_]*` : `$` en est exclu, donc aucun fichier
			 *    valide ne peut nommer une propriete `$type`. Le jour ou quelqu'un
			 *    ajoutera `$` aux identifiants, cette couche cassera en silence --
			 *    c'est pourquoi le canari vit AVEC le lexeur (controle « $ refuse »
			 *    du banc corpus), pas ici.
			 * @param key Cle a examiner.
			 * @return true si la cle est reservee a la syntaxe, false si c'est une propriete.
			 */
			static bool IsReservedKey(NkStringView key) noexcept;

			// -----------------------------------------------------------------
			// LECTURE ET ECRITURE
			// -----------------------------------------------------------------
			/**
			 * @fn Read
			 * @brief Analyse un texte `.nkgui` et remplit l'archive
			 * @param src     le contenu du fichier, en octets
			 * @param length  sa taille
			 * @param out     l'archive remplie (videe d'abord)
			 * @param err     rempli seulement en cas d'echec
			 * @return false en cas de refus ; `out` est alors sans valeur
			 */
			static bool Read(const char *src, nk_uint32 length, NkArchive &out, NkGuiDiag &err) noexcept;

			/**
			 * @fn Write
			 * @brief Reemet un texte `.nkgui` depuis l'archive
			 * @note L'archive n'est PAS retriee : elle est parcourue par rang, en
			 *       fusionnant les proprietes et le `$body`. Une entree sans rang se
			 *       range apres celles qui en ont un -- une propriete ajoutee par le
			 *       code s'ecrit a la fin, elle ne s'insere pas au hasard.
			 * @param doc Archive du document a reecrire.
			 * @param style Mise en forme a appliquer (indentation, fins de ligne).
			 * @return Le texte .nkgui.
			 */
			static NkString Write(const NkArchive &doc, const NkGuiStyle &style);

			/**
			 * @fn DetectStyle
			 * @brief La mise en forme lue dans la source
			 * @param src Debut du texte source.
			 * @param length Longueur du texte source en octets.
			 * @return La mise en forme detectee.
			 */
			static NkGuiStyle DetectStyle(const char *src, nk_uint32 length) noexcept;

			// -----------------------------------------------------------------
			// POSER UNE VALEUR
			// -----------------------------------------------------------------
			/**
			 * @fn SetToken
			 * @brief Pose un JETON NU (couleur, identifiant, drapeaux, vecteur)
			 * @param ar    le bloc
			 * @param key   le nom de la propriete
			 * @param token le texte a ecrire TEL QUEL, sans guillemets
			 * @return false si la cle est reservee (elle ne se pose pas a la main)
			 * @note La moitie manquante de `SetString` : voir l'en-tete du fichier.
			 */
			static bool SetToken(NkArchive &ar, NkStringView key, NkStringView token) noexcept;

			/**
			 * @fn SetTokenNode
			 * @brief La meme chose sur un noeud deja en place
			 * @param node Noeud scalaire a modifier.
			 * @param token Jeton a poser, imprime sans guillemets.
			 */
			static void SetTokenNode(NkArchiveNode &node, NkStringView token) noexcept;

			/**
			 * @fn IsToken
			 * @brief Vrai si ce noeud scalaire s'imprimera NU (sans guillemets)
			 * @param node Noeud a examiner.
			 * @return true si le noeud s'imprime sans guillemets, false sinon.
			 */
			static bool IsToken(const NkArchiveNode &node) noexcept;

			// -----------------------------------------------------------------
			// CONSTRUIRE UN DOCUMENT
			// -----------------------------------------------------------------
			/**
			 * @fn AddBlock
			 * @brief Cree un bloc et l'ajoute au `$body` de `parent`
			 * @param parent le bloc (ou la racine) qui accueille
			 * @param type   le mot qui ouvre le bloc
			 * @param id     son nom, ou une vue vide pour un bloc anonyme
			 * @return un pointeur vers le NOEUD ajoute, jamais nul
			 * @note ⚠️ Le pointeur rendu est invalide par le prochain ajout dans le
			 *       MEME `$body` : `NkVector` se réalloue. On s'en sert tout de
			 *       suite, on ne le garde pas.
			 */
			static NkArchiveNode *AddBlock(NkArchive &parent, NkStringView type, NkStringView id) noexcept;

			/**
			 * @fn EnsureBody
			 * @brief Le `$body` de `ar`, cree s'il n'existe pas
			 * @param ar Archive du bloc.
			 * @return Le noeud $body du bloc.
			 */
			static NkArchiveNode &EnsureBody(NkArchive &ar) noexcept;

			// -----------------------------------------------------------------
			// COMPARER DEUX DOCUMENTS
			// -----------------------------------------------------------------
			/**
			 * @fn Equal
			 * @brief Deux archives portent-elles le MEME document ?
			 * @param withTrivia true pour exiger aussi la meme mise en forme
			 *
			 * ⚠️ POURQUOI CETTE MESURE EXISTE A COTE DE L'IDENTITE OCTET, et pourquoi
			 *    l'ordre compte. L'identite octet seule punirait une difference
			 *    d'indentation comme une perte de donnee. L'egalite seule laisserait
			 *    passer un ecrivain qui ecrit du charabia, du moment que son propre
			 *    lecteur le relit pareil. **Les deux ensemble ne laissent passer ni
			 *    l'un ni l'autre.**
			 *
			 * ⚠️ ET AUCUNE DES DEUX NE VOIT UNE FAUTE SYMETRIQUE. Les deux sont des
			 *    controles de symetrie (ecrire puis relire) : une faute qui traverse
			 *    l'aller ET le retour s'annule et reste invisible. Pour celles-la il
			 *    faut regarder AU MILIEU, c'est-a-dire dans l'archive elle-meme.
			 * @param a Premiere archive.
			 * @param b Seconde archive.
			 * @return true si les deux archives portent le meme document, false sinon.
			 */
			static bool Equal(const NkArchive &a, const NkArchive &b, bool withTrivia = true) noexcept;

			// -----------------------------------------------------------------
			// CLASSER UNE VALEUR
			// -----------------------------------------------------------------
			/**
			 * @fn KindOf
			 * @brief Le type syntaxique de la valeur portee par ce noeud
			 * @note Travaille sur le LEXEME (`Lexeme()`), c'est-a-dire sur ce qui
			 *       s'ecrirait dans le fichier -- pas sur le type de stockage de
			 *       l'archive. C'est la bonne question : `.nkgui` n'a pas de type
			 *       « chaine » distinct de « ce qui est entre guillemets ».
			 * @param node Noeud a examiner.
			 * @return Le type syntaxique de sa valeur.
			 */
			static NkGuiValueKind KindOf(const NkArchiveNode &node) noexcept;

			/**
			 * @fn KindName
			 * @brief Le nom francais du type, pour un message de diagnostic
			 * @param k Type syntaxique.
			 * @return Son nom en francais (chaine statique).
			 */
			static const char *KindName(NkGuiValueKind k) noexcept;

			// -----------------------------------------------------------------
			// LES VERSIONS ET LES MIGRATIONS  (etape 5)
			// -----------------------------------------------------------------
			/**
			 * @fn DocumentType
			 * @brief L'identifiant sous lequel les migrations `.nkgui` sont enregistrees
			 * @note Ce n'est PAS un type serialisable : c'est un FORMAT DE DOCUMENT.
			 *       `NkSchemaRegistry` n'a jamais eu besoin d'autre chose qu'un
			 *       `NkTypeId`, et sa signature de migration travaille deja sur une
			 *       `NkArchive` -- c'est-a-dire exactement ce que cette couche produit.
			 * @return L'identifiant du format de document .nkgui.
			 */
			static NkTypeId DocumentType() noexcept;

			/**
			 * @fn VersionOf
			 * @brief La version ECRITE DANS LE FICHIER, en `NkSchemaVersion`
			 * @note ⚠️ IMPEDANCE : `.nkgui` a DEUX composantes (`0.3`),
			 *       `NkSchemaVersion` en a TROIS. Le correctif est donc toujours 0
			 *       pour un document `.nkgui`, et `SetVersion` refuse d'en ecrire un
			 *       autre plutot que de le perdre en silence.
			 * @param doc Archive du document.
			 * @return La version ecrite dans le fichier, correctif a 0.
			 */
			static NkSchemaVersion VersionOf(const NkArchive &doc) noexcept;

			/**
			 * @fn SetVersion
			 * @brief Reestampille le document
			 * @return false si `v.patch != 0` (inexprimable en `.nkgui`)
			 * @note ⚠️ REGLE (a) : `Write()` ne reestampille JAMAIS. Un document lu en
			 *       0.2 se reecrit en 0.2. Reestampiller est une decision, et elle
			 *       s'ecrit -- ici, ou dans `Migrate()`.
			 * @param doc Archive du document.
			 * @param v Nouvelle version ; son correctif doit etre 0.
			 */
			static bool SetVersion(NkArchive &doc, NkSchemaVersion v) noexcept;

			/**
			 * @fn RegisterFormat
			 * @brief Enregistre le format et ses migrations dans `NkSchemaRegistry`
			 * @note Idempotent -- et il a fallu le rendre tel : `RegisterMigration`
			 *       AJOUTE une entree a chaque appel, elle n'en remplace pas.
			 *       `Migrate()` l'appelle tout seul.
			 */
			static void RegisterFormat() noexcept;

			/**
			 * @fn Migrate
			 * @brief Amene le document a la version que ce lecteur comprend
			 * @param doc l'archive rendue par `Read`, modifiee sur place
			 * @param err rempli seulement en cas d'echec ; l'archive n'est alors pas
			 *            touchee (le chemin manquant est detecte avant toute ecriture)
			 *
			 * ⚠️ ET IL RETIRE `__meta__`. `NkSchemaRegistry::MigrateArchive` ecrit la
			 *    version atteinte dans `__meta__.schema_version` -- une convention de
			 *    format BINAIRE. Laissee en place, elle sortirait dans le fichier sous
			 *    la forme `__meta__ = { schema_version = 0.3.0 }`, une propriete que
			 *    personne n'a ecrite au milieu d'un document de l'utilisateur.
			 *    La version d'un `.nkgui` a un seul domicile : `$version`.
			 * @return true si le document est a la version comprise par ce lecteur, false en cas d'echec (err est
			 * rempli).
			 */
			static bool Migrate(NkArchive &doc, NkGuiDiag &err) noexcept;

			/**
			 * @fn TypeOf
			 * @brief Le type d'un bloc, vue vide si absent
			 * @param block Archive du bloc.
			 * @return Le type du bloc, ou une vue vide.
			 */
			static NkStringView TypeOf(const NkArchive &block) noexcept;
			/**
			 * @fn StateOf
			 * @brief L'etat d'un bloc d'apparence, ou une vue vide s'il n'en porte pas.
			 * @param block Archive du bloc.
			 * @return L'etat du bloc, ou une vue vide.
			 */
			static NkStringView StateOf(const NkArchive &block) noexcept;

			/**
			 * @fn IdOf
			 * @brief L'identifiant d'un bloc, vue vide si absent
			 * @param block Archive du bloc.
			 * @return L'identifiant du bloc, ou une vue vide.
			 */
			static NkStringView IdOf(const NkArchive &block) noexcept;

	}; // class NkGuiArchive

} // namespace nkentseu

#endif // NKENTSEU_SERIALIZATION_NKGUIARCHIVE_H

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
