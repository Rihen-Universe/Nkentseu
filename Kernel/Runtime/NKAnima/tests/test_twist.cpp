// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_twist.cpp — LE BANC DE LA TORSION DES OS (Realtime/
// NkRtTwist.h, 13/10/2026).
//
// D'ou il vient : les bras du patient virtuel de PV3DE se tordaient « comme un
// elastique » (Rodolf, 13/10). Rien ne mesurait une torsion (le banc de PV3DE
// compare des longueurs d'aretes), rien ne la bornait ni ne la repartissait.
//
// Chaque critere est MESURE (la valeur est imprimee). TW1 etalonne l'instrument
// sur des angles CONNUS (2000 rotations fabriquees) ; les trois autres ont LEUR
// mutation, posee dans le MEME binaire par la variable d'environnement
// NK_RT_MUTATION :
//
//   la torsion d'un os se lit dans SON repere        twist_parent_frame  (TW2)
//   la borne reporte l'excedent sur le parent        twist_no_carry      (TW3)
//   ... ou le rend a l'enfant (l'os ne se tord pas)  twist_no_carry      (TW5)
//   les os de torsion repartissent la torsion        twist_no_spread     (TW4)
//
//   NK_RT_MUTATION=twist_no_carry ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
//   -> TW3 doit ROUGIR (l'enfant change d'orientation dans le monde).
//
// L'humanoide d'essai est pris AVEC des rotations de repos quelconques
// (twistedBind) : l'outil ne doit rien supposer des reperes des os.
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

	constexpr float32 kPi = 3.14159265358979f;

	float32 Deg(float32 rad) {
		return rad * 180.f / kPi;
	}

	float32 Rad(float32 deg) {
		return deg * kPi / 180.f;
	}

	uint32 RequestedMutations() {
		const char *e = std::getenv("NK_RT_MUTATION");
		if (e == nullptr)
			return 0u;
		uint32 b = 0u;
		if (std::strstr(e, "twist_no_carry") != nullptr)
			b |= NK_RtMutation_Twist_No_Carry;
		if (std::strstr(e, "twist_no_spread") != nullptr)
			b |= NK_RtMutation_Twist_No_Spread;
		if (std::strstr(e, "twist_parent_frame") != nullptr)
			b |= NK_RtMutation_Twist_Parent_Frame;
		return b;
	}

	struct Mutations {
			Mutations() {
				NkRtSetMutations(RequestedMutations());
			}

			~Mutations() {
				NkRtSetMutations(0u);
			}
	};

	/// Un generateur de nombres (deterministe) dans [0 ; 1[.
	struct Random {
			uint32 e = 20261013u;

			float32 Pop() {
				e = e * 1664525u + 1013904223u;
				return (float32)((e >> 8) & 0xFFFFu) / 65536.f;
			}

			NkVec3f Axis() {
				for (;;) {
					const NkVec3f v = V3(Pop() * 2.f - 1.f, Pop() * 2.f - 1.f, Pop() * 2.f - 1.f);
					const float32 l = Length(v);
					if (l > 0.2f && l <= 1.f)
						return Scale(v, 1.f / l);
				}
			}
	};

	/// L'angle (radians) entre deux rotations.
	float32 Gap(const NkRtQuat &a, const NkRtQuat &b) {
		return QAngle(QMul(QConj(a), b));
	}

	/// L'axe d'un os dans SON repere : la ou est attache l'os suivant.
	NkVec3f BoneAxis(const NkRtTestHumanoid &h, int32 next) {
		return Normalize(Origin(h.bindLocal[(usize)next]), V3(0.f, 1.f, 0.f));
	}

} // namespace

