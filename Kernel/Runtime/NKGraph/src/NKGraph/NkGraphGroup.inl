// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

// -----------------------------------------------------------------------------
// @File    NkGraphGroup.inl
// @Brief   Implantation de REGROUPER / DEGROUPER.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

namespace nkentseu {
	namespace graph {

		namespace detail {

			// Un fil qui traverse la frontiere de la selection.
			struct GroupCrossing {
					NkNodeId from = NK_NODE_INVALID;
					int32 fromSocket = -1;
					NkNodeId to = NK_NODE_INVALID;
					int32 toSocket = -1;
					int32 socket = -1; ///< index dans `inputs` ou `outputs`
			};

			// Le rang d'un noeud, pour l'ordre deterministe des prises.
			inline GroupRank GroupRankOf(const NkNodeGraph &g, NkNodeId n, int32 socket) {
				GroupRank r;
				const NkNode *p = g.Find(n);
				if (p) {
					r.y = p->y;
					r.x = p->x;
				}
				r.socket = socket;
				r.node = n;
				return r;
			}

		} // namespace detail

		// ── POSER UNE INSTANCE, EN REFUSANT LA RECURSION TOUT DE SUITE ───────
		//
		// C'est LA PORTE par laquelle une instance doit entrer. Le champ
		// `NkNode::subgraph` reste public -- on peut donc toujours fabriquer une
		// instance a la main et contourner ce controle. ⚠️ C'EST EXACTEMENT
		// POURQUOI LE CONTROLE A L'APLATISSEMENT RESTE EN PLACE, et il ne doit
		// pas etre retire sous pretexte que celui-ci existe : un graphe peut
		// arriver par un FICHIER sans jamais passer par une insertion. Deux
		// filets a deux endroits, pour deux chemins differents.

		namespace detail {

			// Existe-t-il une chaine d'instances de `start` jusqu'a `target` ?
			// C'est la question qui distingue la boucle a deux maillons -- A
			// instancie B, B instancie A -- de la simple auto-instanciation. Un
			// controle qui ne regarderait que le voisin immediat laisserait
			// passer la premiere.
			inline bool GroupReached(const NkGraphDocument &doc, uint32 start, uint32 target, NkVector<uint32> &seen) {
				if (start == target)
					return true;
				for (uint32 i = 0; i < (uint32)seen.Size(); ++i)
					if (seen[i] == start)
						return false; // deja explore : pas de boucle infinie ICI non plus
				seen.PushBack(start);
				if (start >= doc.GraphCount())
					return false;
				const NkNodeGraph &g = doc.GraphAt(start);
				for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
					const NkNode *n = g.RawNodeAt(i);
					if (!n || !n->alive || !(n->type == NkString(NK_NODE_INSTANCE)))
						continue;
					const int32 next = doc.FindGraph(n->subgraph.CStr());
					if (next < 0)
						continue; // sous-graphe absent : c'est un AUTRE defaut, pas le notre
					if (GroupReached(doc, (uint32)next, target, seen))
						return true;
				}
				return false;
			}

		} // namespace detail

