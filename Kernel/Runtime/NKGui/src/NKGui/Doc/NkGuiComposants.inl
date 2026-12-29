// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------

/**
 * @file NkGuiComposants.inl
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le développement des composants, et les trois refus qu'il sait dire.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-composants.md
 * @ingroup NKGui
 */

namespace nkentseu {
	namespace nkgui {

		namespace detail {

			/// Cherche une définition par son nom. Rend nullptr si le nom n'est pas
			/// un composant — ce n'est PAS une faute : c'est probablement un rôle
			/// du vocabulaire, ou un rôle inconnu que le monteur comptera.
			inline const NkGCDefinition *NkGCFind(const NkVector<NkGCDefinition> &defs, NkStringView name) noexcept {
				for (uint32 i = 0; i < (uint32)defs.Size(); ++i)
					if (NkGCWordEqual(name, defs[i].name.CStr()))
						return &defs[i];
				return nullptr;
			}

			/// Vrai si `nom` figure dans la pile d'instanciation en cours.
			inline bool NkGCInStack(const NkVector<NkString> &stack, NkStringView name) noexcept {
				for (uint32 i = 0; i < (uint32)stack.Size(); ++i)
					if (NkGCWordEqual(name, stack[i].CStr()))
						return true;
				return false;
			}

			/// Les blocs `behavior` d'une définition, copiés et réécrits pour une
			/// instance. Ils sont rendus à l'appelant, qui les posera au niveau du
			/// document : un `behavior` n'est pas un widget, il ne vit pas dans
			/// l'arbre des widgets.
			inline void NkGCBehaviorsOf(const NkArchive &def, const NkString &instance, const NkGCRename &ren,
										NkVector<NkArchiveNode> &output, NkGuiComponentsReport &rap) noexcept {
				const NkArchiveNode *body = NkGCBody(def);
				if (!body)
					return;
				for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
					const NkArchiveNode &n = body->array[i];
					if (!n.IsObject() || !n.object)
						continue;
					const NkStringView t = NkGuiArchive::TypeOf(*n.object);
					// `animation` et `callback` voyagent aussi : le format les
					// porte, et les jeter ici les ferait disparaître du document
					// développé alors que l'auteur les a écrits. Le monteur les
					// compte sans les jouer -- c'est SON affaire, pas la nôtre.
					const bool isSection =
						NkGCWordEqual(t, "behavior") || NkGCWordEqual(t, "animation") || NkGCWordEqual(t, "callback");
					if (!isSection)
						continue;

					NkArchiveNode copy = n; // copie profonde
					NkArchive &block = *copy.object;

					// L'identifiant du bloc suit le même renommage que les widgets :
					// un `behavior "bouton"` devient `behavior "monInstance"` quand
					// `bouton` est la racine, ou `behavior "monInstance.case"` sinon.
					const NkStringView id = NkGuiArchive::IdOf(block);
					if (id.Size() > 0u) {
						NkString old(id);
						bool found = false;
						for (uint32 k = 0; k < (uint32)ren.before.Size() && !found; ++k) {
							if (old.Compare(ren.before[k].CStr()) == 0) {
								NkGCSetId(block, ren.after[k]);
								found = true;
							}
						}
						if (!found) {
							// Le bloc nomme quelque chose que le composant ne déclare
							// pas : on préfixe quand même, sinon deux instances
							// partageraient le même `behavior`.
							NkString fresh = instance;
							fresh += ".";
							fresh += old;
							NkGCSetId(block, fresh);
						}
					}

					rap.rewrittenReferences += NkGCRewriteBody(block, ren);
					output.PushBack(copy);
					++rap.copiedBehaviors;
				}
			}

			/// Développe un sous-arbre de widgets. Rend le nombre d'instances
			/// développées. `aSet` reçoit les sections (`behavior`...) que les
			/// instances apportent et qui doivent remonter au document.
			inline void NkGCExpandBody(NkArchiveNode &body, const NkVector<NkGCDefinition> &defs,
									   NkVector<NkString> &stack, NkVector<NkArchiveNode> &aSet,
									   NkGuiComponentsReport &rap) noexcept;