// -----------------------------------------------------------------------------
// TW1 — LA DECOMPOSITION est exacte : q = balancement * torsion, la torsion tourne
// autour de l'axe donne, l'axe du balancement lui est perpendiculaire, et l'angle
// rendu est celui qu'on a mis.
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, TW1_Swing_twist_decomposition) {
	Mutations _m;
	Random rng;
	float32 worstRecomposition = 0.f, worstAxis = 0.f, worstPerp = 0.f, worstAngle = 0.f, worstSign = 0.f;
	for (int32 k = 0; k < 2000; ++k) {
		const NkVec3f a = rng.Axis();
		// Un balancement autour d'un axe PERPENDICULAIRE a `a`, puis une torsion connue.
		const NkVec3f p = Normalize(Cross(a, rng.Axis()), AnyPerpendicular(a));
		const float32 swing = (rng.Pop() * 2.f - 1.f) * Rad(150.f);
		const float32 torsion = (rng.Pop() * 2.f - 1.f) * Rad(170.f);
		const NkRtQuat q = QMul(QFromAxisAngle(p, swing), QFromAxisAngle(a, torsion));
		NkRtQuat s, t;
		NkRtSwingTwist(q, a, s, t);
		worstRecomposition = std::fmax(worstRecomposition, Gap(QMul(s, t), q));
		// La torsion ne deplace pas son axe ; l'axe du balancement est perpendiculaire.
		worstAxis = std::fmax(worstAxis, Length(Sub(QRotate(t, a), a)));
		worstPerp = std::fmax(worstPerp, std::fabs(s.x * a.x + s.y * a.y + s.z * a.z));
		worstAngle = std::fmax(worstAngle, std::fabs(NkRtTwistAngle(q, a) - torsion));
		// Le meme angle pour q et -q (la meme rotation).
		worstSign =
			std::fmax(worstSign, std::fabs(NkRtTwistAngle(Q(-q.x, -q.y, -q.z, -q.w), a) - NkRtTwistAngle(q, a)));
	}
	std::printf(
		"  [TW1] 2000 rotations : recomposition %.2e rad, axe de la torsion %.2e, balancement perpendiculaire %.2e, "
		"angle rendu a %.2e rad pres, q et -q a %.2e\n",
		(double)worstRecomposition, (double)worstAxis, (double)worstPerp, (double)worstAngle, (double)worstSign);
	ASSERT_TRUE_MSG(worstRecomposition < 1e-3f, "balancement * torsion redonne la rotation (< 1e-3 rad)");
	ASSERT_TRUE_MSG(worstAxis < 1e-4f, "la torsion tourne autour de l'axe donne");
	ASSERT_TRUE_MSG(worstPerp < 1e-4f, "l'axe du balancement est perpendiculaire a l'axe de l'os");
	ASSERT_TRUE_MSG(worstAngle < 1e-3f, "l'angle de torsion rendu est celui qu'on a mis (< 1e-3 rad)");
	ASSERT_TRUE_MSG(worstSign < 1e-4f, "q et -q ont la meme torsion");
}

