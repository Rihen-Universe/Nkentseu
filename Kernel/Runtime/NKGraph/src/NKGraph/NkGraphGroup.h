/**
 * @file NkGraphGroup.h
 * @brief REGROUPER / DEGROUPER : l'operation qui fabrique un groupe.
 * @details Le pourquoi (la demande de Rodolf du 2026-08-22, pourquoi dans le coeur, pourquoi
 *          un fichier a part, et le piege des registres de types recopies) est dans le
 *          manuel : Docs/reference/fr/NKGraph/NkGraphDocument.md, « Regrouper et
 *          degrouper » (deplace le 24/12/2026).
 *
 *          ZERO-STL : NkVector/NkString.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKGRAPHGROUP_H__
#define __NKENTSEU_NKGRAPH_NKGRAPHGROUP_H__

#include "NKGraph/NkGraphDocument.h"

namespace nkentseu {
	namespace graph {

		/**
		 * @enum NkGroupError
		 * @brief La raison d'un refus de NkGroup, NkUngroup ou NkPlaceInstance.
		 * @note Une raison plutot qu'un booleen, meme regle que NkLinkError : l'interface doit pouvoir DIRE
		 *       pourquoi elle refuse.
		 * @ingroup NKGraph
		 */
		enum class NkGroupError : uint8 {
			NK_GroupError_OK = 0, ///< aucune erreur
			NK_GroupError_Empty_Selection,	///< rien a empaqueter
			NK_GroupError_Unknown_Node,		///< un identifiant de la selection n'est pas dans ce graphe
			NK_GroupError_Unknown_Graph,	///< l'index de graphe n'existe pas dans le document
			NK_GroupError_Name_Taken,		///< un graphe porte deja ce nom
			NK_GroupError_Not_An_Instance,	///< Degrouper appele sur un noeud qui n'en est pas une
			NK_GroupError_Unknown_Subgraph, ///< l'instance nomme un graphe absent
			/** @brief L'instance creerait une boucle de sous-graphes (A instancie B, B instancie A).
			 *  @note Refusee A L'INSERTION (Rodolf, 2026-08-22) : a l'aplatissement, la borne de profondeur
			 *        rendrait « trop-profond » et accuserait le mauvais coupable. */
			NK_GroupError_Recursive,
		};

		/**
		 * @fn NkGroupErrorName
		 * @brief Le nom court d'une raison de refus, pour les messages.
		 * @param e La raison a nommer.
		 * @return Une chaine constante (« ok », « selection-vide », « nom-deja-pris »...).
		 * @ingroup NKGraph
		 */
		inline const char *NkGroupErrorName(NkGroupError e) {
			switch (e) {
				case NkGroupError::NK_GroupError_OK:
					return "ok";
				case NkGroupError::NK_GroupError_Empty_Selection:
					return "selection-vide";
				case NkGroupError::NK_GroupError_Unknown_Node:
					return "noeud-inconnu";
				case NkGroupError::NK_GroupError_Unknown_Graph:
					return "graphe-inconnu";
				case NkGroupError::NK_GroupError_Name_Taken:
					return "nom-deja-pris";
				case NkGroupError::NK_GroupError_Not_An_Instance:
					return "pas-une-instance";
				case NkGroupError::NK_GroupError_Unknown_Subgraph:
					return "sousgraphe-inconnu";
				case NkGroupError::NK_GroupError_Recursive:
					return "recursion-refusee";
			}
			return "?";
		}

		namespace detail {

			// ── L'ORDRE DES PRISES, ET POURQUOI IL EST ECRIT ICI ──────────────
			/// @brief R9, piege 3 : « grouper deux fois la meme selection donne deux
			/// noeuds de formes differentes » si l'ordre emerge du parcours. Il
			/// doit donc venir d'une propriete DU GRAPHE, jamais de l'ordre dans
			/// lequel la main a clique.
			///
			/// L'ordre retenu : position VERTICALE du noeud interne concerne,
			/// puis horizontale, puis l'indice de la prise, puis l'identifiant du
			/// noeud. Les trois derniers ne sont pas de la coquetterie : deux
			/// noeuds peuvent partager une position au pixel pres, et il faut
			/// quand meme que deux executions s'accordent.
			struct GroupRank {
					float32 y = 0.f; ///< position verticale du noeud interne
					float32 x = 0.f; ///< position horizontale
					int32 socket = 0; ///< indice de la prise
					NkNodeId node = NK_NODE_INVALID; ///< le noeud, dernier departage
			};

			/// @brief Dit si le rang `a` passe avant le rang `b` : hauteur, puis abscisse, puis prise, puis noeud.
			inline bool GroupRankBefore(const GroupRank &a, const GroupRank &b) {
				if (a.y != b.y)
					return a.y < b.y;
				if (a.x != b.x)
					return a.x < b.x;
				if (a.socket != b.socket)
					return a.socket < b.socket;
				return a.node < b.node;
			}

			/// @brief Une prise de l'interface en construction.
			struct GroupSocket {
					/// @brief Le cote EXTERIEUR : pour une entree, la prise source hors
					/// de la selection ; pour une sortie, la prise source dans la
					/// selection. C'est LA CLE DE DEDUPLICATION (R9, pieges 1
					/// et 2) : deux fils partant de la meme prise ne font qu'une
					/// prise de groupe.
					NkNodeId srcNode = NK_NODE_INVALID;
					int32 srcSocket = -1; ///< indice de la prise source ; -1 : aucune
					NkString name;					 ///< nom retenu, desambiguise
					NkTypeId type = NK_TYPE_INVALID; ///< dans le registre du PARENT
					GroupRank rank; ///< ou la prise se range dans l'interface
			};

			/// @brief Dit si le noeud `id` est parmi les `n` identifiants de la selection.
			inline bool GroupInSelection(const NkNodeId *sel, uint32 n, NkNodeId id) {
				for (uint32 i = 0; i < n; ++i)
					if (sel[i] == id)
						return true;
				return false;
			}

			/// @brief Cherche une prise deja retenue pour cette source. Rend son index,
			/// ou -1.
			inline int32 GroupFindSocket(const NkVector<GroupSocket> &v, NkNodeId n, int32 s) {
				for (uint32 i = 0; i < (uint32)v.Size(); ++i)
					if (v[i].srcNode == n && v[i].srcSocket == s)
						return (int32)i;
				return -1;
			}

			/// @brief Le nom est celui de la prise INTERNE (R9, piege 4). Deux prises
			/// internes homonymes exigent une desambiguisation, et elle doit etre
			/// stable : elle l'est, parce qu'elle suit l'ordre deja fige.
			inline NkString GroupUniqueName(const NkVector<GroupSocket> &already, const NkString &wanted) {
				bool free = true;
				for (uint32 i = 0; i < (uint32)already.Size(); ++i)
					if (already[i].name == wanted) {
						free = false;
						break;
					}
				if (free)
					return wanted;
				for (uint32 k = 2; k < 1000u; ++k) {
					NkString trial = wanted;
					trial.Append("_");
					// pas de formateur ici : le coeur ne depend que de
					// NkString/NkVector.
					char buf[8];
					uint32 v = k, len = 0;
					char tmp[8];
					while (v && len < 7) {
						tmp[len++] = (char)('0' + (v % 10u));
						v /= 10u;
					}
					for (uint32 i = 0; i < len; ++i)
						buf[i] = tmp[len - 1 - i];
					buf[len] = 0;
					trial.Append(buf);
					bool taken = false;
					for (uint32 i = 0; i < (uint32)already.Size(); ++i)
						if (already[i].name == trial) {
							taken = true;
							break;
						}
					if (!taken)
						return trial;
				}
				return wanted;
			}

			/// @brief Trie les prises par rang (tri par insertion, l'ordre des egales est garde).
			inline void GroupSortSockets(NkVector<GroupSocket> &v) {
				for (uint32 i = 1; i < (uint32)v.Size(); ++i) {
					GroupSocket key = v[i];
					uint32 j = i;
					while (j > 0 && GroupRankBefore(key.rank, v[j - 1].rank)) {
						v[j] = v[j - 1];
						--j;
					}
					v[j] = key;
				}
			}

			/// @brief Recopie le registre de types ET les conversions dirigees du parent
			/// vers l'enfant. Voir l'avertissement en tete de fichier : sans ca,
			/// l'enfant refuse a l'interieur ce que le parent acceptait.
			///
			/// ⚠️ Les IDENTIFIANTS ne sont pas garantis egaux : c'est voulu, et le
			/// controle d'interface de NkGraphDocument compare deja les NOMS pour
			/// cette raison exacte. On rend donc une table de correspondance.
			inline void GroupCopyRegistry(const NkNodeGraph &src, NkNodeGraph &dst) {
				for (NkTypeId t = 1;; ++t) {
					const NkString *n = src.TypeName(t);
					if (!n)
						break;
					if (dst.FindType(n->CStr()) == NK_TYPE_INVALID)
						dst.RegisterType(n->CStr());
				}
				for (uint32 i = 0; i < src.ConversionCount(); ++i) {
					NkTypeId from = NK_TYPE_INVALID, to = NK_TYPE_INVALID;
					if (!src.ConversionAt(i, &from, &to))
						continue;
					const NkString *fn = src.TypeName(from);
					const NkString *tn = src.TypeName(to);
					if (!fn || !tn)
						continue;
					dst.AllowConversion(dst.FindType(fn->CStr()), dst.FindType(tn->CStr()));
				}
			}

			/// @brief Traduit un type d'un registre vers l'autre PAR SON NOM.
			inline NkTypeId GroupTranslateType(const NkNodeGraph &src, const NkNodeGraph &dst, NkTypeId t) {
				const NkString *n = src.TypeName(t);
				return n ? dst.FindType(n->CStr()) : NK_TYPE_INVALID;
			}

			/// @brief La valeur `v` avec son type traduit du registre de `src` vers celui de `dst` ; une valeur absente est rendue telle quelle.
			inline NkGraphValue GroupTranslateValue(const NkNodeGraph &src, const NkNodeGraph &dst,
													const NkGraphValue &v) {
				NkGraphValue o = v;
				if (v.IsSet())
					o.type = GroupTranslateType(src, dst, v.type);
				return o;
			}

			/// @brief Recopie un noeud d'un graphe vers un autre : type, libelle,
			/// position, prises (avec leurs defauts) et proprietes. On ne recopie
			/// PAS l'identifiant : il appartient au graphe qui accueille.
			inline NkNodeId GroupCopyNode(const NkNodeGraph &src, NkNodeGraph &dst, const NkNode &n) {
				const NkNodeId id = dst.AddNode(n.type.CStr(), n.label.CStr());
				if (id == NK_NODE_INVALID)
					return id;
				if (NkNode *p = dst.Find(id)) {
					p->x = n.x;
					p->y = n.y;
					p->subgraph = n.subgraph;
				}
				for (uint32 i = 0; i < (uint32)n.sockets.Size(); ++i) {
					const NkSocket &s = n.sockets[i];
					dst.AddSocket(id, s.name.CStr(), GroupTranslateType(src, dst, s.type), s.dir);
					if (s.defaultValue.IsSet())
						dst.SetSocketDefault(id, s.name.CStr(), s.dir, GroupTranslateValue(src, dst, s.defaultValue));
				}
				for (uint32 i = 0; i < (uint32)n.props.Size(); ++i)
					dst.SetProp(id, n.props[i].name.CStr(), GroupTranslateValue(src, dst, n.props[i].value));
				return id;
			}

			/// @brief Un noeud recopie : son identifiant d'avant et celui d'apres.
			struct GroupMatch {
					NkNodeId before = NK_NODE_INVALID; ///< dans le graphe d'origine
					NkNodeId after = NK_NODE_INVALID; ///< dans le graphe d'accueil
			};

			/// @brief Le nouvel identifiant du noeud `a` d'apres la table, NK_NODE_INVALID s'il n'y est pas.
			inline NkNodeId GroupFollows(const NkVector<GroupMatch> &m, NkNodeId a) {
				for (uint32 i = 0; i < (uint32)m.Size(); ++i)
					if (m[i].before == a)
						return m[i].after;
				return NK_NODE_INVALID;
			}

			/// @brief Le nom de la prise `s` du noeud, nul si le noeud manque ou si l'indice sort des bornes.
			inline const char *GroupSocketName(const NkNode *n, int32 s) {
				if (!n || s < 0 || s >= (int32)n->sockets.Size())
					return nullptr;
				return n->sockets[(uint32)s].name.CStr();
			}

		} // namespace detail

	} // namespace graph
} // namespace nkentseu

#include "NKGraph/NkGraphGroup.inl"

#endif // __NKENTSEU_NKGRAPH_NKGRAPHGROUP_H__
