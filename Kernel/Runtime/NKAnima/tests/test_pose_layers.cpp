// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_pose_layers.cpp — LE BANC DE LA PILE DE COUCHES DE POSES
// (Blend/NkPoseLayers.h, 13/10/2026).
//
// D'ou il vient : le patient virtuel de PV3DE fabrique ses gestes (une image d'un
// mouvement de l'artiste, un poing) et les melangeait par des appels epars. La pile
// range ces poses en couches : l'ordre est la priorite, chaque couche a son poids et
// un poids par os.
//
// Chaque critere est MESURE (la valeur est imprimee) ; la mutation, posee dans le
// MEME binaire par NK_RT_MUTATION :
//
//   une couche pese ce que dit son poids            layers_no_weight   (CP1, CP2, CP3)
//
//   NK_RT_MUTATION=layers_no_weight ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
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

namespace {

	struct Mutations {
			Mutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				NkRtSetMutations((e != nullptr && std::strstr(e, "layers_no_weight") != nullptr)
									 ? (uint32)NK_RtMutation_Layers_No_Weight
									 : 0u);
			}

			~Mutations() {
				NkRtSetMutations(0u);
			}
	};

	NkQuatf Turn(float32 x, float32 y, float32 z, float32 angle) {
		const NkRtQuat q = QFromAxisAngle(Normalize(V3(x, y, z), V3(0.f, 1.f, 0.f)), angle);
		return NkQuatf(q.x, q.y, q.z, q.w);
	}

	/// L'angle (radians) entre deux rotations.
	float32 Gap(const NkQuatf &a, const NkQuatf &b) {
		return Length(QToRotVec(QMul(QConj(Q(a.x, a.y, a.z, a.w)), Q(b.x, b.y, b.z, b.w))));
	}

	bool Same(const NkQuatf &a, const NkQuatf &b) {
		return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
	}

	/// Une pose de quatre os, chacun tourne a sa facon (`graine` change les angles).
	NkAnimPose Pose(float32 seed) {
		NkAnimPose p;
		p.bones.Resize(4);
		for (int32 j = 0; j < 4; ++j) {
			p.bones[(usize)j].r = Turn(1.f + (float32)j, seed, 0.5f - (float32)j, 0.3f * seed + 0.2f * (float32)j);
			p.bones[(usize)j].t = {0.1f * (float32)j, seed, 0.f};
		}
		return p;
	}

} // namespace

// -----------------------------------------------------------------------------
// CP1 — UNE COUCHE DE REMPLACEMENT PESE CE QUE DIT SON POIDS. A poids 0 la pose est
// celle de la base, au bit pres ; a poids 1, celle de la couche ; a poids 0,4, la
// meme que NkBlendPose (au bit pres : la pile n'a pas d'autre melange que lui). Un
// poids par os : les os a 0 gardent la base, au bit pres.
//                                                    [mutation : layers_no_weight]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CP1_A_layer_weighs_what_its_weight_says) {
	Mutations _m;
	const NkAnimPose base = Pose(1.f), target = Pose(2.2f);
	for (float32 w : {0.f, 0.4f, 1.f}) {
		NkPoseLayerStack pile;
		pile.Add("geste", NkPoseLayerMode::NK_PoseLayerMode_Override, w).pose = target;
		NkAnimPose out, expected = base;
		pile.Evaluate(base, out);
		NkBlendPose(expected, target, w);
		bool same = out.bones.Size() == 4u;
		float32 toBase = 0.f, toTarget = 0.f;
		for (usize j = 0; j < 4 && same; ++j) {
			same = Same(out.bones[j].r, expected.bones[j].r) && out.bones[j].t.x == expected.bones[j].t.x;
			toBase = std::fmax(toBase, Gap(out.bones[j].r, base.bones[j].r));
			toTarget = std::fmax(toTarget, Gap(out.bones[j].r, target.bones[j].r));
		}
		std::printf(
			"  [CP1] poids %.1f : a %.3f rad de la base, a %.3f rad de la couche ; pareil que NkBlendPose : %s\n",
			(double)w, (double)toBase, (double)toTarget, same ? "oui" : "NON");
		ASSERT_TRUE_MSG(same, "la pile melange par NkBlendPose, au bit pres");
		if (w == 0.f) {
			// Au BIT pres (l'angle entre un quaternion et lui-meme n'est pas exactement 0 :
			// l'instrument `Ecart` ne peut pas le dire, la comparaison des quatre nombres si).
			bool intact = true;
			for (usize j = 0; j < 4; ++j) {
				intact = intact && Same(out.bones[j].r, base.bones[j].r) && out.bones[j].t.x == base.bones[j].t.x &&
						 out.bones[j].t.y == base.bones[j].t.y;
			}
			ASSERT_TRUE_MSG(intact, "a poids 0, la couche ne touche a rien, au bit pres");
		}
		if (w == 1.f) {
			ASSERT_TRUE_MSG(toTarget < 1e-3f, "a poids 1, la pose est celle de la couche");
		}
	}
	// Un poids par os : les os 0 et 3 gardent la base.
	NkPoseLayerStack pile;
	NkPoseLayer &l = pile.Add("bras droit seul");
	l.pose = target;
	for (float32 w : {0.f, 1.f, 1.f, 0.f}) {
		l.boneWeights.PushBack(w);
	}
	NkAnimPose out;
	pile.Evaluate(base, out);
	ASSERT_TRUE_MSG(Same(out.bones[0].r, base.bones[0].r) && Same(out.bones[3].r, base.bones[3].r),
					"un os au poids 0 garde la base, au bit pres");
	ASSERT_TRUE_MSG(Gap(out.bones[1].r, target.bones[1].r) < 1e-3f && Gap(out.bones[2].r, target.bones[2].r) < 1e-3f,
					"un os au poids 1 prend la couche");
}