// -----------------------------------------------------------------------------
// TW2 — LA TORSION D'UN OS, sur l'humanoide d'essai aux reperes quelconques : la
// main tournee de 70 degres autour de l'avant-bras rend 70 ; le coude plie (un
// balancement pur de l'avant-bras) ne rend aucune torsion ; le bras tourne sur son
// axe rend l'angle mis.                        [mutation : twist_parent_frame]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, TW2_Bone_twist_any_frames) {
	Mutations _m;
	for (int32 twisted = 0; twisted < 2; ++twisted) {
		NkRtTestHumanoid h;
		NkRtMakeTestHumanoid(h, twisted != 0);
		const NkRtQuat mainRef = QFromMat(h.bindLocal[(usize)h.handR]),
					   beforeRef = QFromMat(h.bindLocal[(usize)h.foreArmR]);
		const NkRtQuat armRef = QFromMat(h.bindLocal[(usize)h.upperArmR]);
		const NkVec3f forearmAxis = BoneAxis(h, h.handR); // dans le repere de l'avant-bras
		const NkVec3f armAxis = BoneAxis(h, h.foreArmR);  // dans le repere du bras
		// La main tourne de 70 degres autour de l'axe de l'avant-bras (repere du parent).
		const NkRtQuat main70 = QMul(QFromAxisAngle(forearmAxis, Rad(70.f)), mainRef);
		const float32 tMain = Deg(NkRtChildTwist(mainRef, main70, forearmAxis));
		// Le coude plie de 80 degres autour d'un axe perpendiculaire a l'avant-bras.
		const NkVec3f bend = AnyPerpendicular(forearmAxis);
		const NkRtQuat elbow80 = QMul(beforeRef, QFromAxisAngle(bend, Rad(80.f)));
		const float32 tElbow = Deg(NkRtBoneTwist(beforeRef, elbow80, forearmAxis));
		// Le bras tourne de -55 degres sur son axe (rotation de l'humerus).
		const NkRtQuat arm55 = QMul(armRef, QFromAxisAngle(armAxis, Rad(-55.f)));
		const float32 tArm = Deg(NkRtBoneTwist(armRef, arm55, armAxis));
		std::printf("  [TW2] reperes %s : main tournee de 70 -> %.3f deg ; coude plie de 80 -> torsion %.4f deg ; bras "
					"tourne de "
					"-55 -> %.3f deg\n",
					twisted ? "quelconques" : "droits", (double)tMain, (double)tElbow, (double)tArm);
		ASSERT_TRUE_MSG(std::fabs(tMain - 70.f) < 0.05f, "la main tournee de 70 degres autour de l'avant-bras rend 70");
		ASSERT_TRUE_MSG(std::fabs(tElbow) < 0.05f, "plier le coude n'est pas une torsion");
		ASSERT_TRUE_MSG(std::fabs(tArm + 55.f) < 0.05f, "le bras tourne de -55 degres sur son axe rend -55");
	}
}

