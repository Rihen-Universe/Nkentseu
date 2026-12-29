// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKNODEGRAPH_H__
#define __NKENTSEU_NKGRAPH_NKNODEGRAPH_H__
// -----------------------------------------------------------------------------
// @File    NkNodeGraph.h
// @Brief   Coeur du substrat de graphe de noeuds — modele de donnees PUR.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Le pourquoi (un seul systeme de graphe en trois couches, le garde-fou n°1 :
// aucun type metier dans le coeur, le nom NkNodeGraph, l'en-tete pur) est dans
// le manuel : Docs/reference/fr/NKGraph/NkNodeGraph.md (deplace le 24/12/2026).
//
// ZERO-STL : NkVector/NkString.
// -----------------------------------------------------------------------------

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace graph {

		/**
		 * @enum NkTypeKind
		 * @brief Le genre d'un type : une feuille, ou un composite qui porte une structure.
		 * @note L'identite d'un type = son nom qualifie ET, pour un composite, son empreinte de structure
		 *       (decision de Rodolf du 2026-08-23) : Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @ingroup NKGraph
		 */
		enum class NkTypeKind : uint8 {
			NK_TypeKind_Leaf = 0, ///< son nom EST sa definition : ni membres, ni empreinte
			NK_TypeKind_Enum,	  ///< enumerateurs ORDONNES -- l'ordre est le sens
			NK_TypeKind_Struct,	  ///< champs nommes et types
			NK_TypeKind_Union,	  ///< memes membres qu'une structure, un seul vivant
		};

		/**
		 * @fn NkTypeKindName
		 * @brief Le nom court d'un genre de type, pour les messages et le fichier.
		 * @param k Le genre a nommer.
		 * @return Une chaine constante.
		 * @ingroup NKGraph
		 */
		const char *NkTypeKindName(NkTypeKind k);

		/**
		 * @struct NkTypeMember
		 * @brief Un membre d'un type composite : un champ, ou un enumerateur.
		 * @ingroup NKGraph
		 */
		struct NkTypeMember {
				NkString name; ///< nom du membre ou de l'enumerateur
				/** @brief Le nom du type du champ ; VIDE pour un enumerateur, qui ne porte pas de type : il EST une
				 * valeur. */
				NkString type;
		};

		/**
		 * @typedef NkTypeId
		 * @brief Identifiant d'un type de socket dans le registre d'un graphe.
		 * @note Le coeur ne sait pas ce qu'il designe : seulement que deux identifiants egaux sont compatibles.
		 * @ingroup NKGraph
		 */
		using NkTypeId = uint32;
		/** @brief Le type invalide : « jamais renseigne ». Les vrais identifiants commencent a 1. */
		static const NkTypeId NK_TYPE_INVALID = 0;

		/**
		 * @typedef NkNodeId
		 * @brief Identifiant STABLE d'un noeud : il survit aux suppressions et aux reordonnancements.
		 * @ingroup NKGraph
		 */
		using NkNodeId = uint32;
		/**
		 * @typedef NkLinkId
		 * @brief Identifiant STABLE d'un lien (0 = aucun lien).
		 * @ingroup NKGraph
		 */
		using NkLinkId = uint32;
		/** @brief Le noeud invalide. Les vrais identifiants commencent a 1. */
		static const NkNodeId NK_NODE_INVALID = 0;

		/**
		 * @enum NkSocketDir
		 * @brief Le sens d'une socket : entree ou sortie.
		 * @ingroup NKGraph
		 */
		enum class NkSocketDir : uint8 { NK_SocketDir_Input = 0, NK_SocketDir_Output = 1 };

		/**
		 * @struct NkGraphValue
		 * @brief Une valeur portee par le graphe : un type du registre, N reels et un texte.
		 * @note « Jamais renseignee » (type == NK_TYPE_INVALID) et « renseignee a vide » sont deux etats
		 *       differents ; le premier ne s'ecrit pas dans le fichier. Detail :
		 * Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @ingroup NKGraph
		 */
		struct NkGraphValue {
				NkTypeId type = NK_TYPE_INVALID; ///< type de la valeur, du MEME registre que les sockets
				NkVector<float32> numbers;		 ///< les reels : 1 scalaire, 3 vecteur, 4 couleur, 16 matrice...
				NkString text;					 ///< le texte : chemin de fichier, cle d'enumeration...

				/**
				 * @fn IsSet
				 * @brief Dit si la valeur a ete renseignee.
				 * @return Vrai si `type` n'est pas NK_TYPE_INVALID.
				 */
				bool IsSet() const {
					return type != NK_TYPE_INVALID;
				}

				/**
				 * @fn Clear
				 * @brief Remet la valeur a l'etat « jamais renseignee ».
				 */
				void Clear() {
					type = NK_TYPE_INVALID;
					numbers.Clear();
					text = NkString("");
				}

				/**
				 * @fn Equals
				 * @brief Compare deux valeurs EXACTEMENT : meme type, memes reels bit a bit, meme texte.
				 * @param o La valeur a comparer.
				 * @return Vrai si les deux valeurs sont identiques.
				 * @note Aucune tolerance : cette egalite sert a l'aller-retour de fichier et a l'annulation.
				 */
				bool Equals(const NkGraphValue &o) const;
		};

		/**
		 * @fn NkValueReal
		 * @brief Fabrique une valeur d'un seul reel.
		 * @param t Le type de la valeur.
		 * @param v Le reel.
		 * @return La valeur.
		 * @ingroup NKGraph
		 */
		inline NkGraphValue NkValueReal(NkTypeId t, float32 v);
		/**
		 * @fn NkValueVec
		 * @brief Fabrique une valeur de plusieurs reels (vecteur, couleur, matrice).
		 * @param t Le type de la valeur.
		 * @param v Les reels ; nul donne une valeur sans reel.
		 * @param n Le nombre de reels a copier.
		 * @return La valeur.
		 * @ingroup NKGraph
		 */
		inline NkGraphValue NkValueVec(NkTypeId t, const float32 *v, uint32 n);
		/**
		 * @fn NkValueText
		 * @brief Fabrique une valeur texte.
		 * @param t Le type de la valeur.
		 * @param s Le texte ; nul est lu comme vide.
		 * @return La valeur.
		 * @ingroup NKGraph
		 */
		inline NkGraphValue NkValueText(NkTypeId t, const char *s);

		/**
		 * @struct NkGraphProp
		 * @brief Une propriete de noeud ou de lien : ce qui n'est pas une entree (operation, chemin d'image...).
		 * @ingroup NKGraph
		 */
		struct NkGraphProp {
				NkString name;		///< CLE stable, jamais un libelle
				NkGraphValue value; ///< la valeur portee
		};

		/**
		 * @enum NkSocketFamily
		 * @brief La famille d'une socket : COMMENT elle se branche (le type dit CE QUI passe).
		 * @note Un axe separe du type (§ 20.2 de la specification design) : un type « exec » dans le registre
		 *       garderait les arites des donnees sans que rien le signale. Detail :
		 * Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @note `NK_SocketFamily_Data = 0` expres : une socket ou un fichier ancien garde son sens.
		 * @note `Engine/Noge/.../NkBlueprint.h` (NkPinPrimitiveType) melange encore Exec aux types : a realigner
		 *       sur cet axe, pas a recopier.
		 * @ingroup NKGraph
		 */
		enum class NkSocketFamily : uint8 {
			NK_SocketFamily_Data = 0, ///< une valeur circule
			NK_SocketFamily_Exec = 1, ///< un ORDRE de passage circule : rien n'est transporte
		};

		/**
		 * @fn NkSocketFamilyName
		 * @brief Le nom court d'une famille de socket.
		 * @param f La famille a nommer.
		 * @return Une chaine constante.
		 * @ingroup NKGraph
		 */
		const char *NkSocketFamilyName(NkSocketFamily f);

		/**
		 * @struct NkSocket
		 * @brief Une socket d'un noeud : un nom, un type, un sens, une famille, et la valeur d'une entree libre.
		 * @ingroup NKGraph
		 */
		struct NkSocket {
				NkString name;									   ///< CLE stable, jamais un libelle
				NkTypeId type = NK_TYPE_INVALID;				   ///< ce qui passe (registre du graphe)
				NkSocketDir dir = NkSocketDir::NK_SocketDir_Input; ///< entree ou sortie
				/**
				 * @brief Comment la socket se branche : compatibilite, arite d'entree, arite de sortie.
				 * @note L'acyclicite ne la consulte PAS (Rodolf, 23/08) : un cycle vit a l'interieur d'un noeud.
				 */
				NkSocketFamily family = NkSocketFamily::NK_SocketFamily_Data;
				/**
				 * @brief La valeur d'une entree non connectee (couleur de base, rugosite...).
				 * @note Rangee dans la socket, pas dans les proprietes du noeud : le lien est structurel, pas une
				 *       convention de nommage.
				 */
				NkGraphValue defaultValue;
		};

		/**
		 * @struct NkNode
		 * @brief Un noeud du graphe : son type, son libelle, sa position, ses sockets et ses proprietes.
		 * @ingroup NKGraph
		 */
		struct NkNode {
				NkNodeId id = NK_NODE_INVALID; ///< identifiant stable
				NkString type;				   ///< CLE du type de noeud, ex. « mesh.extrude »
				NkString label;				   ///< libelle affichable, traduisible
				/** @brief Nom du graphe instancie, renseigne UNIQUEMENT sur un noeud d'instance (NK_NODE_INSTANCE). */
				NkString subgraph;
				float32 x = 0.f, y = 0.f;	///< position dans le canevas (couche 2)
				NkVector<NkSocket> sockets; ///< entrees et sorties, dans l'ordre d'ajout (l'index ne bouge jamais)
				/** @brief Ce qui n'est pas une entree ; le coeur la transporte sans jamais lire son contenu. */
				NkVector<NkGraphProp> props;
				bool alive = true; ///< faux une fois supprime (le noeud reste dans la table)

				/**
				 * @fn FindSocket
				 * @brief Cherche une socket par son nom et son sens.
				 * @param name Le nom de la socket.
				 * @param dir Son sens.
				 * @return Son index dans `sockets`, ou -1.
				 */
				int32 FindSocket(const char *name, NkSocketDir dir) const;
		};

		/**
		 * @brief La version du format `.nkgraph` ecrite par Serialize (lue : 1 a cette valeur).
		 * @note 1 : sockets designees par INDEX (encore lue) ; 2 : par NOM ; 3 : types composites ; 4 : familles
		 *       des sockets ; 5 : liens qualifies. Le pourquoi : Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @note C'est la version du MODELE : elle vit ici, pas dans l'ecrivain.
		 * @ingroup NKGraph
		 */
		static const uint32 NK_NKGRAPH_VERSION = 5;

		/**
		 * @struct NkLink
		 * @brief Un lien : une sortie d'un noeud branchee sur une entree d'un autre, et ses qualifications.
		 * @note En memoire, un lien designe ses sockets par leur INDEX, qui ne bouge jamais (aucune operation ne
		 *       retire ni n'insere une socket) ; le fichier, lui, les designe par leur NOM depuis la version 2.
		 * @ingroup NKGraph
		 */
		struct NkLink {
				NkLinkId id = 0;					 ///< identifiant stable
				NkNodeId fromNode = NK_NODE_INVALID; ///< noeud source
				int32 fromSocket = -1;				 ///< index de la socket de sortie du noeud source
				NkNodeId toNode = NK_NODE_INVALID;	 ///< noeud cible
				int32 toSocket = -1;				 ///< index de la socket d'entree du noeud cible
				bool alive = true;					 ///< faux une fois debranche

				/**
				 * @brief Nom du graphe de CONDITION de l'arc dans le document, vide s'il n'y en a pas.
				 * @note Lien qualifie (§ 20.3 de la specification design) : la condition est un CALCUL, donc une
				 *       reference de sous-graphe ; meme champ et meme nom que NkNode::subgraph.
				 */
				NkString subgraph;
				/**
				 * @brief Les REGLAGES de l'arc (seuil, duree de fondu...), transportes sans etre lus.
				 * @note Le meme mecanisme de valeur que les noeuds, pas une union typee qui grossirait a chaque
				 *       consommateur et casserait le format.
				 */
				NkVector<NkGraphProp> props;
		};

		/**
		 * @enum NkLinkError
		 * @brief La raison d'un refus de NkNodeGraph::Connect.
		 * @note Une raison plutot qu'un booleen : l'interface doit pouvoir DIRE pourquoi elle refuse.
		 * @ingroup NKGraph
		 */
		enum class NkLinkError : uint8 {
			NK_LinkError_OK = 0,			 ///< le lien est pose
			NK_LinkError_Unknown_Node,		 ///< un des deux noeuds n'existe pas
			NK_LinkError_Unknown_Socket,	 ///< une des deux sockets n'existe pas
			NK_LinkError_Same_Node,			 ///< un noeud ne se connecte pas a lui-meme
			NK_LinkError_Direction_Mismatch, ///< sortie -> entree, jamais autre chose
			NK_LinkError_Type_Mismatch,		 ///< les types ne s'accordent pas, conversions comprises
			/** @brief La connexion fermerait une boucle, DONNEE OU EXECUTION : ce qui boucle est un NOEUD de boucle. */
			NK_LinkError_Would_Cycle,
			/** @brief Exec branche sur donnee, ou l'inverse ; jamais NK_LinkError_Type_Mismatch, les deux types peuvent
			   etre egaux. */
			NK_LinkError_Family_Mismatch,
			NK_LinkError_Exec_Output_Already_Bound, ///< une instruction n'a qu'UNE suite
		};

		/**
		 * @fn NkLinkErrorName
		 * @brief Le nom court d'une raison de refus de connexion.
		 * @param e La raison a nommer.
		 * @return Une chaine constante.
		 * @ingroup NKGraph
		 */
		const char *NkLinkErrorName(NkLinkError e);

		/**
		 * @enum NkGraphIssue
		 * @brief Ce qu'une passe de validation (NkNodeGraph::Validate) peut trouver.
		 * @note L'invalide est REPRESENTABLE et DETECTE : la validation rend un diagnostic, jamais un refus de
		 *       structure. Le pourquoi : Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @ingroup NKGraph
		 */
		enum class NkGraphIssue : uint8 {
			NK_GraphIssue_OK = 0,
			NK_GraphIssue_Link_Unknown_Node,		///< un lien designe un noeud absent ou mort
			NK_GraphIssue_Link_Socket_Out_Of_Range, ///< index de socket hors des bornes du noeud
			NK_GraphIssue_Link_Direction,			///< la source n'est pas une sortie, ou la cible pas une entree
			NK_GraphIssue_Link_Type_Mismatch,		///< les types ne s'accordent pas, conversions comprises
			NK_GraphIssue_Link_Duplicate_Target,	///< deux liens vivants sur la MEME entree
			NK_GraphIssue_Cycle,					///< le graphe contient un cycle
			NK_GraphIssue_Socket_Unknown_Type,		///< le type d'une prise n'est pas dans le registre
			NK_GraphIssue_Default_Type_Mismatch,	///< un defaut de prise n'a pas le type de sa prise
			NK_GraphIssue_Prop_Unknown_Type,		///< une propriete porte un type absent du registre
			// (2026-10-01, G1 du document 01 d'UnkenyEditor) AJOUTES A LA FIN :
			NK_GraphIssue_Link_Family_Mismatch,	 ///< un fil relie une prise d'execution a une prise de donnees
			NK_GraphIssue_Exec_Output_Duplicate, ///< deux fils partent de la MEME sortie d'execution (une seule suite)
		};

		/**
		 * @fn NkGraphIssueName
		 * @brief Le nom court d'un probleme de validation.
		 * @param i Le probleme a nommer.
		 * @return Une chaine constante.
		 * @ingroup NKGraph
		 */
		const char *NkGraphIssueName(NkGraphIssue i);

		/**
		 * @struct NkGraphDiag
		 * @brief Un diagnostic de validation, qui DESIGNE son noeud ou son lien.
		 * @ingroup NKGraph
		 */
		struct NkGraphDiag {
				NkGraphIssue issue = NkGraphIssue::NK_GraphIssue_OK; ///< le probleme trouve
				NkNodeId node = NK_NODE_INVALID;					 ///< le noeud en cause, s'il y en a un
				NkLinkId link = 0;									 ///< le lien en cause, s'il y en a un
				NkString detail;									 ///< la phrase qui le decrit
		};

		/**
		 * @class NkNodeGraph
		 * @brief Un graphe de noeuds a sockets typees : le modele pur, sans aucun type metier.
		 * @note Le pourquoi (trois couches, garde-fou n°1, familles, versions du format) :
		 *       Docs/reference/fr/NKGraph/NkNodeGraph.md.
		 * @note Exemple compilé : Docs/exemples/Runtime/NKGraph/graphe_de_noeuds.cpp
		 * @ingroup NKGraph
		 */
		class NkNodeGraph {
			public:
				// ── TYPES ────────────────────────────────────────────────────────
				/**
				 * @fn RegisterType
				 * @brief Enregistre un type feuille par son nom, ou rend celui qui le porte deja.
				 * @param name Le nom du type (de preference qualifie : `espace::nom`).
				 * @return Son identifiant (idempotent : deux consommateurs recoivent le meme).
				 */
				NkTypeId RegisterType(const char *name);
				/**
				 * @fn FindType
				 * @brief Cherche un type par son nom.
				 * @param name Le nom cherche.
				 * @return Son identifiant, ou NK_TYPE_INVALID.
				 */
				NkTypeId FindType(const char *name) const;
				/**
				 * @fn TypeName
				 * @brief Le nom d'un type.
				 * @param t L'identifiant du type.
				 * @return Son nom, ou nullptr si l'identifiant n'existe pas.
				 */
				const NkString *TypeName(NkTypeId t) const;

				/**
				 * @fn RegisterCompositeType
				 * @brief Enregistre un type COMPOSITE, dont la structure fait partie de l'identite.
				 * @param name Le nom du type, non vide.
				 * @param kind Son genre : NK_TypeKind_Enum, NK_TypeKind_Struct ou NK_TypeKind_Union (NK_TypeKind_Leaf
				 * est refuse).
				 * @param members Ses membres, dans l'ordre (l'ordre fait le sens).
				 * @param count Le nombre de membres.
				 * @param outError Recoit la difference NOMMEE en cas de conflit ; peut etre nul.
				 * @return Son identifiant (idempotent si la structure est identique), ou NK_TYPE_INVALID en cas de
				 * conflit.
				 */
				NkTypeId RegisterCompositeType(const char *name, NkTypeKind kind, const NkTypeMember *members,
											   uint32 count, NkString *outError = nullptr);

				/**
				 * @fn TypeKind
				 * @brief Le genre d'un type.
				 * @param t L'identifiant du type.
				 * @return Son genre ; Leaf pour un identifiant inconnu.
				 */
				NkTypeKind TypeKind(NkTypeId t) const;
				/**
				 * @fn TypeFingerprint
				 * @brief L'empreinte de structure d'un type composite.
				 * @param t L'identifiant du type.
				 * @param out Recoit l'empreinte ; peut etre nul.
				 * @return Faux pour une FEUILLE : elle n'a pas d'empreinte (et non une empreinte nulle).
				 */
				bool TypeFingerprint(NkTypeId t, uint64 *out) const;
				/**
				 * @fn TypeMemberCount
				 * @brief Le nombre de membres d'un type composite.
				 * @param t L'identifiant du type.
				 * @return Le nombre de membres ; 0 pour une feuille ou un identifiant inconnu.
				 */
				uint32 TypeMemberCount(NkTypeId t) const;
				/**
				 * @fn TypeMemberAt
				 * @brief Un membre d'un type composite.
				 * @param t L'identifiant du type.
				 * @param i L'index du membre.
				 * @return Le membre, ou nullptr hors des bornes.
				 */
				const NkTypeMember *TypeMemberAt(NkTypeId t, uint32 i) const;

				/**
				 * @fn IsValidQualifiedName
				 * @brief Verifie la FORME d'un nom qualifie `espace::sous_espace::nom`, sans rien resoudre.
				 * @param n Le nom a verifier.
				 * @return Vrai si chaque partie commence par une lettre ou `_`, suivie de lettres, chiffres ou `_`.
				 */
				static bool IsValidQualifiedName(const char *n);
				/**
				 * @fn SplitQualifiedName
				 * @brief Separe un nom qualifie en sa partie « espace » et sa partie simple (pour l'affichage).
				 * @param n Le nom.
				 * @param outSpace Recoit l'espace, vide si le nom n'est pas qualifie ; peut etre nul.
				 * @param outSimple Recoit le nom simple ; peut etre nul.
				 * @note Utilitaire de PRESENTATION : le coeur compare toujours le nom ENTIER.
				 */
				static void SplitQualifiedName(const char *n, NkString *outSpace, NkString *outSimple);

				/**
				 * @fn AllowConversion
				 * @brief Autorise une conversion IMPLICITE dirigee : `from` peut alimenter `to`.
				 * @param from Le type de la valeur.
				 * @param to Le type de la socket qui l'accepte.
				 * @note Le coeur n'invente jamais de conversion. Ignoree si un type est invalide ou si les deux sont
				 * egaux.
				 */
				void AllowConversion(NkTypeId from, NkTypeId to);
				/**
				 * @fn Accepts
				 * @brief Dit si une socket d'un type accepte une valeur d'un autre.
				 * @param socketType Le type de la socket.
				 * @param valueType Le type de la valeur.
				 * @return Vrai si les types sont egaux, ou si la conversion valueType vers socketType est autorisee.
				 */
				bool Accepts(NkTypeId socketType, NkTypeId valueType) const;

				/**
				 * @fn ConversionCount
				 * @brief Le nombre de conversions autorisees.
				 * @return Le nombre de conversions.
				 */
				uint32 ConversionCount() const {
					return (uint32)mConversions.Size();
				}

				/**
				 * @fn ConversionAt
				 * @brief Lit une conversion autorisee (pour recopier le registre d'un parent dans un groupe).
				 * @param i L'index de la conversion.
				 * @param outFrom Recoit le type source ; peut etre nul.
				 * @param outTo Recoit le type cible ; peut etre nul.
				 * @return Faux si `i` est hors des bornes.
				 */
				bool ConversionAt(uint32 i, NkTypeId *outFrom, NkTypeId *outTo) const {
					if (i >= (uint32)mConversions.Size())
						return false;
					if (outFrom)
						*outFrom = (NkTypeId)(mConversions[i] >> 32);
					if (outTo)
						*outTo = (NkTypeId)(mConversions[i] & 0xFFFFFFFFull);
					return true;
				}

				// ── NOEUDS ───────────────────────────────────────────────────────
				/**
				 * @fn AddNode
				 * @brief Ajoute un noeud sans socket.
				 * @param type La CLE du type de noeud (ex. « mesh.extrude ») ; nul est lu comme vide.
				 * @param label Le libelle affiche ; nul reprend `type`.
				 * @return L'identifiant du noeud (jamais reattribue).
				 */
				NkNodeId AddNode(const char *type, const char *label = nullptr);
				/**
				 * @fn AddSocket
				 * @brief Ajoute une socket a la fin des sockets d'un noeud.
				 * @param n Le noeud.
				 * @param name Le nom de la socket, unique dans son sens.
				 * @param type Son type (pas NK_TYPE_INVALID).
				 * @param dir Son sens.
				 * @param family Sa famille ; Data par defaut, ce qui garde leur sens aux appelants existants.
				 * @return Faux si le noeud n'existe pas, si le nom est nul ou deja pris dans ce sens, ou si le type est
				 * invalide.
				 */
				bool AddSocket(NkNodeId n, const char *name, NkTypeId type, NkSocketDir dir,
							   NkSocketFamily family = NkSocketFamily::NK_SocketFamily_Data);
				/**
				 * @fn RemoveNode
				 * @brief Supprime un noeud ET toutes ses connexions.
				 * @param n Le noeud.
				 * @return Faux si le noeud n'existe pas.
				 * @note Le noeud reste dans la table, marque mort : son identifiant n'est pas reattribue.
				 */
				bool RemoveNode(NkNodeId n);
				/**
				 * @fn Find
				 * @brief Cherche un noeud vivant, pour le modifier.
				 * @param n L'identifiant.
				 * @return Le noeud, ou nullptr s'il n'existe pas ou a ete supprime.
				 * @note Le pointeur ne vaut que jusqu'au prochain AddNode (la table peut etre reallouee).
				 */
				NkNode *Find(NkNodeId n);
				/**
				 * @fn Find
				 * @brief Cherche un noeud vivant, en lecture.
				 * @param n L'identifiant.
				 * @return Le noeud, ou nullptr s'il n'existe pas ou a ete supprime.
				 */
				const NkNode *Find(NkNodeId n) const;
				/**
				 * @fn NodeCount
				 * @brief Le nombre de noeuds VIVANTS.
				 * @return Le nombre de noeuds non supprimes.
				 */
				uint32 NodeCount() const; ///< noeuds VIVANTS

				// ── VALEURS : DEFAUT DE SOCKET ───────────────────────────────
				/**
				 * @fn SetSocketDefault
				 * @brief Pose la valeur d'une entree non connectee.
				 * @param n Le noeud.
				 * @param socket Le NOM de la socket (jamais son index).
				 * @param dir Son sens.
				 * @param v La valeur.
				 * @return Faux si le noeud ou la socket n'existe pas.
				 * @note Le type de `v` n'est pas controle ici : Validate le signale
				 * (NK_GraphIssue_Default_Type_Mismatch).
				 */
				bool SetSocketDefault(NkNodeId n, const char *socket, NkSocketDir dir, const NkGraphValue &v);
				/**
				 * @fn SocketDefault
				 * @brief La valeur d'une entree non connectee.
				 * @param n Le noeud.
				 * @param socket Le nom de la socket.
				 * @param dir Son sens.
				 * @return nullptr si le noeud ou la socket n'existe pas ; sinon la valeur, dont IsSet() est faux s'il
				 * n'y en a pas.
				 */
				const NkGraphValue *SocketDefault(NkNodeId n, const char *socket, NkSocketDir dir) const;

				// ── VALEURS : PROPRIETE DE NOEUD ─────────────────────────────
				/**
				 * @fn SetProp
				 * @brief Pose une propriete d'un noeud ; la meme cle posee deux fois REMPLACE.
				 * @param n Le noeud.
				 * @param name La cle, non vide.
				 * @param v La valeur.
				 * @return Faux si le noeud n'existe pas ou si la cle est vide.
				 */
				bool SetProp(NkNodeId n, const char *name, const NkGraphValue &v);
				/**
				 * @fn FindProp
				 * @brief Lit une propriete d'un noeud.
				 * @param n Le noeud.
				 * @param name La cle.
				 * @return La valeur, ou nullptr si le noeud ou la cle n'existe pas.
				 */
				const NkGraphValue *FindProp(NkNodeId n, const char *name) const;
				/**
				 * @fn RemoveProp
				 * @brief Retire une propriete d'un noeud.
				 * @param n Le noeud.
				 * @param name La cle.
				 * @return Faux si le noeud ou la cle n'existe pas.
				 */
				bool RemoveProp(NkNodeId n, const char *name);
				/**
				 * @fn PropCount
				 * @brief Le nombre de proprietes d'un noeud.
				 * @param n Le noeud.
				 * @return Le nombre de proprietes ; 0 si le noeud n'existe pas.
				 */
				uint32 PropCount(NkNodeId n) const;

				/**
				 * @fn RawNodeCount
				 * @brief La taille BRUTE de la table des noeuds, noeuds morts compris.
				 * @return Le nombre d'entrees de la table (validation, outillage) ; NodeCount ne compte que les
				 * vivants.
				 */
				uint32 RawNodeCount() const {
					return (uint32)mNodes.Size();
				}

				/**
				 * @fn RawNodeAt
				 * @brief Une entree BRUTE de la table des noeuds, morte ou vivante.
				 * @param i L'index dans la table.
				 * @return Le noeud (regarder `alive`), ou nullptr hors des bornes.
				 */
				const NkNode *RawNodeAt(uint32 i) const {
					return i < (uint32)mNodes.Size() ? &mNodes[i] : nullptr;
				}

				// ── CONNEXIONS ───────────────────────────────────────────────────
				/**
				 * @fn Connect
				 * @brief Branche une sortie d'un noeud sur une entree d'un autre.
				 * @param from Le noeud source.
				 * @param fromSocket Le nom de sa socket de SORTIE.
				 * @param to Le noeud cible.
				 * @param toSocket Le nom de sa socket d'ENTREE.
				 * @param outId Recoit l'identifiant du lien (0 en cas de refus) ; peut etre nul.
				 * @return NkLinkError::NK_LinkError_OK, ou la raison du refus.
				 * @note Une entree de DONNEES n'a qu'une source : en brancher une seconde REMPLACE la premiere.
				 *       Une sortie d'EXECUTION n'a qu'une suite : une seconde est refusee.
				 */
				NkLinkError Connect(NkNodeId from, const char *fromSocket, NkNodeId to, const char *toSocket,
									NkLinkId *outId = nullptr);
				/**
				 * @fn Disconnect
				 * @brief Debranche un lien.
				 * @param link L'identifiant du lien.
				 * @return Faux si le lien n'existe pas ou est deja debranche.
				 */
				bool Disconnect(NkLinkId link);
				/**
				 * @fn LinkCount
				 * @brief Le nombre de liens VIVANTS.
				 * @return Le nombre de liens.
				 */
				uint32 LinkCount() const;
				/**
				 * @fn LinkAt
				 * @brief Le i-eme lien VIVANT.
				 * @param i Son rang parmi les liens vivants, inferieur a LinkCount().
				 * @return Le lien, ou nullptr hors des bornes.
				 */
				const NkLink *LinkAt(uint32 i) const;
				/**
				 * @fn IncomingOf
				 * @brief Le lien qui alimente une entree.
				 * @param n Le noeud.
				 * @param socketIndex L'index de la socket d'entree dans NkNode::sockets.
				 * @return Le premier lien vivant trouve, ou nullptr si l'entree est libre.
				 */
				const NkLink *IncomingOf(NkNodeId n, int32 socketIndex) const;

				/**
				 * @fn LinkFamily
				 * @brief La famille d'un lien : celle de sa socket source.
				 * @param l Le lien.
				 * @return Sa famille ; Data si la source n'existe plus.
				 * @note Sans appelant dans le coeur (l'acyclicite ne la consulte pas) : elle sert au canevas.
				 */
				NkSocketFamily LinkFamily(const NkLink &l) const;

				// ── QUALIFIER UN LIEN ────────────────────────────────────────
				/**
				 * @fn FindLink
				 * @brief Cherche un lien vivant, pour le modifier.
				 * @param l L'identifiant du lien.
				 * @return Le lien, ou nullptr.
				 */
				NkLink *FindLink(NkLinkId l);
				/**
				 * @fn FindLink
				 * @brief Cherche un lien vivant, en lecture.
				 * @param l L'identifiant du lien.
				 * @return Le lien, ou nullptr.
				 */
				const NkLink *FindLink(NkLinkId l) const;
				/**
				 * @fn SetLinkProp
				 * @brief Pose un reglage d'un lien ; la meme cle posee deux fois REMPLACE (comme SetProp).
				 * @param l Le lien.
				 * @param name La cle, non vide.
				 * @param v La valeur.
				 * @return Faux si le lien n'existe pas ou si la cle est vide.
				 */
				bool SetLinkProp(NkLinkId l, const char *name, const NkGraphValue &v);
				/**
				 * @fn FindLinkProp
				 * @brief Lit un reglage d'un lien.
				 * @param l Le lien.
				 * @param name La cle.
				 * @return La valeur, ou nullptr si le lien ou la cle n'existe pas.
				 */
				const NkGraphValue *FindLinkProp(NkLinkId l, const char *name) const;
				/**
				 * @fn RemoveLinkProp
				 * @brief Retire un reglage d'un lien.
				 * @param l Le lien.
				 * @param name La cle.
				 * @return Faux si le lien ou la cle n'existe pas.
				 */
				bool RemoveLinkProp(NkLinkId l, const char *name);
				/**
				 * @fn LinkPropCount
				 * @brief Le nombre de reglages d'un lien.
				 * @param l Le lien.
				 * @return Le nombre de reglages ; 0 si le lien n'existe pas.
				 */
				uint32 LinkPropCount(NkLinkId l) const;
				/**
				 * @fn SetLinkSubgraph
				 * @brief Pose le graphe de CONDITION d'un lien (son nom dans le document).
				 * @param l Le lien.
				 * @param nameGraph Le nom du graphe ; nul ou vide retire la condition.
				 * @return Faux si le lien n'existe pas.
				 */
				bool SetLinkSubgraph(NkLinkId l, const char *nameGraph);
				/**
				 * @fn LinkSubgraph
				 * @brief Le graphe de condition d'un lien.
				 * @param l Le lien.
				 * @return nullptr si le lien n'existe pas ; une chaine vide s'il n'a pas de condition.
				 */
				const NkString *LinkSubgraph(NkLinkId l) const;

				// ── ORDRE D'EVALUATION ───────────────────────────────────────────
				/**
				 * @fn TopoSort
				 * @brief Trie les noeuds vivants, les producteurs avant les consommateurs.
				 * @param out Recoit les identifiants dans l'ordre d'evaluation.
				 * @return Faux s'il existe un CYCLE : c'est un refus, pas un ordre approche.
				 */
				bool TopoSort(NkVector<NkNodeId> &out) const;
				/**
				 * @fn HasCycle
				 * @brief Dit si le graphe contient un cycle.
				 * @return Vrai si TopoSort echoue.
				 */
				bool HasCycle() const;

				// ── VALIDATION : UNE PASSE, JAMAIS UNE PRECONDITION ──────────
				/**
				 * @fn Validate
				 * @brief Cherche TOUS les problemes du graphe, pas seulement le premier.
				 * @param out Recoit un diagnostic par probleme, chacun designant son noeud ou son lien.
				 * @return Le nombre de problemes (0 = sain).
				 */
				uint32 Validate(NkVector<NkGraphDiag> &out) const;

				// ── SERIALISATION `.nkgraph` ─────────────────────────────────────
				/**
				 * @fn Serialize
				 * @brief Ecrit le graphe au format texte `.nkgraph`, une directive par ligne (version
				 * NK_NKGRAPH_VERSION).
				 * @param out Le texte rendu (remplace).
				 */
				void Serialize(NkString &out) const;
				/**
				 * @fn Deserialize
				 * @brief Vide le graphe, puis relit un texte `.nkgraph` (versions 1 a NK_NKGRAPH_VERSION).
				 * @param text Le texte a lire.
				 * @param outError Recoit, en cas de refus SEULEMENT, ce qui manque (la socket et son noeud) ; peut etre
				 * nul.
				 * @return Faux en cas de refus ; le graphe est alors VIDE (jamais a moitie charge).
				 */
				bool Deserialize(const char *text, NkString *outError = nullptr);

				/**
				 * @fn Clear
				 * @brief Retire noeuds, liens, conversions et noms de types ; les compteurs d'identifiants repartent
				 * a 1.
				 * @note Les DEFINITIONS des types composites ne sont pas videes (releve le 24/12/2026) : un type
				 *       re-enregistre ensuite peut relire l'ancienne definition de son index.
				 */
				void Clear();

			private:
				bool WouldCreateCycle(NkNodeId from, NkNodeId to) const;

				NkVector<NkNode> mNodes;
				NkVector<NkLink> mLinks;
				NkVector<NkString> mTypeNames; ///< index 0 reserve = invalide

				// Definition des types COMPOSITES, indexee comme `mTypeNames`.
				// Une feuille y porte `kind = NK_TypeKind_Leaf`, aucun membre, `aFingerprint`
				// faux. C'est ce drapeau -- et pas une empreinte a zero -- qui
				// distingue « ce type n'a pas de structure » de « sa structure se
				// resume a rien ».
				struct TypeDef {
						NkTypeKind kind = NkTypeKind::NK_TypeKind_Leaf;
						NkVector<NkTypeMember> members;
						uint64 fingerprint = 0;
						bool aFingerprint = false;
				};

				NkVector<TypeDef> mTypeDefs;
				NkVector<uint64> mConversions; ///< (from << 32) | to, DIRIGEE
				NkNodeId mNextNode = 1;
				NkLinkId mNextLink = 1;
		};

		/**
		 * @class NkGraphHistory
		 * @brief Annuler et refaire sur un NkNodeGraph, par instantanes serialises.
		 * @note Des instantanes plutot que des commandes inverses : justes par construction. Le cout et le pourquoi :
		 *       Docs/reference/fr/NKGraph/NkGraphHistory.md.
		 * @ingroup NKGraph
		 */
		class NkGraphHistory {
			public:
				/**
				 * @fn Reset
				 * @brief Vide l'historique et prend l'etat initial.
				 * @param g Le graphe dans son etat de depart.
				 */
				void Reset(const NkNodeGraph &g); ///< etat initial, vide l'historique
				/**
				 * @fn Commit
				 * @brief Enregistre l'etat du graphe, APRES chaque modification.
				 * @param g Le graphe modifie.
				 * @note Abandonne ce qu'on pouvait refaire ; au-dela de la limite, l'etat le plus ancien part.
				 */
				void Commit(const NkNodeGraph &g); ///< APRES chaque modification
				/**
				 * @fn Undo
				 * @brief Revient a l'etat precedent.
				 * @param g Le graphe, reecrit depuis l'instantane.
				 * @return Faux s'il n'y a rien a annuler, ou si la relecture echoue.
				 */
				bool Undo(NkNodeGraph &g);
				/**
				 * @fn Redo
				 * @brief Refait l'etat annule.
				 * @param g Le graphe, reecrit depuis l'instantane.
				 * @return Faux s'il n'y a rien a refaire, ou si la relecture echoue.
				 */
				bool Redo(NkNodeGraph &g);
				/**
				 * @fn UndoDepth
				 * @brief Le nombre d'annulations encore possibles.
				 * @return La position du curseur dans l'historique.
				 */
				uint32 UndoDepth() const; ///< nombre d'annulations encore possibles
				/**
				 * @fn RedoDepth
				 * @brief Le nombre de retablissements possibles.
				 * @return Le nombre d'etats apres le curseur.
				 */
				uint32 RedoDepth() const;

				/**
				 * @fn SetLimit
				 * @brief Le nombre d'instantanes gardes (128 par defaut).
				 * @param n La limite ; une valeur inferieure a 2 devient 2.
				 */
				void SetLimit(uint32 n) {
					mLimit = n < 2u ? 2u : n;
				}

			private:
				NkVector<NkString> mStack;
				uint32 mCursor = 0;
				uint32 mLimit = 128;
		};

	} // namespace graph
} // namespace nkentseu

#include "NKGraph/NkNodeGraph.inl"
#include "NKGraph/NkNodeGraphIO.inl"

#endif // __NKENTSEU_NKGRAPH_NKNODEGRAPH_H__
