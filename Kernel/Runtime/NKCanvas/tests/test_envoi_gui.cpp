// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_envoi_gui.cpp
//
// (21/12/2026) COMBIEN DE FOIS NkGuiCanvasBackend::Submit VIDE LE LOT, ET CE QU'IL PEINT.
//
// Avant ce jour, chaque commande posait sa découpe puis la retirait, et chaque
// retrait vide le lot : la salle de NKAgency (40 postes) faisait 519 envois par
// image pour 33 vrais changements de découpe. La découpe reste maintenant posée
// tant que la commande suivante garde la même.
//
// Ces bancs tiennent les deux bouts : le NOMBRE d'envois (un par changement de
// découpe ou de mélange, jamais un par commande) et l'IMAGE (chaque triangle, dans
// l'ordre, avec sa découpe, sa texture, son mélange et ses trois sommets, comparé
// à ce que la liste de dessin demande). Aucun contexte graphique : un dorsal témoin.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCanvas/Renderer/Batch/NkBatchRenderer2D.h"
#include "NKCanvas/Renderer/Resources/NkTextureBackend.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::nkgui;

namespace {

	struct Triangle {
			bool coupe = false;
			int32 x = 0, y = 0, w = 0, h = 0;
			uint32 texture = 0; ///< l'identifiant du dorsal (0 : aplat)
			NkBlendMode melange = NkBlendMode::NK_ALPHA;
			NkVertex2D s[3];
	};

	bool Pareils(const Triangle &a, const Triangle &b) {
		if (a.coupe != b.coupe || a.texture != b.texture || a.melange != b.melange)
			return false;
		if (a.coupe && (a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h))
			return false;
		for (int32 i = 0; i < 3; ++i) {
			const NkVertex2D &p = a.s[i], &q = b.s[i];
			if (p.x != q.x || p.y != q.y || p.u != q.u || p.v != q.v || p.r != q.r || p.g != q.g || p.b != q.b || p.a != q.a)
				return false;
		}
		return true;
	}

	/// Le dorsal témoin : il note chaque triangle avec l'état dans lequel il est soumis.
	class RenduTemoin final : public NkBatchRenderer2D {
		public:
			bool Initialize(NkIGraphicsContext *) override {
				return true;
			}
			void Shutdown() override {
			}
			bool IsValid() const override {
				return true;
			}
			void Clear(const NkColor2D &) override {
			}

			NkVector<Triangle> triangles;
			int32 envois = 0;

		protected:
			void BeginBackend() override {
			}
			void EndBackend() override {
			}
			void UploadProjection(const float32[16]) override {
			}
			void SubmitBatches(const NkBatchGroup *groupes, uint32 n, const NkVertex2D *sommets, uint32, const uint32 *indices,
							   uint32) override {
				++envois;
				for (uint32 g = 0; g < n; ++g)
					for (uint32 k = 0; k + 2u < groupes[g].indexCount; k += 3u) {
						Triangle t;
						t.coupe = mHasClip;
						t.x = mClipRect.x;
						t.y = mClipRect.y;
						t.w = mClipRect.width;
						t.h = mClipRect.height;
						t.texture = groupes[g].texture ? groupes[g].texture->GetGPUId() : 0u;
						t.melange = groupes[g].blendMode;
						for (int32 i = 0; i < 3; ++i)
							t.s[i] = sommets[indices[groupes[g].indexStart + k + static_cast<uint32>(i)]];
						triangles.PushBack(t);
					}
			}
	};

	// ── Les textures : un dorsal qui compte ses envois ──────────────────────────
	int32 gCreations = 0, gMisesAJour = 0;
	uint8 gPremierPixel[4] = {0, 0, 0, 0};

	uint32 CreerTemoin(uint32, uint32, const uint8 *rgba) {
		for (int32 i = 0; i < 4 && rgba; ++i)
			gPremierPixel[i] = rgba[i];
		return static_cast<uint32>(++gCreations);
	}
	void MettreAJourTemoin(uint32, uint32, uint32, uint32, uint32, const uint8 *) {
		++gMisesAJour;
	}
	void DetruireTemoin(uint32) {
	}
	void FiltreTemoin(uint32, NkTextureFilter) {
	}
	void BordTemoin(uint32, NkTextureWrap) {
	}

	void PoserTextures() {
		NkTextureBackend d{};
		d.Create = CreerTemoin;
		d.Update = MettreAJourTemoin;
		d.Destroy = DetruireTemoin;
		d.SetFilter = FiltreTemoin;
		d.SetWrap = BordTemoin;
		NkTextureSetBackend(d);
		gCreations = 0;
		gMisesAJour = 0;
	}

