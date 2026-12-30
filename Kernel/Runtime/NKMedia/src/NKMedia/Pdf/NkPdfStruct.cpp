/**
 * @file NkPdfStruct.cpp
 * @brief parcours de /StructTreeRoot et ordre de lecture logique.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMedia/Pdf/NkPdfStruct.h"
#include "NKMedia/Pdf/NkPdfRaster.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			int32 NkPdfStructIndex::IndexDePage(const NkPdfDoc &doc, const NkPdfVal &pg) const {
				if (!pg.IsDictLike())
					return -1;
				// L'identite d'un objet est (kind, a) : `a` indexe sa premiere entree
				// dans l'arene et ne change pas.
				for (nk_size i = 0; i < mPageObjects.Size(); ++i)
					if (mPageObjects[i] == pg.a)
						return static_cast<int32>(i);
				(void)doc;
				return -1;
			}

			void NkPdfStructIndex::Walk(const NkPdfDoc &doc, const NkPdfVal &node, const NkString &inheritedType,
										int32 inheritedPage, int32 level, NkVector<int32> &seen, int32 &rank) {
				// Deux gardes, comme partout dans ce module : profondeur bornee ET
				// liste d'objets visites. La profondeur seule laisserait boucler un
				// arbre dont deux noeuds se pointent l'un l'autre en largeur.
				if (level > 64 || seen.Size() > 200000u)
					return;

				// ── Feuille : un ENTIER NU est un MCID du flux de la page ──
				if (node.kind == NK_PdfKind_Int) {
					Entry e;
					e.page = inheritedPage;
					e.mcid = static_cast<int32>(node.num);
					e.rank = rank++;
					e.level = level;
					e.type = inheritedType;
					mEntries.PushBack(e);
					return;
				}

				// ── Tableau : chaque element est un enfant, dans l'ordre ──
				if (node.kind == NK_PdfKind_Array) {
					const int32 n = doc.ArraySize(node);
					for (int32 i = 0; i < n; ++i)
						Walk(doc, doc.ArrayAt(node, i), inheritedType, inheritedPage, level, seen, rank);
					return;
				}

				if (!node.IsDictLike())
					return;

				for (nk_size i = 0; i < seen.Size(); ++i)
					if (seen[i] == node.a)
						return; // deja visite : un arbre malforme peut boucler
				seen.PushBack(node.a);

				// ── Reference de contenu marque : /MCR { /Pg, /MCID } ──
				// (/OBJR designe un objet entier, pas du texte : on l'ignore.)
				if (doc.NameIs(doc.DictGet(node, "Type"), "MCR")) {
					const NkPdfVal pg = doc.DictGet(node, "Pg");
					const int32 p = pg.IsDictLike() ? IndexDePage(doc, pg) : inheritedPage;
					const NkPdfVal mc = doc.DictGet(node, "MCID");
					if (mc.IsNum()) {
						Entry e;
						e.page = p;
						e.mcid = static_cast<int32>(mc.num);
						e.rank = rank++;
						e.level = level;
						e.type = inheritedType;
						mEntries.PushBack(e);
					}
					return;
				}
				if (doc.NameIs(doc.DictGet(node, "Type"), "OBJR"))
					return;

				// ── Element de structure ──
				// /S porte son type (P, H1, TD...), /Pg la page par defaut de ses
				// descendants, /K ses enfants.
				NkString type = inheritedType;
				const NkPdfVal s = doc.DictGet(node, "S");
				if (s.kind == NK_PdfKind_Name) {
					int32 len = 0;
					const char *p = doc.Text(s, &len);
					type = NkString();
					for (int32 i = 0; i < len; ++i)
						type += p[i];
				}

				int32 page = inheritedPage;
				const NkPdfVal pg = doc.DictGet(node, "Pg");
				if (pg.IsDictLike()) {
					const int32 p = IndexDePage(doc, pg);
					if (p >= 0)
						page = p;
				}

				const NkPdfVal k = doc.DictGet(node, "K");
				if (!k.IsNull())
					Walk(doc, k, type, page, level + 1, seen, rank);
			}

			bool NkPdfStructIndex::Build(const NkPdfDoc &doc) {
				mEntries.Clear();
				mPageObjects.Clear();

				const NkPdfVal root = doc.DictGet(doc.Catalog(), "StructTreeRoot");
				if (!root.IsDictLike())
					return false;

				// Table inverse « objet de page -> index », construite UNE fois :
				// l'arbre designe ses pages par reference, jamais par numero.
				const int32 nb = doc.PageCount();
				mPageObjects.Reserve(static_cast<nk_size>(nb));
				for (int32 i = 0; i < nb; ++i)
					mPageObjects.PushBack(doc.Page(i).a);

				const NkPdfVal k = doc.DictGet(root, "K");
				if (k.IsNull())
					return false;

				NkVector<int32> seen;
				int32 rank = 0;
				Walk(doc, k, NkString(), -1, 0, seen, rank);
				return mEntries.Size() > 0;
			}

			int32 NkPdfStructIndex::Rank(int32 page, int32 mcid) const {
				if (mcid < 0)
					return -1;
				for (nk_size i = 0; i < mEntries.Size(); ++i)
					if (mEntries[i].mcid == mcid && (mEntries[i].page == page || mEntries[i].page < 0))
						return mEntries[i].rank;
				return -1;
			}

			NkString NkPdfStructIndex::Type(int32 page, int32 mcid) const {
				if (mcid < 0)
					return NkString();
				for (nk_size i = 0; i < mEntries.Size(); ++i)
					if (mEntries[i].mcid == mcid && (mEntries[i].page == page || mEntries[i].page < 0))
						return mEntries[i].type;
				return NkString();
			}

			double NkPdfPartOutsideStructure(NkPdfDoc &doc, const NkPdfStructIndex &index) {
				if (!index.IsValid())
					return -1.0;
				int64 total = 0, outside = 0;
				for (int32 p = 0; p < doc.PageCount(); ++p) {
					NkPdfRenderer renderer;
					NkPdfCanvas canvas;
					if (!renderer.RenderPage(doc, p, 72.0, canvas))
						continue;
					const NkVector<NkPdfRenderer::TextItem> &items = renderer.TextItems();
					for (nk_size k = 0; k < items.Size(); ++k) {
						if (items[k].text.Size() == 0)
							continue; // caractere illisible : autre probleme, autre mesure
						++total;
						if (index.Rank(p, items[k].mcid) < 0)
							++outside;
					}
				}
				if (total == 0)
					return -1.0;
				return (double)outside / (double)total;
			}

			void NkPdfAssembleByStructure(const NkPdfStructIndex &index, int32 page,
										  const NkVector<NkPdfRenderer::TextItem> &items, NkVector<NkPdfBlock> &out) {
				if (items.Size() == 0)
					return;

				// Les blocs de CETTE page sont construits dans un tableau LOCAL, puis
				// tries, puis verses dans `out`. Les batir directement dans `out` et
				// les y indexer par decalage serait fragile : le vecteur grandit
				// pendant la boucle, et le moindre changement d'ordre casserait le
				// calcul d'indice en silence.
				NkVector<NkPdfBlock> blocks;
				NkVector<int32> mcids;
				NkVector<int32> ranks;

				for (nk_size i = 0; i < items.Size(); ++i) {
					const int32 mcid = items[i].mcid;
					nk_size pos = mcids.Size();
					for (nk_size k = 0; k < mcids.Size(); ++k)
						if (mcids[k] == mcid) {
							pos = k;
							break;
						}
					if (pos == mcids.Size()) {
						// Un bloc par MCID, cree a sa PREMIERE apparition. Les items
						// d'un meme MCID gardent entre eux leur ordre de dessin, qui
						// est le bon a l'interieur d'un paragraphe.
						mcids.PushBack(mcid);
						// Le texte hors structure (en-tetes, folios) recoit un rang
						// tres grand : il est REPOUSSE a la fin, jamais jete. Perdre
						// du texte serait pire que le desordre qu'on corrige.
						const int32 r = index.Rank(page, mcid);
						ranks.PushBack(r >= 0 ? r : 1000000000);
						NkPdfBlock b;
						b.page = page;
						b.type = index.Type(page, mcid);
						blocks.PushBack(b);
					}
					blocks[pos].text.Append(items[i].text);
				}

				// Tri par insertion : quelques dizaines de blocs par page, et il est
				// STABLE : deux blocs de meme rang gardent leur ordre d'apparition,
				// ce qui laisse le texte hors structure dans son ordre visuel.
				for (nk_size i = 1; i < blocks.Size(); ++i) {
					const int32 rKey = ranks[i];
					NkPdfBlock key = blocks[i];
					nk_size j = i;
					while (j > 0 && ranks[j - 1] > rKey) {
						ranks[j] = ranks[j - 1];
						blocks[j] = blocks[j - 1];
						--j;
					}
					ranks[j] = rKey;
					blocks[j] = key;
				}

				for (nk_size i = 0; i < blocks.Size(); ++i)
					if (!blocks[i].text.Empty())
						out.PushBack(blocks[i]);
			}

		} // namespace pdf
	} // namespace media
} // namespace nkentseu