		/**
		 * @fn NkPlaceInstance
		 * @brief Pose dans un graphe une instance d'un sous-graphe, en refusant tout de suite la recursion.
		 * @param doc Le document qui contient les deux graphes.
		 * @param graphIdx Index du graphe qui recoit l'instance.
		 * @param nameOfUnderGraph Nom du graphe a instancier.
		 * @param outInstance Recoit l'identifiant du noeud pose (NK_NODE_INVALID en cas de refus) ; peut etre nul.
		 * @return NkGroupError::NK_GroupError_OK, ou NK_GroupError_Unknown_Graph, NK_GroupError_Unknown_Subgraph,
		 * NK_GroupError_Recursive (le document n'est alors pas touche).
		 * @note Les sockets de l'instance se deduisent des noeuds d'entree et de sortie du sous-graphe ; ses types
		 *       et conversions sont recopies chez le parent avant la pose.
		 * @ingroup NKGraph
		 */
		inline NkGroupError NkPlaceInstance(NkGraphDocument &doc, uint32 graphIdx, const char *nameOfUnderGraph,
											NkNodeId *outInstance = nullptr) {
			if (outInstance)
				*outInstance = NK_NODE_INVALID;
			if (graphIdx >= doc.GraphCount())
				return NkGroupError::NK_GroupError_Unknown_Graph;
			const int32 ci = doc.FindGraph(nameOfUnderGraph);
			if (ci < 0)
				return NkGroupError::NK_GroupError_Unknown_Subgraph;
			const uint32 childIdx = (uint32)ci;

			// LE CONTROLE, ET IL EST POSE AVANT TOUTE MODIFICATION. Un refus qui
			// aurait deja cree le noeud laisserait une instance orpheline
			// derriere lui -- meme piege que « prototype-inconnu », ou le code de
			// retour seul ne suffisait pas.
			{
				NkVector<uint32> seen;
				if (detail::GroupReached(doc, childIdx, graphIdx, seen))
					return NkGroupError::NK_GroupError_Recursive;
			}

			// Les types du sous-graphe doivent exister chez le parent, sinon les
			// prises de l'instance naitraient invalides -- et le controle
			// d'interface de `BuildPlan` les refuserait plus tard, loin d'ici.
			detail::GroupCopyRegistry(doc.GraphAt(childIdx), doc.GraphAt(graphIdx));

			const NkNodeId inst = doc.GraphAt(graphIdx).AddNode(NK_NODE_INSTANCE, nameOfUnderGraph);
			if (NkNode *p = doc.GraphAt(graphIdx).Find(inst))
				p->subgraph = NkString(nameOfUnderGraph);

			// L'interface se DEDUIT de la frontiere du sous-graphe (R9) : le
			// noeud d'entree porte des prises de SORTIE, qui deviennent les
			// ENTREES de l'instance. Recopier le sens tel quel mettrait toutes
			// les prises a l'envers.
			for (uint32 i = 0; i < doc.GraphAt(childIdx).RawNodeCount(); ++i) {
				const NkNode *nd = doc.GraphAt(childIdx).RawNodeAt(i);
				if (!nd || !nd->alive)
					continue;
				const bool isIn = nd->type == NkString(NK_NODE_GROUP_IN);
				const bool isOut = nd->type == NkString(NK_NODE_GROUP_OUT);
				if (!isIn && !isOut)
					continue;
				for (uint32 k = 0; k < (uint32)nd->sockets.Size(); ++k) {
					const NkSocket &sk = nd->sockets[k];
					if (isIn && sk.dir != NkSocketDir::NK_SocketDir_Output)
						continue;
					if (isOut && sk.dir != NkSocketDir::NK_SocketDir_Input)
						continue;
					const NkTypeId t =
						detail::GroupTranslateType(doc.GraphAt(childIdx), doc.GraphAt(graphIdx), sk.type);
					doc.GraphAt(graphIdx).AddSocket(inst, sk.name.CStr(), t,
													isIn ? NkSocketDir::NK_SocketDir_Input
														 : NkSocketDir::NK_SocketDir_Output);
				}
			}

			if (outInstance)
				*outInstance = inst;
			return NkGroupError::NK_GroupError_OK;
		}