// -----------------------------------------------------------------------------
// TW3 — BORNER ET REPORTER. La main est tournee de 80 degres (et pliee) ; la borne
// du poignet est +-20. Apres : la main est a 20, l'avant-bras a pris 60 autour de
// son axe, et la main n'a bouge NI de place NI d'orientation dans le monde. Dans la
// borne, rien n'est touche (au bit pres).      [mutation : twist_no_carry]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, TW3_Twist_limit_and_carry_to_the_parent) {
	Mutations _m;
	for (int32 twisted = 0; twisted < 2; ++twisted) {
		NkRtTestHumanoid h;
		NkRtMakeTestHumanoid(h, twisted != 0);
		NkRtRig rig;
		ASSERT_TRUE(rig.Build(h.parents.Data(), (uint32)h.parents.Size(), h.names.Data()));
		const uint32 n = rig.Count();
		NkVector<NkMat4f> local, world, worldBefore;
		local.Resize(n);
		world.Resize(n);
		worldBefore.Resize(n);
		for (uint32 j = 0; j < n; ++j)
			local[j] = h.bindLocal[j];
		const NkRtQuat mainRef = QFromMat(h.bindLocal[(usize)h.handR]),
					   beforeRef = QFromMat(h.bindLocal[(usize)h.foreArmR]);
		const NkVec3f axis = BoneAxis(h, h.handR); // l'axe de l'avant-bras, dans son repere
		// Le coude plie de 50 degres ; la main plie de 25 degres puis tourne de 80.
		NkRtQuat before = QMul(beforeRef, QFromAxisAngle(AnyPerpendicular(axis), Rad(50.f)));
		NkRtQuat mainQ =
			QMul(QFromAxisAngle(axis, Rad(80.f)), QMul(QFromAxisAngle(AnyPerpendicular(axis), Rad(25.f)), mainRef));
		auto SetLandmark = [&](const NkRtQuat &qa, const NkRtQuat &qm) {
			local[(usize)h.foreArmR] = MatFrom(qa, V3(1.f, 1.f, 1.f), Origin(h.bindLocal[(usize)h.foreArmR]));
			local[(usize)h.handR] = MatFrom(qm, V3(1.f, 1.f, 1.f), Origin(h.bindLocal[(usize)h.handR]));
		};
		SetLandmark(before, mainQ);
		rig.LocalToWorld(local.Data(), worldBefore.Data());
		NkRtTwistLimit bound;
		bound.minAngle = Rad(-20.f);
		bound.maxAngle = Rad(20.f);
		const float32 forearmBefore = NkRtBoneTwist(beforeRef, before, axis);
		const NkRtTwistCarry r = NkRtLimitTwistCarry(before, mainQ, mainRef, axis, bound);
		SetLandmark(before, mainQ);
		rig.LocalToWorld(local.Data(), world.Data());
		const float32 orientation = Gap(QFromMat(worldBefore[(usize)h.handR]), QFromMat(world[(usize)h.handR]));
		const float32 place = Distance(Origin(worldBefore[(usize)h.handR]), Origin(world[(usize)h.handR]));
		const float32 taken = NkRtBoneTwist(beforeRef, before, axis) - forearmBefore;
		std::printf("  [TW3] reperes %s : main %.2f -> %.2f deg (borne 20), reportes %.2f deg, l'avant-bras a tourne "
					"de %.2f deg sur son "
					"axe ; la main dans le monde : orientation a %.2e rad, place a %.2e m\n",
					twisted ? "quelconques" : "droits", (double)Deg(r.before), (double)Deg(r.after),
					(double)Deg(r.carried), (double)Deg(taken), (double)orientation, (double)place);
		ASSERT_TRUE_MSG(std::fabs(Deg(r.before) - 80.f) < 0.1f, "la torsion de la main est mesuree a 80 degres");
		ASSERT_TRUE_MSG(std::fabs(Deg(r.after) - 20.f) < 0.1f, "apres : la main est a sa borne (20 degres)");
		ASSERT_TRUE_MSG(std::fabs(Deg(taken) - 60.f) < 0.1f,
						"l'avant-bras a pris l'excedent (60 degres) autour de son axe");
		ASSERT_TRUE_MSG(orientation < 1e-3f, "la main garde son orientation dans le monde (< 1e-3 rad)");
		ASSERT_TRUE_MSG(place < 1e-5f, "la main garde sa place dans le monde");
		// Dans la borne : rien n'est touche, au bit pres.
		NkRtQuat a2 = beforeRef, m2 = QMul(QFromAxisAngle(axis, Rad(12.f)), mainRef);
		const NkRtQuat a0 = a2, m0 = m2;
		const NkRtTwistCarry r2 = NkRtLimitTwistCarry(a2, m2, mainRef, axis, bound);
		ASSERT_TRUE_MSG(r2.carried == 0.f && std::memcmp(&a2, &a0, sizeof(a0)) == 0 &&
							std::memcmp(&m2, &m0, sizeof(m0)) == 0,
						"dans la borne, les deux rotations sont rendues telles quelles");
	}
}