			// ═════════════════════════════════════════════════════════════════
			//  P9 — REMPLIR LES `Slot` DU PATRON AVEC LES ENFANTS DE L'INSTANCE
			// ═════════════════════════════════════════════════════════════════
			//  Rend le nombre de `Slot` REMPLIS. Zéro peut vouloir dire deux
			//  choses — « aucun `Slot` » ou « aucun enfant » — et c'est
			//  l'appelant qui les distingue, parce que lui seul sait si
			//  l'instance en avait.
			//
			//  ⚠️ UN `Slot` NON REMPLI EST RETIRÉ, PAS LAISSÉ. `Slot` n'est pas
			//     un rôle du monteur : le laisser dans l'arbre ferait compter un
			//     rôle inconnu, et **un rôle inconnu fait refuser le document
			//     entier**, ses voisins valides compris. Un emplacement vide doit
			//     ne rien laisser — et se compter.
			//
			//  ⚠️ ET LES ENFANTS NE SE DUPLIQUENT PAS. S'il y a plusieurs `Slot`,
			//     le PREMIER reçoit les enfants et les suivants sont vides. Les
			//     recopier partout produirait des identifiants en double, donc
			//     des `behavior` qui désignent deux widgets — un défaut plus
			//     coûteux que la place perdue.
			inline uint32 NkGCFillSlots(NkArchiveNode &node, NkArchiveNode *children,
										NkGuiComponentsReport &rap) noexcept {
				if (!node.IsObject() || !node.object)
					return 0u;
				NkArchiveNode *body = NkGCBodyMut(*node.object);
				if (!body || !body->IsArray())
					return 0u;

				uint32 filled = 0u;
				NkVector<NkArchiveNode> output;
				for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
					NkArchiveNode &n = body->array[i];
					if (!n.IsObject() || !n.object) {
						output.PushBack(n);
						continue;
					}
					if (NkGCWordEqual(NkGuiArchive::TypeOf(*n.object), "Slot")) {
						bool aPose = false;
						if (filled == 0u && children && children->IsArray()) {
							for (uint32 k = 0; k < (uint32)children->array.Size(); ++k) {
								if (!children->array[k].IsObject() || !children->array[k].object)
									continue;
								output.PushBack(children->array[k]);
								aPose = true;
							}
						}
						if (aPose) {
							++filled;
							++rap.filledSlots;
						} else {
							++rap.emptySlots;
						}
						continue; // le `Slot` lui-même ne survit jamais
					}
					// Pas un `Slot` : on descend, puis on le garde tel quel.
					filled += NkGCFillSlots(n, filled == 0u ? children : nullptr, rap);
					output.PushBack(n);
				}
				body->array = output;
				return filled;
			}

