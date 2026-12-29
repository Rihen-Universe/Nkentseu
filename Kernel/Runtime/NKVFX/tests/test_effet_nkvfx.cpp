// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// test_effet_nkvfx.cpp (NKVFX, 24/12/2026)
// =============================================================================
// LE BANC DE L'EFFET .nkvfx DANS LE RENDU 3D (NKVFX/NkVfxEffet.h : le producteur de NKVFXCore devenu le stockage d'un
// émetteur de NkVFXSystem). Le texte est celui de NKVFXCore/presets/feu.nkvfx. Critères ÉCRITS AVANT LA MESURE :
//   E1 le plan : après 30 pas de 1/60 s, plan (axeX = +z, axeY = +y) autour de (2, 3, 4), chaque enregistrement vaut
//      la particule d'un producteur TÉMOIN indépendant (même texte, mêmes pas) posée dans ce plan, à 1e-6 près
//      (position), taille et angle égaux ; au moins 10 particules. NÉGATIF dans ce binaire : la même comparaison avec
//      les axes échangés échoue (le critère sait voir une faute de plan). CONTRE-ÉPREUVE :
//      NK_WS_MUTATION=vfx-effet-plan (x et y échangés dans le produit) le rougit ;
//   E2 la couleur : l'octet bas de chaque enregistrement est le rouge du producteur (0xRRGGBBAA >> 24), l'octet haut
//      son alpha ;
//   E3 ce que l'hôte lit pour sa description 3D : plafond 1024 (celui du feu), un émetteur, additif (« additif=oui ») ;
//   E4 rien en silence : un texte faux rend nul, avec une raison et une ligne (> 0).
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKVFX/NkVfxEffet.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxProducer.h"
#include "NKMemory/NkAllocator.h"

using namespace nkentseu;

namespace {
	const char kFire[] =
		"nkvfx 2\n"
		"systeme graine=1 plafond=1024 espace=monde dimension=2d\n"
		"emetteur nom=feu graine=1 max=160\n"
		"apparition debit=70 duree=1 rafale=0 boucle=oui zone=disque rayon=0.18 largeur=0 decalageX=0 decalageY=0\n"
		"vie min=0.45 max=0.9\n"
		"mouvement vitesseMin=0.5 vitesseMax=1.2 direction=1.5707964 dispersion=0.32 gravite=-1.6 frein=1.2 "
		"graviteX=0\n"
		"taille debut=0.42 fin=0.08\n"
		"couleur debut=FFF0A0FF milieu=FF7A1EC8 fin=6E140000\n"
		"forme type=douce additif=oui\n"
		"vent prise=0.55 souffle=0\n"
		"eclairage couleur=FF9A48FF intensite=1.25 portee=5 scintillement=0.3 ombres=oui\n"
		"fin\n";

	float32 AbsF(float32 x) {
		return x < 0.f ? -x : x;
	}

	constexpr uint32 kSteps = 30u;

	/// Le stockage de l'effet, avancé de kSteps pas (sans device : les enregistrements se bâtissent quand même).
	renderer::NkIParticleStore *Advance(vfx::NkVfxEffectInfo &info) {
		vfx::NkVfxPlane plane;
		plane.origin = {2.f, 3.f, 4.f};
		plane.axisX = {0.f, 0.f, 1.f};
		plane.axisY = {0.f, 1.f, 0.f};
		renderer::NkIParticleStore *s =
			vfx::NkVfxCreateEffectStore(kFire, static_cast<uint32>(sizeof(kFire) - 1u), plane, &info);
		if (s == nullptr)
			return nullptr;
		for (uint32 k = 0; k < kSteps; ++k)
			vfx::NkVfxAdvanceEffect(s, 1.f / 60.f);
		return s;
	}

	void Destroy(renderer::NkIParticleStore *s) {
		if (s != nullptr) {
			s->Shutdown(nullptr);
			memory::NkGetDefaultAllocator().Delete(s);
		}
	}

	/// Le producteur TÉMOIN : même texte, mêmes pas, sans rien de NKVFX.
	struct Witness {
			vfx::NkVfxSystem s;
			vfx::NkVfxParticle pool[1024];
			vfx::NkVfxProducer p;