		// ── REGROUPER ────────────────────────────────────────────────────────
		//
		// L'ordre des etapes n'est pas negociable, et chacune depend de la
		// precedente :
		//   1. valider — AVANT de toucher au document, pour qu'un refus ne
		//      laisse rien derriere lui ;
		//   2. calculer la frontiere sur le graphe INTACT ;
		//   3. creer le sous-graphe et y recopier la selection ;
		//   4. relever les extremites EXTERIEURES pendant qu'elles existent
		//      encore ;
		//   5. seulement alors, supprimer et remplacer par l'instance.
		//
		// ⚠️ `doc.AddGraph()` peut REALLOUER la table des graphes : toute
		// reference obtenue par `GraphAt()` AVANT cet appel devient pendante.
		// C'est pour ca qu'on ne garde aucune reference longue ici et qu'on
		// redemande le graphe apres la creation. Le defaut serait silencieux et
		// dependrait de la capacite du vecteur — donc invisible sur les petits
		// documents, et brutal sur les gros.
		/**
		 * @fn NkGroup
		 * @brief Regroupe une selection de noeuds dans un nouveau sous-graphe, remplace par une instance.
		 * @param doc Le document ; il recoit le nouveau graphe.
		 * @param graphIdx Index du graphe ou se trouve la selection.
		 * @param sel Les identifiants des noeuds selectionnes.
		 * @param n Le nombre d'identifiants dans `sel`.
		 * @param name Le nom du nouveau sous-graphe ; il doit etre libre et non vide.
		 * @param outInstance Recoit l'identifiant de l'instance posee (NK_NODE_INVALID en cas de refus) ; peut etre
		 * nul.
		 * @return NkGroupError::NK_GroupError_OK, ou la raison du refus (rien n'est alors modifie).
		 * @note Les entrees et sorties du groupe se DEDUISENT des fils qui traversent la frontiere ; deux fils
		 *       partant de la meme prise exterieure ne font qu'une entree.
		 * @note Un nom vide rend NK_GroupError_Name_Taken, comme un nom deja pris.
		 * @ingroup NKGraph
		 */
		inline NkGroupError NkGroup(NkGraphDocument &doc, uint32 graphIdx, const NkNodeId *sel, uint32 n,
									const char *name, NkNodeId *outInstance = nullptr) {
			if (outInstance)
				*outInstance = NK_NODE_INVALID;
			if (graphIdx >= doc.GraphCount())
				return NkGroupError::NK_GroupError_Unknown_Graph;
			if (!sel || n == 0)
				return NkGroupError::NK_GroupError_Empty_Selection;
			if (!name || !name[0] || doc.FindGraph(name) >= 0)
				return NkGroupError::NK_GroupError_Name_Taken;
			for (uint32 i = 0; i < n; ++i)
				if (!doc.GraphAt(graphIdx).Find(sel[i]))
					return NkGroupError::NK_GroupError_Unknown_Node;

			// ── 2. la frontiere ──────────────────────────────────────────
			NkVector<detail::GroupSocket> inputs, outputs;
			NkVector<detail::GroupCrossing> incoming, outgoing;
			{
				const NkNodeGraph &g = doc.GraphAt(graphIdx);
				for (uint32 i = 0; i < g.LinkCount(); ++i) {
					const NkLink *l = g.LinkAt(i);
					if (!l || !l->alive)
						continue;
					const bool insideFrom = detail::GroupInSelection(sel, n, l->fromNode);
					const bool insideTo = detail::GroupInSelection(sel, n, l->toNode);
					detail::GroupCrossing c;
					c.from = l->fromNode;
					c.fromSocket = l->fromSocket;
					c.to = l->toNode;
					c.toSocket = l->toSocket;
					if (!insideFrom && insideTo)
						incoming.PushBack(c);
					else if (insideFrom && !insideTo)
						outgoing.PushBack(c);
					// dedans->dedans : reste a l'interieur ; dehors->dehors : ne
					// nous concerne pas. Ce sont les deux dernieres lignes du
					// tableau de R9, et elles n'ont rien a faire ici.
				}

				// ENTREES : la cle de deduplication est la PRISE SOURCE
				// EXTERIEURE. Deux fils partant de la meme prise ne font qu'une
				// entree — sans ca, grouper une constante partagee par cinq
				// noeuds creerait cinq entrees identiques.
				for (uint32 i = 0; i < (uint32)incoming.Size(); ++i) {
					detail::GroupCrossing &c = incoming[i];
					// le rang, le nom et le TYPE viennent du cote INTERNE : c'est
					// ce que le groupe consomme.
					const detail::GroupRank r = detail::GroupRankOf(g, c.to, c.toSocket);
					const NkNode *dst = g.Find(c.to);
					int32 idx = detail::GroupFindSocket(inputs, c.from, c.fromSocket);
					if (idx < 0) {
						detail::GroupSocket p;
						p.srcNode = c.from;
						p.srcSocket = c.fromSocket;
						p.rank = r;
						if (dst && c.toSocket >= 0 && c.toSocket < (int32)dst->sockets.Size()) {
							p.name = dst->sockets[(uint32)c.toSocket].name;
							p.type = dst->sockets[(uint32)c.toSocket].type;
						}
						inputs.PushBack(p);
						idx = (int32)inputs.Size() - 1;
					} else if (detail::GroupRankBefore(r, inputs[(uint32)idx].rank)) {
						// Le REPRESENTANT est la destination interne la plus
						// haute. Sans cette regle, le nom de la prise
						// dependrait de l'ordre des liens dans la table.
						inputs[(uint32)idx].rank = r;
						if (dst && c.toSocket >= 0 && c.toSocket < (int32)dst->sockets.Size()) {
							inputs[(uint32)idx].name = dst->sockets[(uint32)c.toSocket].name;
							inputs[(uint32)idx].type = dst->sockets[(uint32)c.toSocket].type;
						}
					}
					c.socket = idx;
				}

				// SORTIES : meme raisonnement, la cle est la prise source
				// INTERNE. Une sortie interne alimentant trois noeuds exterieurs
				// ne fait qu'une sortie.
				for (uint32 i = 0; i < (uint32)outgoing.Size(); ++i) {
					detail::GroupCrossing &c = outgoing[i];
					const detail::GroupRank r = detail::GroupRankOf(g, c.from, c.fromSocket);
					const NkNode *src = g.Find(c.from);
					int32 idx = detail::GroupFindSocket(outputs, c.from, c.fromSocket);
					if (idx < 0) {
						detail::GroupSocket p;
						p.srcNode = c.from;
						p.srcSocket = c.fromSocket;
						p.rank = r;
						if (src && c.fromSocket >= 0 && c.fromSocket < (int32)src->sockets.Size()) {
							p.name = src->sockets[(uint32)c.fromSocket].name;
							p.type = src->sockets[(uint32)c.fromSocket].type;
						}
						outputs.PushBack(p);
						idx = (int32)outputs.Size() - 1;
					}
					c.socket = idx;
				}
			}

			// L'ORDRE, puis la desambiguisation des homonymes DANS cet ordre —
			// c'est ce qui la rend stable elle aussi (R9, pieges 3 et 4).
			// ⚠️ Le tri deplace les elements : les index `socket` releves plus haut
			// deviennent faux. On les rattrape par la CLE (prise source), qui,
			// elle, ne bouge pas.
			detail::GroupSortSockets(inputs);
			detail::GroupSortSockets(outputs);
			for (uint32 i = 0; i < (uint32)incoming.Size(); ++i)
				incoming[i].socket = detail::GroupFindSocket(inputs, incoming[i].from, incoming[i].fromSocket);
			for (uint32 i = 0; i < (uint32)outgoing.Size(); ++i)
				outgoing[i].socket = detail::GroupFindSocket(outputs, outgoing[i].from, outgoing[i].fromSocket);
			{
				NkVector<detail::GroupSocket> seen;
				for (uint32 i = 0; i < (uint32)inputs.Size(); ++i) {
					inputs[i].name = detail::GroupUniqueName(seen, inputs[i].name);
					seen.PushBack(inputs[i]);
				}
				NkVector<detail::GroupSocket> seen2;
				for (uint32 i = 0; i < (uint32)outputs.Size(); ++i) {
					outputs[i].name = detail::GroupUniqueName(seen2, outputs[i].name);
					seen2.PushBack(outputs[i]);
				}
			}

			// ── 3. le sous-graphe ────────────────────────────────────────
			// A partir d'ici, plus aucune reference n'est gardee au-dela de
			// l'appel qui l'a produite.
			const uint32 childIdx = doc.AddGraph(name);
			detail::GroupCopyRegistry(doc.GraphAt(graphIdx), doc.GraphAt(childIdx));

			NkVector<detail::GroupMatch> match;
			float32 minX = 0.f, maxX = 0.f, sumX = 0.f, sumY = 0.f;
			for (uint32 i = 0; i < n; ++i) {
				const NkNode *src = doc.GraphAt(graphIdx).Find(sel[i]);
				if (!src)
					continue;
				if (i == 0) {
					minX = maxX = src->x;
				} else {
					if (src->x < minX)
						minX = src->x;
					if (src->x > maxX)
						maxX = src->x;
				}
				sumX += src->x;
				sumY += src->y;
				detail::GroupMatch m;
				m.before = sel[i];
				m.after = detail::GroupCopyNode(doc.GraphAt(graphIdx), doc.GraphAt(childIdx), *src);
				match.PushBack(m);
			}

			// les liens PUREMENT INTERNES, recopies tels quels
			{
				const NkNodeGraph &g = doc.GraphAt(graphIdx);
				for (uint32 i = 0; i < g.LinkCount(); ++i) {
					const NkLink *l = g.LinkAt(i);
					if (!l || !l->alive)
						continue;
					if (!detail::GroupInSelection(sel, n, l->fromNode) || !detail::GroupInSelection(sel, n, l->toNode))
						continue;
					const char *a = detail::GroupSocketName(g.Find(l->fromNode), l->fromSocket);
					const char *b = detail::GroupSocketName(g.Find(l->toNode), l->toSocket);
					if (!a || !b)
						continue;
					doc.GraphAt(childIdx).Connect(detail::GroupFollows(match, l->fromNode), a,
												  detail::GroupFollows(match, l->toNode), b);
				}
			}

			// les deux noeuds de frontiere. Leurs prises SONT l'interface vue de
			// l'exterieur — c'est la solution de Blender, et elle evite
			// d'inventer un second mecanisme.
			const NkNodeId edgeIn = doc.GraphAt(childIdx).AddNode(NK_NODE_GROUP_IN, "Entrees du groupe");
			const NkNodeId edgeOut = doc.GraphAt(childIdx).AddNode(NK_NODE_GROUP_OUT, "Sorties du groupe");
			if (NkNode *p = doc.GraphAt(childIdx).Find(edgeIn)) {
				p->x = minX - 200.f;
				p->y = sumY / (float32)(n ? n : 1u);
			}
			if (NkNode *p = doc.GraphAt(childIdx).Find(edgeOut)) {
				p->x = maxX + 200.f;
				p->y = sumY / (float32)(n ? n : 1u);
			}
			for (uint32 i = 0; i < (uint32)inputs.Size(); ++i) {
				// Le noeud d'ENTREE du groupe porte des prises de SORTIE : il
				// alimente l'interieur. Sur l'instance, ce seront des entrees.
				const NkTypeId t =
					detail::GroupTranslateType(doc.GraphAt(graphIdx), doc.GraphAt(childIdx), inputs[i].type);
				doc.GraphAt(childIdx).AddSocket(edgeIn, inputs[i].name.CStr(), t, NkSocketDir::NK_SocketDir_Output);
			}
			for (uint32 i = 0; i < (uint32)outputs.Size(); ++i) {
				const NkTypeId t =
					detail::GroupTranslateType(doc.GraphAt(graphIdx), doc.GraphAt(childIdx), outputs[i].type);
				doc.GraphAt(childIdx).AddSocket(edgeOut, outputs[i].name.CStr(), t, NkSocketDir::NK_SocketDir_Input);
			}

			// et le cablage interieur de la frontiere. Un croisement entrant se
			// rebranche sur la prise du groupe ; PLUSIEURS croisements peuvent
			// partager la meme prise, et c'est exactement le but.
			for (uint32 i = 0; i < (uint32)incoming.Size(); ++i) {
				const detail::GroupCrossing &c = incoming[i];
				if (c.socket < 0)
					continue;
				const char *b = detail::GroupSocketName(doc.GraphAt(graphIdx).Find(c.to), c.toSocket);
				if (!b)
					continue;
				doc.GraphAt(childIdx).Connect(edgeIn, inputs[(uint32)c.socket].name.CStr(),
											  detail::GroupFollows(match, c.to), b);
			}
			for (uint32 i = 0; i < (uint32)outgoing.Size(); ++i) {
				const detail::GroupCrossing &c = outgoing[i];
				if (c.socket < 0)
					continue;
				const char *a = detail::GroupSocketName(doc.GraphAt(graphIdx).Find(c.from), c.fromSocket);
				if (!a)
					continue;
				doc.GraphAt(childIdx).Connect(detail::GroupFollows(match, c.from), a, edgeOut,
											  outputs[(uint32)c.socket].name.CStr());
			}

			// ── 4. les extremites EXTERIEURES, relevees PAR LEUR NOM pendant
			//       que les noeuds existent encore ────────────────────────
			NkVector<NkString> nameSourceExt; ///< par entree
			NkVector<NkNodeId> nodeSourceExt;
			for (uint32 i = 0; i < (uint32)inputs.Size(); ++i) {
				const char *a =
					detail::GroupSocketName(doc.GraphAt(graphIdx).Find(inputs[i].srcNode), inputs[i].srcSocket);
				nameSourceExt.PushBack(NkString(a ? a : ""));
				nodeSourceExt.PushBack(inputs[i].srcNode);
			}
			NkVector<NkString> nameDestExt; ///< par croisement sortant
			NkVector<NkNodeId> nodeDestExt;
			for (uint32 i = 0; i < (uint32)outgoing.Size(); ++i) {
				const char *b =
					detail::GroupSocketName(doc.GraphAt(graphIdx).Find(outgoing[i].to), outgoing[i].toSocket);
				nameDestExt.PushBack(NkString(b ? b : ""));
				nodeDestExt.PushBack(outgoing[i].to);
			}

			// ── 5. remplacer ─────────────────────────────────────────────
			for (uint32 i = 0; i < n; ++i)
				doc.GraphAt(graphIdx).RemoveNode(sel[i]);

			const NkNodeId inst = doc.GraphAt(graphIdx).AddNode(NK_NODE_INSTANCE, name);
			if (NkNode *p = doc.GraphAt(graphIdx).Find(inst)) {
				p->subgraph = NkString(name);
				p->x = sumX / (float32)n;
				p->y = sumY / (float32)n;
			}
			for (uint32 i = 0; i < (uint32)inputs.Size(); ++i)
				doc.GraphAt(graphIdx).AddSocket(inst, inputs[i].name.CStr(), inputs[i].type,
												NkSocketDir::NK_SocketDir_Input);
			for (uint32 i = 0; i < (uint32)outputs.Size(); ++i)
				doc.GraphAt(graphIdx).AddSocket(inst, outputs[i].name.CStr(), outputs[i].type,
												NkSocketDir::NK_SocketDir_Output);

			for (uint32 i = 0; i < (uint32)inputs.Size(); ++i) {
				if (nameSourceExt[i].Size() == 0)
					continue;
				doc.GraphAt(graphIdx).Connect(nodeSourceExt[i], nameSourceExt[i].CStr(), inst, inputs[i].name.CStr());
			}
			for (uint32 i = 0; i < (uint32)outgoing.Size(); ++i) {
				if (outgoing[i].socket < 0 || nameDestExt[i].Size() == 0)
					continue;
				doc.GraphAt(graphIdx).Connect(inst, outputs[(uint32)outgoing[i].socket].name.CStr(), nodeDestExt[i],
											  nameDestExt[i].CStr());
			}

			if (outInstance)
				*outInstance = inst;
			return NkGroupError::NK_GroupError_OK;
		}

