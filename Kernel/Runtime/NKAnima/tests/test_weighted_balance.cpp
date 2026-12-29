// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_weighted_balance.cpp — L'EQUILIBRE SE DOSE ET SE COUPE
// (Realtime/NkLiveBalance.h ; banc du 13/10/2026).
//
// D'ou il vient : le patient virtuel de PV3DE, debout sur une jambe, doit porter son
// bassin au-dessus du pied d'appui. Rodolf (13/10) : « je veux le realiste avec
// possibilite d'etre libre dans nkanima pour le cas de certains types
// d'animations. » NkLiveBalance le fait deja ; ce banc FIXE ce qui rend l'outil
// libre : il ne s'impose a personne. Son dosage (settings.weight, de 0 a 1) se
// regle avant chaque appel ; a 0 la pose n'est pas touchee, AU BIT PRES -- une
// danse, une chute, un geste stylise le laissent a zero. Et ses valeurs par defaut,
// celles des autres utilisateurs, ne changent pas.
//
// Chaque critere est MESURE (la valeur est imprimee) ; la mutation, posee dans le
// MEME binaire par NK_RT_MUTATION :
//
//   l'equilibre ramene le centre de masse sur l'appui      balance_off   (BL1)
//
//   NK_RT_MUTATION=balance_off ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKAnima/NKAnima.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::anim;
using namespace nkentseu::anim::rt;
using math::NkMat4f;
using math::NkVec3f;

namespace {

	struct Mutations {
			Mutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				NkRtSetMutations((e != nullptr && std::strstr(e, "balance_off") != nullptr)
									 ? (uint32)NK_RtMutation_Balance_Off
									 : 0u);
			}

			~Mutations() {
				NkRtSetMutations(0u);
			}
	};

} // namespace

// -----------------------------------------------------------------------------
// BL1 — DEBOUT SUR UN PIED, L'EQUILIBRE SE DOSE. Le personnage d'essai, debout ; le
// seul appui est son pied droit (quatre points autour de la semelle). Son centre de
// masse, entre les deux pieds, est HORS de cet appui. A poids 1 le bassin glisse
// vers le pied d'appui jusqu'a la marge voulue ; a poids 0,5, de la moitie ; a poids
// 0, la pose n'est pas touchee, au bit pres. Les reglages par defaut sont ceux
// d'avant (poids 1, marge 3 cm, 15 cm au plus).         [mutation : balance_off]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, BL1_Standing_on_one_foot_balance_is_weighted_and_cut) {
	Mutations _m;
	NkRtTestHumanoid h;
	NkRtMakeTestHumanoid(h, false);
	NkRtRig rig;
	ASSERT_TRUE(rig.Build(h.parents.Data(), (uint32)h.parents.Size(), h.names.Data()));
	const uint32 n = rig.Count();
	NkVector<NkMat4f> local, rest, world;
	local.Resize(n);
	rest.Resize(n);
	world.Resize(n);
	for (uint32 j = 0; j < n; ++j) {
		local[j] = h.bindLocal[j];
	}
	rig.LocalToWorld(local.Data(), rest.Data());
	// L'appui : la semelle du pied droit, du talon aux orteils, 9 cm de large.
	const NkVec3f ankle = Origin(rest[(uint32)h.footR]), toe = Origin(rest[(uint32)h.toeR]);
	NkVec3f front = Sub(toe, ankle);
	front.y = 0.f;
	front = Normalize(front, V3(0.f, 0.f, 1.f));
	const NkVec3f side = Cross(V3(0.f, 1.f, 0.f), front);
	const NkVec3f heel = Madd(ankle, front, -0.06f), tip = Madd(ankle, front, 0.18f);
	const NkVec3f support[4] = {Madd(heel, side, 0.045f), Madd(heel, side, -0.045f), Madd(tip, side, 0.045f),
								Madd(tip, side, -0.045f)};

	NkLiveBalance fallback;
	ASSERT_TRUE_MSG(fallback.settings.weight == 1.f && fallback.settings.targetMargin == 0.03f &&
						fallback.settings.maxShift == 0.15f,
					"les reglages par defaut sont ceux d'avant : poids 1, marge 3 cm, 15 cm au plus");

	const uint32 leg[1] = {(uint32)h.footR}, knee[1] = {(uint32)h.shinR};
	NkVec3f sliding[3], centerOfMass = V3(0.f, 0.f, 0.f);
	float32 margin[3] = {0.f, 0.f, 0.f}, marginBefore = 0.f;
	bool intact = false;
	const float32 weight[3] = {0.f, 0.5f, 1.f};
	for (int32 k = 0; k < 3; ++k) {
		NkLiveBalance b;
		ASSERT_TRUE(b.Setup(rig, h.hips));
		b.SetPinnedLegs(rig, leg, knee, 1u);
		b.settings.weight = weight[k];
		for (uint32 j = 0; j < n; ++j) {
			world[j] = rest[j];
		}
		margin[k] = b.Apply(rig, local.Data(), world.Data(), support, 4u, 1.f / 60.f);
		sliding[k] = b.Shift();
		if (k == 0) {
			marginBefore = b.MarginBefore();
			centerOfMass = b.Com();
			intact = std::memcmp(world.Data(), rest.Data(), sizeof(NkMat4f) * n) == 0;
		}
	}
	// Le bassin glisse du centre de masse vers le CENTRE de l'appui (le milieu de la semelle).
	const NkVec3f middle = Scale(Add(Add(support[0], support[1]), Add(support[2], support[3])), 0.25f);
	const NkVec3f toSupport =
		Normalize(V3(middle.x - centerOfMass.x, 0.f, middle.z - centerOfMass.z), V3(1.f, 0.f, 0.f));
	const float32 whole = Length(sliding[2]), half = Length(sliding[1]);
	std::printf("  [BL1] debout sur le pied droit : marge du centre de masse %.3f m avant ; a poids 1 le bassin glisse "
				"de %.3f m (marge predite "
				"%.3f m), a poids 0,5 de %.3f m, a poids 0 de %.3f m\n",
				(double)marginBefore, (double)whole, (double)margin[2], (double)half, (double)Length(sliding[0]));
	ASSERT_TRUE_MSG(marginBefore < 0.f,
					"le cas est desequilibre au depart : le centre de masse est hors du pied d'appui");
	ASSERT_TRUE_MSG(intact && Length(sliding[0]) == 0.f,
					"a poids 0, la pose n'est pas touchee, au bit pres : l'outil ne s'impose pas");
	ASSERT_TRUE_MSG(std::fabs(margin[0] - marginBefore) < 1e-6f, "a poids 0, la marge reste celle d'avant");
	ASSERT_TRUE_MSG(whole > 0.01f && Dot(sliding[2], toSupport) > 0.999f * whole,
					"a poids 1, le bassin glisse VERS le milieu du pied d'appui");
	ASSERT_TRUE_MSG(margin[2] >= 0.03f - 1e-3f || whole >= 0.15f - 1e-4f,
					"a poids 1, la marge voulue est atteinte (ou le glissement est a sa borne)");
	ASSERT_TRUE_MSG(std::fabs(half - 0.5f * whole) < 1e-5f, "a poids 0,5, le bassin glisse de la moitie");
	ASSERT_TRUE_MSG(whole <= 0.15f + 1e-5f, "le glissement ne depasse pas sa borne");
}