			bool Launch() {
				if (!vfx::NkVfxReadText(kFire, static_cast<uint32>(sizeof(kFire) - 1u), s))
					return false;
				p.Start(s, pool, 1024u);
				for (uint32 k = 0; k < kSteps; ++k)
					(void)p.Advance(1.f / 60.f);
				return true;
			}
	};

	/// Vrai si chaque enregistrement est la particule témoin dans le plan (ax, ay) autour de (2, 3, 4).
	bool InPlane(const renderer::NkParticleInstance *r, uint32 n, const Witness &t, math::NkVec3f ax,
				 math::NkVec3f ay) {
		if (n != t.p.Count())
			return false;
		const vfx::NkVfxParticle *q = t.p.Particles();
		for (uint32 i = 0; i < n; ++i) {
			const float32 x = 2.f + ax.x * q[i].x + ay.x * q[i].y, y = 3.f + ax.y * q[i].x + ay.y * q[i].y,
						  z = 4.f + ax.z * q[i].x + ay.z * q[i].y;
			if (AbsF(r[i].pos.x - x) > 1e-6f || AbsF(r[i].pos.y - y) > 1e-6f || AbsF(r[i].pos.z - z) > 1e-6f)
				return false;
			if (r[i].size != q[i].size || r[i].rotation != q[i].angle)
				return false;
		}
		return true;
	}

	Witness gWitness; // 1024 particules : hors de la pile (un banc qui déborde la pile ment)
} // namespace

TEST_CASE(NKVFXEffet, E1_LePlan) {
	vfx::NkVfxEffectInfo info;
	renderer::NkIParticleStore *s = Advance(info);
	ASSERT_TRUE_MSG(s != nullptr, "le feu se lit");
	ASSERT_TRUE_MSG(gWitness.Launch(), "le témoin se lit");
	uint32 n = 0u, steps = 0u;
	const renderer::NkParticleInstance *r = vfx::NkVfxEffectInstances(s, n, &steps);
	ASSERT_TRUE_MSG(steps == kSteps, "30 pas faits");
	ASSERT_TRUE_MSG(n >= 10u, "au moins 10 particules");
	ASSERT_TRUE_MSG(InPlane(r, n, gWitness, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}),
					"chaque particule dans le plan (+z, +y)");
	ASSERT_TRUE_MSG(!InPlane(r, n, gWitness, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}),
					"négatif : les axes échangés se voient");
	Destroy(s);
}

TEST_CASE(NKVFXEffet, E2_LaCouleur) {
	vfx::NkVfxEffectInfo info;
	renderer::NkIParticleStore *s = Advance(info);
	ASSERT_TRUE_MSG(s != nullptr && gWitness.Launch(), "le feu et le témoin se lisent");
	uint32 n = 0u;
	const renderer::NkParticleInstance *r = vfx::NkVfxEffectInstances(s, n);
	ASSERT_TRUE_MSG(n == gWitness.p.Count() && n > 0u, "même nombre de particules");
	bool ok = true;
	for (uint32 i = 0; i < n; ++i) {
		const uint32 c = gWitness.p.Particles()[i].color;
		ok = ok && (r[i].color & 0xFFu) == (c >> 24) && (r[i].color >> 24) == (c & 0xFFu);
	}
	ASSERT_TRUE_MSG(ok, "rouge dans l'octet bas, alpha dans l'octet haut");
	Destroy(s);
}

TEST_CASE(NKVFXEffet, E3_CeQueLHoteLit) {
	vfx::NkVfxEffectInfo info;
	renderer::NkIParticleStore *s = Advance(info);
	ASSERT_TRUE_MSG(s != nullptr, "le feu se lit");
	ASSERT_TRUE_MSG(info.cap == 1024u && info.emitters == 1u, "le plafond du feu");
	ASSERT_TRUE_MSG(info.additive, "additif");
	Destroy(s);
}

TEST_CASE(NKVFXEffet, E4_RienEnSilence) {
	const char bad[] = "nkvfx 2\nsysteme graine=1 plafond=abc\nfin\n";
	vfx::NkVfxEffectInfo info;
	renderer::NkIParticleStore *s =
		vfx::NkVfxCreateEffectStore(bad, static_cast<uint32>(sizeof(bad) - 1u), vfx::NkVfxPlane{}, &info);
	ASSERT_TRUE_MSG(s == nullptr, "un texte faux est refusé");
	ASSERT_TRUE_MSG(info.reason != nullptr && info.errorLine > 0u, "avec sa raison et sa ligne");
}