		// ── DEGROUPER ────────────────────────────────────────────────────────
		//
		// L'inverse EXACT, et le critere d'acceptation de R9 en depend :
		// grouper puis degrouper doit rendre le graphe identique, aux
		// identifiants pres.
		//
		// ⚠️ CE QUE `Degrouper` NE FAIT PAS, ecrit ici pour que ce ne soit pas
		// une surprise : il ne SUPPRIME PAS la definition du sous-graphe. Deux
		// raisons, et la seconde est la vraie. D'abord d'autres instances
		// peuvent encore la designer. Ensuite `NkGraphDocument` range ses
		// graphes dans un vecteur indexe : en retirer un DECALERAIT les index de
		// tous les suivants, et chaque `graph` deja range dans un NkEvalStep
		// designerait alors le mauvais graphe. Une definition orpheline est un
		// desagrement ; un index qui glisse est un defaut plausible et faux.
		// La purge des definitions inutilisees est une operation A PART.
		/**
		 * @fn NkUngroup
		 * @brief Degroupe : remplace une instance par une copie des noeuds de son sous-graphe, rebranchee.
		 * @param doc Le document qui contient le graphe et le sous-graphe.
		 * @param graphIdx Index du graphe qui contient l'instance.
		 * @param instance Identifiant du noeud d'instance.
		 * @return NkGroupError::NK_GroupError_OK, ou NK_GroupError_Unknown_Graph, NK_GroupError_Unknown_Node,
		 * NK_GroupError_Not_An_Instance, NK_GroupError_Unknown_Subgraph.
		 * @note Ne supprime PAS la definition du sous-graphe : d'autres instances peuvent la designer, et la
		 *       retirer decalerait les index de tous les graphes suivants.
		 * @ingroup NKGraph
		 */
		inline NkGroupError NkUngroup(NkGraphDocument &doc, uint32 graphIdx, NkNodeId instance) {
			if (graphIdx >= doc.GraphCount())
				return NkGroupError::NK_GroupError_Unknown_Graph;
			const NkNode *inst = doc.GraphAt(graphIdx).Find(instance);
			if (!inst)
				return NkGroupError::NK_GroupError_Unknown_Node;
			if (!(inst->type == NkString(NK_NODE_INSTANCE)))
				return NkGroupError::NK_GroupError_Not_An_Instance;
			const int32 ci = doc.FindGraph(inst->subgraph.CStr());
			if (ci < 0)
				return NkGroupError::NK_GroupError_Unknown_Subgraph;
			const uint32 childIdx = (uint32)ci;

			// Les branchements exterieurs de l'instance, releves PAR NOM.
			NkVector<NkString> nameSocketIn, nameSocketOut;
			NkVector<NkNodeId> srcExt;
			NkVector<NkString> srcExtSocket;
			{
				const NkNodeGraph &g = doc.GraphAt(graphIdx);
				const NkNode *p = g.Find(instance);
				for (uint32 i = 0; i < (uint32)p->sockets.Size(); ++i) {
					if (p->sockets[i].dir != NkSocketDir::NK_SocketDir_Input)
						continue;
					nameSocketIn.PushBack(p->sockets[i].name);
					const NkLink *l = g.IncomingOf(instance, (int32)i);
					if (l) {
						srcExt.PushBack(l->fromNode);
						const char *a = detail::GroupSocketName(g.Find(l->fromNode), l->fromSocket);
						srcExtSocket.PushBack(NkString(a ? a : ""));
					} else {
						srcExt.PushBack(NK_NODE_INVALID);
						srcExtSocket.PushBack(NkString(""));
					}
				}
				for (uint32 i = 0; i < (uint32)p->sockets.Size(); ++i)
					if (p->sockets[i].dir == NkSocketDir::NK_SocketDir_Output)
						nameSocketOut.PushBack(p->sockets[i].name);
			}
			// et les destinataires exterieurs de chaque sortie — il peut y en
			// avoir PLUSIEURS pour une seule prise, c'est tout l'interet de la
			// deduplication faite au regroupement.
			NkVector<NkString> destSocketNames; ///< nom de la prise du groupe
			NkVector<NkNodeId> destNode;		///< noeud exterieur
			NkVector<NkString> destSocket;		///< sa prise
			{
				const NkNodeGraph &g = doc.GraphAt(graphIdx);
				for (uint32 i = 0; i < g.LinkCount(); ++i) {
					const NkLink *l = g.LinkAt(i);
					if (!l || !l->alive || l->fromNode != instance)
						continue;
					const char *a = detail::GroupSocketName(g.Find(instance), l->fromSocket);
					const char *b = detail::GroupSocketName(g.Find(l->toNode), l->toSocket);
					if (!a || !b)
						continue;
					destSocketNames.PushBack(NkString(a));
					destNode.PushBack(l->toNode);
					destSocket.PushBack(NkString(b));
				}
			}

			// Le registre de l'enfant peut porter des types que le parent
			// n'a pas — un groupe importe, par exemple. On complete, sans
			// jamais retirer.
			detail::GroupCopyRegistry(doc.GraphAt(childIdx), doc.GraphAt(graphIdx));

			// Recopier tout l'interieur SAUF les deux noeuds de frontiere.
			NkVector<detail::GroupMatch> match;
			NkNodeId edgeIn = NK_NODE_INVALID, edgeOut = NK_NODE_INVALID;
			{
				const uint32 raw = doc.GraphAt(childIdx).RawNodeCount();
				for (uint32 i = 0; i < raw; ++i) {
					const NkNode *nd = doc.GraphAt(childIdx).RawNodeAt(i);
					if (!nd || !nd->alive)
						continue;
					if (nd->type == NkString(NK_NODE_GROUP_IN)) {
						edgeIn = nd->id;
						continue;
					}
					if (nd->type == NkString(NK_NODE_GROUP_OUT)) {
						edgeOut = nd->id;
						continue;
					}
					detail::GroupMatch m;
					m.before = nd->id;
					m.after = detail::GroupCopyNode(doc.GraphAt(childIdx), doc.GraphAt(graphIdx), *nd);
					match.PushBack(m);
				}
			}

			// les liens interieurs qui ne touchent pas la frontiere
			{
				const NkNodeGraph &c = doc.GraphAt(childIdx);
				for (uint32 i = 0; i < c.LinkCount(); ++i) {
					const NkLink *l = c.LinkAt(i);
					if (!l || !l->alive)
						continue;
					if (l->fromNode == edgeIn || l->toNode == edgeOut)
						continue;
					const char *a = detail::GroupSocketName(c.Find(l->fromNode), l->fromSocket);
					const char *b = detail::GroupSocketName(c.Find(l->toNode), l->toSocket);
					if (!a || !b)
						continue;
					doc.GraphAt(graphIdx).Connect(detail::GroupFollows(match, l->fromNode), a,
												  detail::GroupFollows(match, l->toNode), b);
				}
			}

			// la frontiere d'ENTREE : ce que la prise du groupe alimentait a
			// l'interieur est desormais alimente par la source exterieure.
			{
				const NkNodeGraph &c = doc.GraphAt(childIdx);
				for (uint32 i = 0; i < c.LinkCount(); ++i) {
					const NkLink *l = c.LinkAt(i);
					if (!l || !l->alive || l->fromNode != edgeIn)
						continue;
					const char *nameSocket = detail::GroupSocketName(c.Find(edgeIn), l->fromSocket);
					const char *b = detail::GroupSocketName(c.Find(l->toNode), l->toSocket);
					if (!nameSocket || !b)
						continue;
					for (uint32 k = 0; k < (uint32)nameSocketIn.Size(); ++k) {
						if (!(nameSocketIn[k] == NkString(nameSocket)))
							continue;
						if (srcExt[k] == NK_NODE_INVALID || srcExtSocket[k].Size() == 0)
							break;
						doc.GraphAt(graphIdx).Connect(srcExt[k], srcExtSocket[k].CStr(),
													  detail::GroupFollows(match, l->toNode), b);
						break;
					}
				}
			}

			// la frontiere de SORTIE : ce qui alimentait la prise du groupe
			// alimente maintenant TOUS les destinataires exterieurs.
			{
				const NkNodeGraph &c = doc.GraphAt(childIdx);
				for (uint32 i = 0; i < c.LinkCount(); ++i) {
					const NkLink *l = c.LinkAt(i);
					if (!l || !l->alive || l->toNode != edgeOut)
						continue;
					const char *nameSocket = detail::GroupSocketName(c.Find(edgeOut), l->toSocket);
					const char *a = detail::GroupSocketName(c.Find(l->fromNode), l->fromSocket);
					if (!nameSocket || !a)
						continue;
					for (uint32 k = 0; k < (uint32)destSocketNames.Size(); ++k) {
						if (!(destSocketNames[k] == NkString(nameSocket)))
							continue;
						doc.GraphAt(graphIdx).Connect(detail::GroupFollows(match, l->fromNode), a, destNode[k],
													  destSocket[k].CStr());
					}
				}
			}

			doc.GraphAt(graphIdx).RemoveNode(instance);
			return NkGroupError::NK_GroupError_OK;
		}

	} // namespace graph
} // namespace nkentseu