	/// Une commande d'un carré (deux triangles) ; `rang` change ses positions et sa couleur.
	void Carre(NkGuiDrawList &dl, int32 rang, uint32 texture, NkRect coupe, NkGuiBlend melange = NkGuiBlend::NK_GuiBlend_Alpha) {
		const float32 x = static_cast<float32>(rang % 17) * 3.f, y = static_cast<float32>(rang % 11) * 5.f;
		const uint32 base = dl.vtx.Size(), col = 0xFF102030u + static_cast<uint32>(rang) * 7u;
		const float32 c[4][2] = {{0.f, 0.f}, {9.f, 0.f}, {9.f, 9.f}, {0.f, 9.f}};
		for (int32 i = 0; i < 4; ++i) {
			NkGuiVertex v;
			v.pos = {x + c[i][0], y + c[i][1]};
			v.uv = {c[i][0] / 9.f, c[i][1] / 9.f};
			v.col = col;
			dl.vtx.PushBack(v);
		}
		NkGuiDrawCmd dc;
		dc.type = texture ? NkGuiDrawCmdType::NK_GuiDrawCmdType_Textured_Triangles : NkGuiDrawCmdType::NK_GuiDrawCmdType_Triangles;
		dc.texId = texture;
		dc.clipRect = coupe;
		dc.blend = melange;
		dc.idxOffset = dl.idx.Size();
		dc.idxCount = 6u;
		const uint32 f[6] = {0u, 1u, 2u, 0u, 2u, 3u};
		for (int32 i = 0; i < 6; ++i)
			dl.idx.PushBack(base + f[i]);
		dl.cmds.PushBack(dc);
	}

	/// Ce que la liste demande, calculé ici sans une ligne de Submit : commande par commande.
	NkVector<Triangle> Demande(const NkGuiDrawList &dl, uint32 imageId, uint32 imageDorsal, int32 L, int32 H) {
		NkVector<Triangle> r;
		for (uint32 c = 0; c < dl.cmds.Size(); ++c) {
			const NkGuiDrawCmd &dc = dl.cmds[c];
			Triangle t;
			t.coupe = dc.clipRect.w < 1.0e8f;
			if (t.coupe) {
				int32 x0 = static_cast<int32>(dc.clipRect.x), y0 = static_cast<int32>(dc.clipRect.y);
				int32 x1 = static_cast<int32>(dc.clipRect.x + dc.clipRect.w), y1 = static_cast<int32>(dc.clipRect.y + dc.clipRect.h);
				x0 = x0 < 0 ? 0 : x0;
				y0 = y0 < 0 ? 0 : y0;
				x1 = x1 > L ? L : x1;
				y1 = y1 > H ? H : y1;
				if (x1 <= x0 || y1 <= y0)
					continue;
				t.x = x0;
				t.y = y0;
				t.w = x1 - x0;
				t.h = y1 - y0;
			}
			t.texture = dc.type == NkGuiDrawCmdType::NK_GuiDrawCmdType_Textured_Triangles && dc.texId == imageId ? imageDorsal : 0u;
			t.melange = dc.blend == NkGuiBlend::NK_GuiBlend_Multiply ? NkBlendMode::NK_MULTIPLY : NkBlendMode::NK_ALPHA;
			for (uint32 k = 0; k < dc.idxCount; k += 3u) {
				for (int32 i = 0; i < 3; ++i) {
					const NkGuiVertex &v = dl.vtx[dl.idx[dc.idxOffset + k + static_cast<uint32>(i)]];
					NkVertex2D &s = t.s[i];
					s.x = v.pos.x;
					s.y = v.pos.y;
					s.u = v.uv.x;
					s.v = v.uv.y;
					s.r = static_cast<uint8>(v.col & 0xFFu);
					s.g = static_cast<uint8>((v.col >> 8) & 0xFFu);
					s.b = static_cast<uint8>((v.col >> 16) & 0xFFu);
					s.a = static_cast<uint8>((v.col >> 24) & 0xFFu);
				}
				r.PushBack(t);
			}
		}
		return r;
	}

	/// Le nombre de triangles qui diffèrent (la longueur aussi compte).
	int32 Ecarts(const NkVector<Triangle> &a, const NkVector<Triangle> &b) {
		int32 n = a.Size() > b.Size() ? static_cast<int32>(a.Size() - b.Size()) : static_cast<int32>(b.Size() - a.Size());
		for (uint32 i = 0; i < a.Size() && i < b.Size(); ++i)
			n += Pareils(a[i], b[i]) ? 0 : 1;
		return n;
	}

	const uint32 IMAGE = 77u;
	const NkRect SALLE = {10.f, 12.f, 300.f, 200.f}, PANNEAU = {-5.f, 0.f, 80.f, 5000.f}, DEHORS = {900.f, 0.f, 40.f, 40.f},
				 TOUT = {0.f, 0.f, 1.0e9f, 1.0e9f};

	/// Une salle : 40 postes, chacun quatre commandes (aplat, image, aplat, image) sous la même découpe, puis un
	/// panneau, une commande hors de l'écran, une sans découpe, un mélange, et un retour à la première découpe.
	void Salle(NkGuiDrawList &dl) {
		int32 n = 0;
		for (int32 p = 0; p < 40; ++p)
			for (int32 k = 0; k < 4; ++k)
				Carre(dl, n++, (k & 1) ? IMAGE : 0u, SALLE);
		Carre(dl, n++, 0u, PANNEAU);
		Carre(dl, n++, IMAGE, PANNEAU);
		Carre(dl, n++, 0u, DEHORS);
		Carre(dl, n++, 0u, PANNEAU);
		Carre(dl, n++, 0u, TOUT);
		Carre(dl, n++, IMAGE, TOUT);
		Carre(dl, n++, 0u, SALLE);
		Carre(dl, n++, IMAGE, SALLE, NkGuiBlend::NK_GuiBlend_Multiply);
		Carre(dl, n++, 0u, SALLE);
	}

} // namespace