// -----------------------------------------------------------------------------
// TW4 — LES OS DE TORSION REPARTISSENT. Un avant-bras d'essai : des anneaux de
// peau le long de l'os, attaches a l'os ; la main tourne de 90 degres. Sans os de
// torsion, la peau ne tourne pas du tout le long de l'avant-bras et saute de 90
// degres au poignet. Avec deux os de torsion (repartition des poids, angle de
// chaque station), chaque anneau tourne de s x 90, et le plus grand saut entre
// deux anneaux voisins est celui d'une rampe.     [mutation : twist_no_spread]
// De meme pour le bras (la torsion de l'os lui-meme, retenue a l'epaule).
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, TW4_Twist_bones_share_the_twist) {
	Mutations _m;
	constexpr uint32 kRings = 11u;
	const float32 torsion = Rad(90.f);
	for (int32 regime = 0; regime < 2; ++regime) {
		const NkRtTwistMode mode = regime == 0 ? NK_RtTwistMode_Follow_Child : NK_RtTwistMode_Hold_Parent;
		const NkRtTwistChain chain = NkRtMakeTwistChain(mode, 2u);
		// Les joints : 0 l'os, 1 et 2 ses os de torsion, 3 un voisin (le coude, l'epaule).
		uint32 station[kNkRtTwistMaxStations] = {};
		for (uint32 k = 0, t = 1u; k < chain.count; ++k)
			station[k] = k == chain.self ? 0u : t++;
		float32 worstGap = 0.f, worstJump = 0.f, worstSum = 0.f, moved = 0.f;
		float32 before = 0.f;
		for (uint32 a = 0; a < kRings; ++a) {
			const float32 s = (float32)a / (float32)(kRings - 1u);
			// Le sommet de l'anneau : 85 % sur l'os, 15 % sur un voisin (quatre cases).
			uint32 joints[4] = {0u, 3u, 0u, 0u};
			float32 weight[4] = {0.85f, 0.15f, 0.f, 0.f};
			moved += NkRtTwistReweight(joints, weight, 4u, 0u, s, chain, station);
			float32 sum = 0.f, angle = 0.f;
			for (uint32 i = 0; i < 4u; ++i) {
				sum += weight[i];
				// Ce que la peau tourne autour de l'axe : la somme ponderee de ce que
				// chaque joint tourne (l'os : la torsion entiere en HOLD_PARENT, rien en
				// FOLLOW_CHILD ; une station : en plus, son angle ; le voisin : rien).
				if (weight[i] <= 0.f || joints[i] == 3u)
					continue;
				uint32 k = 0;
				for (; k < chain.count && station[k] != joints[i]; ++k) {
				}
				const float32 ofBone = mode == NK_RtTwistMode_Hold_Parent ? torsion : 0.f;
				angle += weight[i] * (ofBone + NkRtTwistStationAngle(chain, k, torsion));
			}
			angle /= 0.85f; // la part portee par la chaine
			worstSum = std::fmax(worstSum, std::fabs(sum - 1.f));
			worstGap = std::fmax(worstGap, std::fabs(angle - s * torsion));
			if (a > 0u)
				worstJump = std::fmax(worstJump, std::fabs(angle - before));
			before = angle;
		}
		// Le dernier saut : au bout de l'os en FOLLOW_CHILD (la main tourne de toute la
		// torsion), a son origine en HOLD_PARENT (le parent ne tourne pas).
		const float32 edge = mode == NK_RtTwistMode_Follow_Child ? std::fabs(torsion - before) : 0.f;
		worstJump = std::fmax(worstJump, edge);
		std::printf(
			"  [TW4] %s, 2 os de torsion, torsion de 90 deg, %u anneaux : la peau a %.2f deg de s x 90 au plus ; le "
			"plus grand saut "
			"entre voisins %.1f deg (une rampe : 9) ; somme des poids a %.1e de 1 ; poids deplace faute de case %.3f\n",
			regime == 0 ? "avant-bras (suit la main)" : "bras (retenu a l'epaule)", kRings, (double)Deg(worstGap),
			(double)Deg(worstJump), (double)worstSum, (double)moved);
		ASSERT_TRUE_MSG(worstSum < 1e-5f, "la somme des poids de chaque sommet reste 1");
		ASSERT_TRUE_MSG(Deg(worstGap) < 0.5f, "chaque anneau tourne de s x la torsion (a 0,5 degre)");
		ASSERT_TRUE_MSG(Deg(worstJump) < 15.f, "aucun saut de torsion entre anneaux voisins (< 15 degres pour 90)");
		ASSERT_TRUE_MSG(moved == 0.f, "aucun poids deplace : quatre cases suffisent a ce sommet");
		ASSERT_TRUE_MSG(std::fabs(NkRtTwistSkinShare(chain, 0.5f) - 0.5f) < 1e-5f,
						"a mi-os la peau suit la moitie de la torsion");
		// Le plus grand saut entre stations voisines : la moitie de la torsion avec deux
		// os de torsion poses ; la torsion ENTIERE si aucune station n'a tourne.
		float32 poses[kNkRtTwistMaxStations] = {}, still[kNkRtTwistMaxStations] = {};
		for (uint32 k = 0; k < chain.count; ++k) {
			poses[k] = NkRtTwistStationAngle(chain, k, torsion);
		}
		const float32 poseJump = NkRtTwistMaxStep(chain, torsion, poses),
					  rawJump = NkRtTwistMaxStep(chain, torsion, still);
		std::printf("  [TW4] le plus grand saut entre stations : %.1f deg posees, %.1f deg immobiles (torsion 90)\n",
					(double)Deg(poseJump), (double)Deg(rawJump));
		ASSERT_TRUE_MSG(std::fabs(Deg(poseJump) - 45.f) < 0.1f,
						"deux os de torsion poses : le plus grand saut est la moitie de la torsion");
		ASSERT_TRUE_MSG(std::fabs(Deg(rawJump) - 90.f) < 0.1f,
						"des stations immobiles : le saut est la torsion entiere");
		// L'articulation garde sa part : deux os de torsion font TROIS sauts egaux (30
		// degres pour 90), et la somme des angles ne depasse jamais la torsion.
		const NkRtTwistChain part = NkRtMakeTwistChain(mode, 2u, true);
		float32 posesPart[kNkRtTwistMaxStations] = {};
		for (uint32 k = 0; k < part.count; ++k) {
			posesPart[k] = NkRtTwistStationAngle(part, k, torsion);
		}
		const float32 partJump = NkRtTwistMaxStep(part, torsion, posesPart);
		std::printf("  [TW4] l'articulation garde sa part : stations a %.0f, %.0f, %.0f deg ; le plus grand saut %.1f "
					"deg (torsion 90)\n",
					(double)Deg(posesPart[0]), (double)Deg(posesPart[1]), (double)Deg(posesPart[2]),
					(double)Deg(partJump));
		ASSERT_TRUE_MSG(std::fabs(Deg(partJump) - 30.f) < 0.1f,
						"l'articulation garde sa part : deux os de torsion, trois sauts de 30 degres");
	}
	// Quatre cases pleines : la repartition fond la plus faible influence, la somme tient.
	{
		const NkRtTwistChain chain = NkRtMakeTwistChain(NK_RtTwistMode_Follow_Child, 2u);
		const uint32 station[3] = {0u, 1u, 2u};
		uint32 joints[4] = {0u, 5u, 6u, 7u};
		float32 weight[4] = {0.60f, 0.25f, 0.10f, 0.05f};
		const float32 moved = NkRtTwistReweight(joints, weight, 4u, 0u, 0.25f, chain, station);
		const float32 sum = weight[0] + weight[1] + weight[2] + weight[3];
		std::printf("  [TW4] quatre cases pleines, s = 0,25 : poids deplace %.3f, somme %.6f\n", (double)moved,
					(double)sum);
		ASSERT_TRUE_MSG(std::fabs(sum - 1.f) < 1e-5f, "quatre cases pleines : la somme des poids reste 1");
		ASSERT_TRUE_MSG(moved > 0.f && moved <= 0.051f, "seule la plus faible influence (5 %) est fondue");
	}
}