// -----------------------------------------------------------------------------
// CP2 — L'ORDRE EST LA PRIORITE. Deux couches de remplacement sur les memes os : a
// poids 1 la DERNIERE l'emporte ; a poids 0,5 elle laisse la moitie de la premiere.
// « Qui tient cet os ? » : les parts de la base et des couches font 1.
//                                                    [mutation : layers_no_weight]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CP2_Layer_order_is_the_priority) {
	Mutations _m;
	const NkAnimPose base = Pose(1.f), a = Pose(2.2f), b = Pose(-1.4f);
	{
		NkPoseLayerStack pile;
		pile.Add("premiere").pose = a;
		pile.Add("derniere").pose = b;
		NkAnimPose out;
		pile.Evaluate(base, out);
		float32 worst = 0.f;
		for (usize j = 0; j < 4; ++j) {
			worst = std::fmax(worst, Gap(out.bones[j].r, b.bones[j].r));
		}
		std::printf("  [CP2] deux couches a poids 1 : la pose est a %.2e rad de la DERNIERE\n", (double)worst);
		ASSERT_TRUE_MSG(worst < 1e-3f, "a poids 1, la derniere couche l'emporte");
	}
	{
		NkPoseLayerStack pile;
		pile.Add("premiere", NkPoseLayerMode::NK_PoseLayerMode_Override, 0.8f).pose = a;
		pile.Add("derniere", NkPoseLayerMode::NK_PoseLayerMode_Override, 0.5f).pose = b;
		NkAnimPose out, expected = base;
		pile.Evaluate(base, out);
		NkBlendPose(expected, a, 0.8f);
		NkBlendPose(expected, b, 0.5f);
		bool same = true;
		for (usize j = 0; j < 4; ++j) {
			same = same && Same(out.bones[j].r, expected.bones[j].r);
		}
		NkVector<float32> parts;
		float32 partBase = 0.f;
		pile.Contributions(1u, parts, partBase);
		std::printf("  [CP2] poids 0,8 puis 0,5 : la base tient %.2f de l'os, la premiere %.2f, la derniere %.2f "
					"(somme %.3f)\n",
					(double)partBase, (double)parts[0], (double)parts[1], (double)(partBase + parts[0] + parts[1]));
		ASSERT_TRUE_MSG(same, "deux couches : la base, puis la premiere, puis la derniere (NkBlendPose deux fois)");
		ASSERT_TRUE_MSG(std::fabs(partBase - 0.1f) < 1e-6f && std::fabs(parts[0] - 0.4f) < 1e-6f &&
							std::fabs(parts[1] - 0.5f) < 1e-6f,
						"la derniere tient 0,5, la premiere 0,8 du reste, la base le reste");
		ASSERT_TRUE_MSG(std::fabs(partBase + parts[0] + parts[1] - 1.f) < 1e-6f, "les parts font 1");
	}
}

// -----------------------------------------------------------------------------
// CP3 — UNE COUCHE ADDITIVE AJOUTE SON ECART sans rien retirer aux autres : la pose
// est celle de NkApplyAdditive (au bit pres) ; l'ecart d'un geste (NkMakeAdditive)
// rajoute a sa propre reference rend le geste.
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CP3_An_additive_layer_adds_its_offset) {
	Mutations _m;
	const NkAnimPose base = Pose(1.f), gesture = Pose(2.2f), other = Pose(-0.6f);
	NkAnimPose gap;
	NkMakeAdditive(gesture, base, gap);
	NkPoseLayerStack pile;
	pile.Add("ecart", NkPoseLayerMode::NK_PoseLayerMode_Additive, 1.f).pose = gap;
	NkAnimPose out;
	pile.Evaluate(base, out);
	float32 worst = 0.f;
	for (usize j = 0; j < 4; ++j) {
		worst = std::fmax(worst, Gap(out.bones[j].r, gesture.bones[j].r));
	}
	std::printf("  [CP3] l'ecart d'un geste rajoute a sa reference : a %.2e rad du geste\n", (double)worst);
	ASSERT_TRUE_MSG(worst < 1e-3f, "la reference plus l'ecart rend le geste");
	// Sur une autre base, a poids 0,5 : NkApplyAdditive, au bit pres.
	NkPoseLayerStack p2;
	p2.Add("ecart", NkPoseLayerMode::NK_PoseLayerMode_Additive, 0.5f).pose = gap;
	NkAnimPose o2, expected = other;
	p2.Evaluate(other, o2);
	NkApplyAdditive(expected, gap, 0.5f);
	bool same = true;
	for (usize j = 0; j < 4; ++j) {
		same = same && Same(o2.bones[j].r, expected.bones[j].r);
	}
	NkVector<float32> parts;
	float32 partBase = 0.f;
	p2.Contributions(0u, parts, partBase);
	ASSERT_TRUE_MSG(same, "une couche additive est NkApplyAdditive, au bit pres");
	ASSERT_TRUE_MSG(partBase == 1.f && std::fabs(parts[0] - 0.5f) < 1e-6f,
					"une couche additive ne retire rien a la base");
}
