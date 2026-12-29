// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------

/**
 * @file NkGuiInclusions.inl
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La résolution des inclusions, et les quatre refus qu'elle sait dire.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-composants.md
 * @ingroup NKGui
 */

namespace nkentseu {
	namespace nkgui {

		namespace detail {

			/// Vrai si `chemin` est déjà dans la pile d'inclusion en cours.
			inline bool NkGIInStack(const NkVector<NkString> &stack, const NkString &path) noexcept {
				for (uint32 i = 0; i < (uint32)stack.Size(); ++i)
					if (stack[i].Compare(path.CStr()) == 0)
						return true;
				return false;
			}

			/// La passe récursive. `pile` porte les chemins en cours d'inclusion,
			/// ce qui rend le cycle détectable sans profondeur maximale.
			inline void NkGIResolve(NkArchive &doc, const NkString &folderBase, NkVector<NkString> &stack,
									NkGuiIncludesReport &rap) noexcept {
				NkArchiveNode *body = NkGIBodyMut(doc);
				if (!body)
					return;

				NkVector<NkArchiveNode> output;
				for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
					NkArchiveNode &n = body->array[i];

					// ⚠️ DEUX ECRITURES, ET LA NATURELLE EST SANS ACCOLADES.
					//    `include "x" { }` est un BLOC : l'archive le range comme
					//    tel. `include "x"` tout court n'en est pas un -- il n'a pas
					//    de corps -- et l'archive le conserve alors en TRANCHE DE
					//    SOURCE VERBATIM (regle T11 du format).
					//
					//    On lit donc les deux. Exiger les accolades vides aurait
					//    laisse une verrue dans CHAQUE document, et un auteur qui
					//    ecrit la forme naturelle aurait vu son inclusion ignoree en
					//    silence -- le defaut que ce fichier existe pour supprimer.
					NkString relative;
					bool isInclude = false;

					if (n.IsObject() && n.object && NkGIWordEqual(NkGuiArchive::TypeOf(*n.object), "include")) {
						relative = NkString(NkGuiArchive::IdOf(*n.object));
						isInclude = true;
					} else if (!n.IsObject()) {
						// Une tranche brute : `include "chemin"`, eventuellement
						// precedee d'espaces. On extrait ce qui est entre guillemets.
						const NkString raw(n.Lexeme());
						const char *p = raw.CStr();
						uint32 k = 0;
						while (p[k] == ' ' || p[k] == '\t' || p[k] == '\r' || p[k] == '\n')
							++k;
						const char *word = "include";
						uint32 m = 0;
						while (word[m] && p[k + m] == word[m])
							++m;
						if (word[m] == '\0') {
							k += m;
							while (p[k] == ' ' || p[k] == '\t')
								++k;
							if (p[k] == '"') {
								++k;
								NkString chem;
								while (p[k] && p[k] != '"') {
									const char c[2] = {p[k], '\0'};
									chem += c;
									++k;
								}
								if (p[k] == '"' && chem.Size() > 0u) {
									relative = chem;
									isInclude = true;
								}
							}
						}
					}

					if (!isInclude) {
						output.PushBack(n);
						continue;
					}

					// ── C'EST UNE INCLUSION ─────────────────────────────────
					if (relative.Size() == 0u) {
						++rap.unreadable;
						rap.rejected.PushBack(NkString("include sans chemin (refuse)"));
						continue;
					}

					// ⚠️ SANS PROVENANCE, ON NE DEVINE PAS. `Adopter` prend un arbre
					//    et ne connait aucun chemin : chercher dans le dossier courant
					//    du processus donnerait un resultat qui depend d'ou on a lance
					//    l'application. On COMPTE et on garde le bloc.
					if (folderBase.Size() == 0u) {
						++rap.unresolved;
						NkString r("include \"");
						r += relative;
						r += "\" : aucun dossier de base (document adopte comme arbre)";
						rap.rejected.PushBack(r);
						output.PushBack(n);
						continue;
					}

					const NkString path = NkGIJoin(folderBase, relative);

					if (NkGIInStack(stack, path)) {
						++rap.cycles;
						NkString r("include \"");
						r += relative;
						r += "\" : cycle d'inclusion (refuse)";
						rap.rejected.PushBack(r);
						continue;
					}

					const NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path.CStr());
					if (bytes.Size() == 0u) {
						++rap.missing;
						NkString r("include \"");
						r += relative;
						r += "\" : introuvable ou vide -> ";
						r += path;
						rap.rejected.PushBack(r);
						continue;
					}

					NkArchive included;
					NkGuiDiag err;
					if (!NkGuiArchive::Read((const char *)bytes.Data(), (uint32)bytes.Size(), included, err)) {
						++rap.unreadable;
						NkString r("include \"");
						r += relative;
						r += "\" : illisible (le lecteur refuse)";
						rap.rejected.PushBack(r);
						continue;
					}

					// Les inclusions du document inclus se resolvent DEPUIS SON
					// PROPRE dossier : un chemin ecrit dans une bibliotheque parle
					// du voisinage de la bibliotheque, pas de celui qui l'emploie.
					stack.PushBack(path);
					NkGIResolve(included, NkGIFolderOf(path.CStr()), stack, rap);
					stack.PopBack();

					// ⚠️ LA LIGNE DE VERSION N'EST PAS DU CONTENU. Elle appartient au
					//    FICHIER inclus ; la recopier poserait deux versions dans un
					//    seul document, et la seconde ecraserait la premiere en
					//    silence.
					const NkArchiveNode *bodyIncluded = NkGIBodyMut(included);
					if (bodyIncluded) {
						for (uint32 k = 0; k < (uint32)bodyIncluded->array.Size(); ++k) {
							output.PushBack(bodyIncluded->array[k]);
							++rap.broughtSections;
						}
					}
					++rap.resolved;
				}
				body->array = output;
			}

		} // namespace detail

		inline bool NkGuiResolveIncludes(NkArchive &doc, const char *folderBase, NkGuiIncludesReport &rap) noexcept {
			using namespace detail;
			NkVector<NkString> stack;
			NkGIResolve(doc, NkString(folderBase ? folderBase : ""), stack, rap);
			return rap.Own();
		}

	} // namespace nkgui
} // namespace nkentseu