			inline void NkGCExpandBody(NkArchiveNode &body, const NkVector<NkGCDefinition> &defs,
									   NkVector<NkString> &stack, NkVector<NkArchiveNode> &aSet,
									   NkGuiComponentsReport &rap) noexcept {
				if (!body.IsArray())
					return;
				NkVector<NkArchiveNode> output;
				for (uint32 i = 0; i < (uint32)body.array.Size(); ++i) {
					NkArchiveNode &n = body.array[i];
					if (!n.IsObject() || !n.object) {
						output.PushBack(n); // tranche brute : telle quelle
						continue;
					}
					NkArchive &block = *n.object;
					const NkStringView type = NkGuiArchive::TypeOf(block);
					const NkGCDefinition *def = NkGCFind(defs, type);

					if (!def) {
						// Pas un composant : on descend dans ses enfants, puis on
						// le garde tel quel.
						NkArchiveNode *subBody = NkGCBodyMut(block);
						if (subBody)
							NkGCExpandBody(*subBody, defs, stack, aSet, rap);
						output.PushBack(n);
						continue;
					}

					// ── C'EST UNE INSTANCE ──────────────────────────────────
					// ⚠️ LA RÉCURSION EST REFUSÉE, PAS LIMITÉE. Un composant qui
					//    s'instancie lui-même est une faute d'écriture. Une
					//    profondeur maximale en ferait un document à moitié
					//    développé -- un défaut silencieux.
					if (NkGCInStack(stack, type)) {
						++rap.recursions;
						NkString r(type);
						r += " : s'instancie lui-meme (refuse)";
						rap.rejected.PushBack(r);
						continue; // l'instance disparaît, et le compteur le dit
					}

					const NkArchiveNode *defBody = NkGCBody(def->body);
					const NkArchiveNode *widgetsDef = nullptr;
					if (defBody) {
						for (uint32 k = 0; k < (uint32)defBody->array.Size(); ++k) {
							const NkArchiveNode &s = defBody->array[k];
							if (s.IsObject() && s.object && NkGCWordEqual(NkGuiArchive::TypeOf(*s.object), "widgets")) {
								widgetsDef = &s;
								break;
							}
						}
					}

					// Compter les racines : il en faut EXACTEMENT une.
					uint32 roots = 0;
					const NkArchiveNode *wBody =
						(widgetsDef && widgetsDef->object) ? NkGCBody(*widgetsDef->object) : nullptr;
					if (wBody)
						for (uint32 k = 0; k < (uint32)wBody->array.Size(); ++k)
							if (wBody->array[k].IsObject() && wBody->array[k].object)
								++roots;

					if (roots != 1u) {
						++rap.multipleRoots;
						NkString r(type);
						r += (roots == 0u) ? " : aucune racine (refuse)" : " : plusieurs racines (refuse)";
						rap.rejected.PushBack(r);
						continue;
					}

					// La racine, copiée.
					NkArchiveNode root;
					for (uint32 k = 0; k < (uint32)wBody->array.Size(); ++k) {
						if (wBody->array[k].IsObject() && wBody->array[k].object) {
							root = wBody->array[k];
							break;
						}
					}

					const NkStringView idInstance = NkGuiArchive::IdOf(block);
					NkString instance(idInstance);
					NkGCRename ren;

					// La racine PREND l'identifiant de l'instance.
					{
						NkArchive &r = *root.object;
						const NkStringView idRoot = NkGuiArchive::IdOf(r);
						if (idRoot.Size() > 0u)
							ren.Add(NkString(idRoot), instance);
						NkGCSetId(r, instance);
						// Ses descendants sont préfixés.
						NkGCPrefixIds(root, instance, ren);
						// Les attributs de l'instance l'emportent.
						rap.overriddenAttributes += NkGCOverride(r, block);
						// Les références des `behavior` internes suivent.
						NkGCRewriteBody(r, ren);
					}

					// ── P9 : LES ENFANTS DE L'INSTANCE PRENNENT LA PLACE DU `Slot`
					//
					//  ⚠️ APRÈS LE PRÉFIXAGE, ET C'EST LA SEULE PLACE JUSTE. Les
					//     enfants viennent du DOCUMENT, pas du patron : leurs
					//     identifiants appartiennent déjà à la portée du document.
					//     Les injecter avant `NkGCPrefixIds` les aurait renommés
					//     en `<instance>.<leur nom>` — et un `behavior` du document
					//     qui les désigne ne les aurait plus trouvés.
					{
						NkArchiveNode *childrenInstance = NkGCBodyMut(block);
						uint32 nChildren = 0u;
						if (childrenInstance && childrenInstance->IsArray())
							for (uint32 k = 0; k < (uint32)childrenInstance->array.Size(); ++k)
								if (childrenInstance->array[k].IsObject() && childrenInstance->array[k].object)
									++nChildren;

						const uint32 poses = NkGCFillSlots(root, childrenInstance, rap);
						if (nChildren > 0u && poses == 0u) {
							// L'auteur a écrit des enfants ; le patron n'offre
							// aucune place. Avant P9, ils disparaissaient ICI, en
							// silence — et le document ressemblait à un document
							// plus pauvre, pas à un document cassé.
							++rap.childrenWithoutSlot;
							NkString r(type);
							r += " : l'instance porte des enfants et le patron n'a aucun `Slot` "
								 "— ils seraient perdus";
							rap.rejected.PushBack(r);
						}
					}

					// Les sections que le composant apporte.
					NkGCBehaviorsOf(def->body, instance, ren, aSet, rap);

					// Un composant peut en contenir d'autres : on développe la
					// racine à son tour, sous protection de récursion.
					stack.PushBack(NkString(type));
					{
						NkArchiveNode *subBody = NkGCBodyMut(*root.object);
						if (subBody)
							NkGCExpandBody(*subBody, defs, stack, aSet, rap);
					}
					stack.PopBack();

					output.PushBack(root);
					++rap.instances;
				}
				body.array = output;
			}

		} // namespace detail

		inline bool NkGuiExpandComponents(NkArchive &doc, NkGuiComponentsReport &rap,
										  NkGuiPatrons *patronsOut) noexcept {
			using namespace detail;

			NkArchiveNode *body = NkGCBodyMut(doc);
			if (!body)
				return true; // un document sans corps n'a rien à développer

			// ── 1. RECENSER LES DÉFINITIONS ────────────────────────────────
			NkVector<NkGCDefinition> defs;
			for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
				const NkArchiveNode &n = body->array[i];
				if (!n.IsObject() || !n.object)
					continue;
				if (!NkGCWordEqual(NkGuiArchive::TypeOf(*n.object), "component"))
					continue;
				NkGCDefinition d;
				d.name = NkString(NkGuiArchive::IdOf(*n.object));
				d.body = *n.object;
				if (d.name.Size() == 0u) {
					++rap.multipleRoots; // un composant sans nom ne s'instancie pas
					rap.rejected.PushBack(NkString("component sans nom (refuse)"));
					continue;
				}
				rap.names.PushBack(d.name);
				// LE PATRON EST RENDU A L'APPELANT AVANT SON RETRAIT du document
				// (etape 3 plus bas). Sans ca, rien ne survit pour etre repete a
				// l'execution -- cf. la note de `NkGuiPatrons`.
				if (patronsOut) {
					patronsOut->names.PushBack(d.name);
					patronsOut->body.PushBack(d.body);
				}
				defs.PushBack(d);
				++rap.definitions;
			}

			if (defs.Size() == 0u)
				return true; // rien à faire, et c'est le cas courant

			// ── 2. DÉVELOPPER LES SECTIONS `widgets` ───────────────────────
			NkVector<NkString> stack;
			NkVector<NkArchiveNode> aSet;
			for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
				NkArchiveNode &n = body->array[i];
				if (!n.IsObject() || !n.object)
					continue;
				if (!NkGCWordEqual(NkGuiArchive::TypeOf(*n.object), "widgets"))
					continue;
				NkArchiveNode *wBody = NkGCBodyMut(*n.object);
				if (wBody)
					NkGCExpandBody(*wBody, defs, stack, aSet, rap);
			}

			// ── 3. POSER CE QUE LES INSTANCES ONT APPORTÉ, ET RETIRER LES
			//       DÉFINITIONS ─────────────────────────────────────────────
			// ⚠️ LES DÉFINITIONS SORTENT DU DOCUMENT DÉVELOPPÉ. Les laisser ferait
			//    compter au monteur des widgets qui ne sont montés nulle part --
			//    un `widgets` de définition n'est pas une vue, c'est un patron.
			NkVector<NkArchiveNode> final;
			for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
				const NkArchiveNode &n = body->array[i];
				if (n.IsObject() && n.object && NkGCWordEqual(NkGuiArchive::TypeOf(*n.object), "component"))
					continue;
				final.PushBack(n);
			}
			for (uint32 i = 0; i < (uint32)aSet.Size(); ++i)
				final.PushBack(aSet[i]);
			body->array = final;

			return rap.Own();
		}

	} // namespace nkgui
} // namespace nkentseu