TEST_CASE(NKCanvasEnvoiGui, E1_UnEnvoiParChangementPasParCommande) {
	PoserTextures();
	RenduTemoin r;
	r.OnResize(400, 300);
	NkGuiCanvasBackend b;
	b.Init(&r);
	const uint8 pixels[4] = {9, 8, 7, 255};
	ASSERT_TRUE(b.UploadImageRGBA(IMAGE, pixels, 1, 1));

	NkGuiDrawList dl;
	Salle(dl);
	ASSERT_TRUE(r.Begin());
	b.Submit(dl, 400u, 300u);
	r.End();

	// salle, panneau, sans découpe, salle, mélange, salle de nouveau en alpha : 6 envois pour 169 commandes
	ASSERT_EQUAL(6, r.envois);
	ASSERT_EQUAL(6, static_cast<int32>(r.GetStats().vidages));

	const NkVector<Triangle> voulu = Demande(dl, IMAGE, 1u, 400, 300);
	ASSERT_EQUAL(336, static_cast<int32>(voulu.Size()));
	ASSERT_EQUAL(0, Ecarts(voulu, r.triangles));
}

TEST_CASE(NKCanvasEnvoiGui, E2_LeTemoinVoitUneDecoupeFausse) {
	// Contre-épreuve du comparateur : une seule découpe, texture ou couleur fausse, un seul échange d'ordre, se voit.
	NkGuiDrawList dl;
	Salle(dl);
	const NkVector<Triangle> bon = Demande(dl, IMAGE, 1u, 400, 300);
	NkVector<Triangle> faux = bon;
	faux[320].x += 1;
	ASSERT_EQUAL(1, Ecarts(bon, faux));
	faux = bon;
	faux[5].texture = 0u;
	ASSERT_TRUE(Ecarts(bon, faux) == (bon[5].texture == 0u ? 0 : 1));
	faux = bon;
	faux[2].s[1].g = static_cast<uint8>(faux[2].s[1].g + 1u);
	ASSERT_EQUAL(1, Ecarts(bon, faux));
	faux = bon;
	const Triangle garde = faux[0];
	faux[0] = faux[2];
	faux[2] = garde;
	ASSERT_EQUAL(2, Ecarts(bon, faux));
}

TEST_CASE(NKCanvasEnvoiGui, E3_RienNeResteEnAttenteNiPose) {
	// Après Submit, tout ce qui avait une découpe est déjà parti, et la découpe de l'application n'a pas bougé.
	PoserTextures();
	RenduTemoin r;
	r.OnResize(400, 300);
	NkGuiCanvasBackend b;
	b.Init(&r);
	NkGuiDrawList dl;
	Carre(dl, 1, 0u, SALLE);
	Carre(dl, 2, 0u, SALLE);
	ASSERT_TRUE(r.Begin());
	b.Submit(dl, 400u, 300u);
	ASSERT_EQUAL(1, r.envois);
	ASSERT_EQUAL(4, static_cast<int32>(r.triangles.Size()));
	const NkVertex2D s[3] = {};
	const uint32 i[3] = {0u, 1u, 2u};
	r.DrawVertices(s, 3u, i, 3u, nullptr);
	r.End();
	ASSERT_EQUAL(5, static_cast<int32>(r.triangles.Size()));
	ASSERT_FALSE(r.triangles[4].coupe);
}

TEST_CASE(NKCanvasEnvoiGui, E4_UneImageNeuvePartUneFois) {
	// Avant : Create envoyait du vide, puis Update envoyait l'image. Une image déjà là, elle, se met à jour.
	PoserTextures();
	RenduTemoin r;
	NkGuiCanvasBackend b;
	b.Init(&r);
	const uint8 pixels[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
	ASSERT_TRUE(b.UploadImageRGBA(IMAGE, pixels, 2, 2));
	ASSERT_EQUAL(1, gCreations);
	ASSERT_EQUAL(0, gMisesAJour);
	ASSERT_EQUAL(3, static_cast<int32>(gPremierPixel[2])); // née avec ses pixels, pas vide
	ASSERT_TRUE(b.UploadImageRGBA(IMAGE, pixels, 2, 2));
	ASSERT_EQUAL(1, gCreations);
	ASSERT_EQUAL(1, gMisesAJour);
	ASSERT_TRUE(b.UploadImageRGBA(IMAGE, pixels, 1, 2)); // une autre taille : refaite, une fois
	ASSERT_EQUAL(2, gCreations);
	ASSERT_EQUAL(1, gMisesAJour);
}