// -----------------------------------------------------------------------------
// TW5 — RENDRE A L'ENFANT la torsion d'un os qui ne doit pas se tordre. L'avant-bras
// (plie de 60 degres) a ete tordu de 30 degres par une IK ; sa borne est 0. Apres :
// l'avant-bras est a 0, la main a pris 30 degres autour de l'axe de l'avant-bras, et
// elle n'a bouge NI de place NI d'orientation dans le monde.  [mutation : twist_no_carry]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, TW5_A_bone_twist_handed_to_its_child) {
	Mutations _m;
	for (int32 twisted = 0; twisted < 2; ++twisted) {
		NkRtTestHumanoid h;
		NkRtMakeTestHumanoid(h, twisted != 0);
		NkRtRig rig;
		ASSERT_TRUE(rig.Build(h.parents.Data(), (uint32)h.parents.Size(), h.names.Data()));
		const uint32 n = rig.Count();
		NkVector<NkMat4f> local, world, worldBefore;
		local.Resize(n);
		world.Resize(n);
		worldBefore.Resize(n);
		for (uint32 j = 0; j < n; ++j)
			local[j] = h.bindLocal[j];
		const NkRtQuat mainRef = QFromMat(h.bindLocal[(usize)h.handR]),
					   beforeRef = QFromMat(h.bindLocal[(usize)h.foreArmR]);
		const NkVec3f axis = BoneAxis(h, h.handR);
		NkRtQuat before =
			QMul(beforeRef, QMul(QFromAxisAngle(AnyPerpendicular(axis), Rad(60.f)), QFromAxisAngle(axis, Rad(30.f))));
		NkRtQuat mainQ = QMul(QFromAxisAngle(AnyPerpendicular(axis), Rad(-15.f)), mainRef);
		auto SetLandmark = [&](const NkRtQuat &qa, const NkRtQuat &qm) {
			local[(usize)h.foreArmR] = MatFrom(qa, V3(1.f, 1.f, 1.f), Origin(h.bindLocal[(usize)h.foreArmR]));
			local[(usize)h.handR] = MatFrom(qm, V3(1.f, 1.f, 1.f), Origin(h.bindLocal[(usize)h.handR]));
		};
		SetLandmark(before, mainQ);
		rig.LocalToWorld(local.Data(), worldBefore.Data());
		const float32 handBefore = NkRtChildTwist(mainRef, mainQ, axis);
		NkRtTwistLimit bound;
		bound.minAngle = 0.f;
		bound.maxAngle = 0.f;
		const NkRtTwistCarry r = NkRtLimitTwistToChild(before, mainQ, beforeRef, axis, bound);
		SetLandmark(before, mainQ);
		rig.LocalToWorld(local.Data(), world.Data());
		const float32 orientation = Gap(QFromMat(worldBefore[(usize)h.handR]), QFromMat(world[(usize)h.handR]));
		const float32 place = Distance(Origin(worldBefore[(usize)h.handR]), Origin(world[(usize)h.handR]));
		const float32 taken = NkRtChildTwist(mainRef, mainQ, axis) - handBefore;
		std::printf("  [TW5] reperes %s : avant-bras %.2f -> %.2f deg (borne 0), la main a pris %.2f deg ; la main "
					"dans le monde : "
					"orientation a %.2e rad, place a %.2e m\n",
					twisted ? "quelconques" : "droits", (double)Deg(r.before), (double)Deg(r.after), (double)Deg(taken),
					(double)orientation, (double)place);
		ASSERT_TRUE_MSG(std::fabs(Deg(r.before) - 30.f) < 0.1f, "la torsion de l'avant-bras est mesuree a 30 degres");
		ASSERT_TRUE_MSG(std::fabs(Deg(r.after)) < 0.1f, "apres : l'avant-bras ne se tord plus");
		ASSERT_TRUE_MSG(std::fabs(Deg(taken) - 30.f) < 0.1f,
						"la main a pris les 30 degres autour de l'axe de l'avant-bras");
		ASSERT_TRUE_MSG(orientation < 1e-3f, "la main garde son orientation dans le monde (< 1e-3 rad)");
		ASSERT_TRUE_MSG(place < 1e-5f, "la main garde sa place dans le monde");
	}
}
