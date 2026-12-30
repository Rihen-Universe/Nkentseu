/**
 * @file test_constraints.cpp
 * @brief LE BANC DES CONTRAINTES D'OS
 *        (Realtime/NkRtConstraints.h, 14/10/2026) : l'IK d'une chaine de N os, la visee,
 *        les limites d'angle (balancement en ellipse + torsion).
 * @details D'ou il vient : le document produit de NkAnimaEditor (design/07, § 4.4, manque
 *          n° 7) demande une chaine IK a plus de deux os et des limites d'angle ; les yeux
 *          du patient de PV3DE et les personnages de Nogee ont besoin de regarder une cible.
 *
 *          Chaque critere est MESURE (la valeur est imprimee) ; sa mutation, posee dans le
 *          MEME binaire par NK_RT_MUTATION, doit le faire rougir :
 *
 *            le bout de la chaine atteint la cible, la base tient     chain_no_anchor (CT1)
 *            les joints interieurs plient du cote du pole             chain_pole_off  (CT2)
 *            le dosage a 0,5 fait la moitie de l'angle                weight_full     (CT3, CT5)
 *            la visee garde le haut (pas de roulis)                   aim_no_up       (CT4)
 *            la visee ne sort pas de son cone                         aim_no_limit    (CT5)
 *            le balancement reste dans l'ellipse, la torsion bornee   limit_off       (CT6)
 *            la copie ignore la rotation du parent de la source       copy_world_naive (CT7) ; weight_full (CT7)
 *            la chaine suit la courbe, pas le polygone des points     spline_chord    (CT8)
 *            une chaine fausse est refusee                            chain_no_check  (CT9)
 *            le genou ne claque pas pres de la jambe tendue           soft_reach_off  (CT10)
 *            le passage FK -> IK ne fait pas sauter le membre         pole_flat       (CT11)
 *            le pli de chaque joint reste borne pendant la resolution bend_free       (CT12)
 *
 *            NK_RT_MUTATION=chain_no_anchor ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKAnima/NKAnima.h"
#include "NKAnima/Realtime/NkRtConstraints.h"
#include "NKAnima/Realtime/NkRtHingeIK.h"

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

	constexpr float32 kDeg = 3.14159265358979f / 180.f;

	struct NkMutations {
			NkMutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				uint32 bits = 0u;
				if (e != nullptr) {
					bits |= std::strstr(e, "chain_no_anchor") ? (uint32)NK_RtConstraintMutation_Chain_No_Anchor : 0u;
					bits |= std::strstr(e, "chain_pole_off") ? (uint32)NK_RtConstraintMutation_Chain_Pole_Off : 0u;
					bits |= std::strstr(e, "aim_no_limit") ? (uint32)NK_RtConstraintMutation_Aim_No_Limit : 0u;
					bits |= std::strstr(e, "aim_no_up") ? (uint32)NK_RtConstraintMutation_Aim_No_Up : 0u;
					bits |= std::strstr(e, "copy_world_naive") ? (uint32)NK_RtConstraintMutation_Copy_World_Naive : 0u;
					bits |= std::strstr(e, "spline_chord") ? (uint32)NK_RtConstraintMutation_Spline_Chord : 0u;
					bits |= std::strstr(e, "chain_no_check") ? (uint32)NK_RtConstraintMutation_Chain_No_Check : 0u;
					bits |= std::strstr(e, "soft_reach_off") ? (uint32)NK_RtConstraintMutation_Soft_Reach_Off : 0u;
					bits |= std::strstr(e, "pole_flat") ? (uint32)NK_RtConstraintMutation_Pole_Flat : 0u;
					bits |= std::strstr(e, "bend_free") ? (uint32)NK_RtConstraintMutation_Bend_Free : 0u;
					bits |= std::strstr(e, "limit_off") ? (uint32)NK_RtConstraintMutation_Limit_Off : 0u;
					bits |= std::strstr(e, "weight_full") ? (uint32)NK_RtConstraintMutation_Weight_Full : 0u;
				}
				NkRtConstraintSetMutations(bits);
			}

			~NkMutations() {
				NkRtConstraintSetMutations(0u);
			}
	};

	float32 AngleDeg(const NkVec3f &a, const NkVec3f &b) {
		// atan2 et non acos : pres de 0, acos en float perd 0,02 degre (l'instrument mentait).
		return std::atan2(Length(Cross(a, b)), Dot(a, b)) / kDeg;
	}

	float32 GapMat(const NkMat4f &a, const NkMat4f &b) {
		float32 m = 0.f;
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 4; ++j)
				m = std::fmax(m, std::fabs(a[i][j] - b[i][j]));
		return m;
	}

	/// Un generateur reproductible (le banc ne depend pas de l'horloge).
	struct NkLcg {
			uint32 s = 12345u;

			float32 U() { // [0, 1)
				s = s * 1664525u + 1013904223u;
				return (float32)(s >> 8) / 16777216.f;
			}

			float32 S() { // [-1, 1)
				return 2.f * U() - 1.f;
			}
	};

	/// UN TENTACULE de neuf joints (0..8) aux reperes QUELCONQUES, plus une ventouse
	/// (9) au bout : la chaine est courbe au repos, ses os font 15 cm.
	struct NkTentacle {
			NkRtRig rig;
			NkVector<NkMat4f> local, world;
			static constexpr uint32 kN = 10u;

			bool Climb(float32 curvature = 1.f) {
				int32 parents[kN];
				const char *names[kN] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7", "t8", "ventouse"};
				for (uint32 j = 0; j < kN; ++j) {
					parents[j] = (int32)j - 1;
				}
				if (!rig.Build(parents, kN, names)) {
					return false;
				}
				local.Resize(kN);
				world.Resize(kN);
				for (uint32 j = 0; j < kN; ++j) {
					const float32 a = 0.9f + 1.7f * (float32)j;
					const NkVec3f axis =
						Normalize(V3(std::sin(a), std::cos(0.7f * a), std::sin(1.9f * a + 0.3f)), V3(1.f, 0.f, 0.f));
					const NkRtQuat q = QFromAxisAngle(axis, curvature * (0.25f + 0.05f * (float32)(j % 3u)));
					const NkVec3f o = j == 0 ? V3(0.f, 1.f, 0.f) : V3(0.f, j == kN - 1 ? 0.05f : 0.15f, 0.f);
					local[j] = MatFrom(q, V3(1.f, 1.f, 1.f), o);
				}
				rig.LocalToWorld(local.Data(), world.Data());
				return true;
			}
	};

	/// Les distances entre joints successifs d'une chaine.
	void Lengths(const NkVector<NkMat4f> &m, const uint32 *c, uint32 n, float32 *out) {
		for (uint32 k = 0; k + 1 < n; ++k) {
			out[k] = Distance(Origin(m[c[k]]), Origin(m[c[k + 1]]));
		}
	}

	/// L'humanoide d'essai aux reperes quelconques, au repos.
	struct NkHuman {
			NkRtTestHumanoid h;
			NkRtRig rig;
			NkVector<NkMat4f> local, world;

			bool Climb() {
				NkRtMakeTestHumanoid(h, true);
				if (!rig.Build(h.parents.Data(), (uint32)h.parents.Size(), h.names.Data())) {
					return false;
				}
				local.Resize(rig.Count());
				world.Resize(rig.Count());
				for (uint32 j = 0; j < rig.Count(); ++j) {
					local[j] = h.bindLocal[j];
				}
				rig.LocalToWorld(local.Data(), world.Data());
				return true;
			}
	};

} // namespace

// -----------------------------------------------------------------------------
// CT1 : L'IK D'UNE CHAINE DE NEUF JOINTS. Douze cibles a portee : le bout arrive
// (0,1 mm), la base ne bouge pas, aucun os ne s'allonge, la ventouse suit son os.
// Puis une chaine a os INTERMEDIAIRES (un joint sur deux) : memes criteres, et les
// os sautes restent rigides sur leur ancetre. Hors d'allonge : la chaine se tend
// droit vers la cible.                                   [mutation : chain_no_anchor]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT1_IK_on_a_chain_of_nine_joints) {
	NkMutations _m;
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 chain[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	const uint32 skipped[5] = {0, 2, 4, 6, 8};
	float32 worstTip = 0.f, worstBase = 0.f, worstLong = 0.f, worstSuctionCup = 0.f, worstRigid = 0.f;
	uint32 passesMax = 0;
	NkLcg g;
	for (int32 candidate = 0; candidate < 24; ++candidate) {
		const bool inBetweens = candidate >= 12;
		const uint32 *c = inBetweens ? skipped : chain;
		const uint32 n = inBetweens ? 5u : 9u;
		NkVector<NkMat4f> m = t.world;
		float32 before[9], after[9];
		Lengths(m, c, n, before);
		const NkVec3f base = Origin(m[0]);
		const NkVec3f dir = Normalize(V3(g.S(), g.S(), g.S()), V3(1.f, 0.f, 0.f));
		const NkVec3f target = Madd(base, dir, 0.25f + 0.55f * g.U()); // la chaine fait 1,20 m
		NkRtChainIKSettings s;
		const NkRtChainIKResult r = NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, n, target, s);
		Lengths(m, c, n, after);
		worstTip = std::fmax(worstTip, Distance(Origin(m[c[n - 1]]), target));
		worstBase = std::fmax(worstBase, Distance(Origin(m[0]), base));
		for (uint32 k = 0; k + 1 < n; ++k) {
			worstLong = std::fmax(worstLong, std::fabs(after[k] - before[k]));
		}
		worstSuctionCup = std::fmax(worstSuctionCup, GapMat(m[9], m[8] * t.local[9]));
		if (inBetweens) {
			for (uint32 j = 1; j < 9; j += 2) {
				worstRigid = std::fmax(worstRigid, GapMat(m[j], m[j - 1] * t.local[j]));
			}
		}
		passesMax = passesMax > r.iterations ? passesMax : r.iterations;
	}
	std::printf("  [CT1] 24 cibles (12 sur 9 joints, 12 sur 5 joints a os intermediaires) : bout a %.3f mm, base a "
				"%.6f mm, os allonges de "
				"%.6f mm au pire, ventouse a %.2e, os sautes a %.2e de leur ancetre ; %u passes au plus\n",
				(double)(worstTip * 1000.f), (double)(worstBase * 1000.f), (double)(worstLong * 1000.f),
				(double)worstSuctionCup, (double)worstRigid, passesMax);
	ASSERT_TRUE_MSG(worstTip < 1e-4f, "le bout de la chaine atteint la cible (0,1 mm)");
	ASSERT_TRUE_MSG(worstBase < 1e-6f, "la base ne bouge pas");
	ASSERT_TRUE_MSG(worstLong < 1e-5f, "aucun os ne s'allonge");
	ASSERT_TRUE_MSG(worstSuctionCup < 1e-5f && worstRigid < 1e-5f, "les os hors de la chaine suivent leur parent");

	// Hors d'allonge : tendue droit vers la cible.
	NkVector<NkMat4f> m = t.world;
	const NkVec3f base = Origin(m[0]);
	const NkVec3f target = Add(base, V3(2.f, 0.5f, -1.f));
	const NkRtChainIKResult r =
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), chain, 9u, target, NkRtChainIKSettings());
	float32 worstStraight = 0.f;
	for (uint32 k = 1; k < 9; ++k) {
		worstStraight = std::fmax(worstStraight, AngleDeg(Sub(Origin(m[k]), base), Sub(target, base)));
	}
	const float32 expected = Length(Sub(target, base)) - 1.2f;
	std::printf(
		"  [CT1] hors d'allonge : joints a %.4f deg de la droite base-cible ; il manque %.4f m (attendu %.4f)\n",
		(double)worstStraight, (double)r.distance, (double)expected);
	ASSERT_TRUE_MSG(worstStraight < 0.01f && std::fabs(r.distance - expected) < 1e-4f && !r.reached,
					"hors d'allonge, la chaine se tend vers la cible");
}

// -----------------------------------------------------------------------------
// CT2 : LE POLE. La chaine a cinq joints part pliee d'un cote ; le pole est mis de
// l'AUTRE cote : chaque joint interieur finit du cote du pole, vu de la droite de
// ses deux voisins (l'angle entre le joint et le pole autour de cette droite est
// nul) ; le bout atteint toujours la cible.                 [mutation : chain_pole_off]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT2_The_pole_picks_the_bend_side) {
	NkMutations _m;
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 c[5] = {0, 2, 4, 6, 8};
	float32 worstSide = 0.f, worstTip = 0.f;
	for (int32 candidate = 0; candidate < 2; ++candidate) {
		NkVector<NkMat4f> m = t.world;
		const NkVec3f base = Origin(m[0]), tip = Origin(m[8]);
		// La cible : aux deux tiers de la droite base-bout (la chaine doit plier).
		const NkVec3f axis = Normalize(Sub(tip, base), V3(0.f, 1.f, 0.f));
		const NkVec3f target = Madd(base, axis, 0.66f * Distance(base, tip));
		// Le cote ou la chaine plie au depart, et le pole a l'oppose (puis du meme cote).
		NkVec3f middle = Sub(Origin(m[4]), base);
		middle = Normalize(Sub(middle, Scale(axis, Dot(middle, axis))), AnyPerpendicular(axis));
		const NkVec3f pole = Madd(Lerp(base, target, 0.5f), middle, candidate == 0 ? -1.f : 1.f);
		NkRtChainIKSettings s;
		s.usePole = true;
		s.pole = pole;
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, 5u, target, s);
		worstTip = std::fmax(worstTip, Distance(Origin(m[8]), target));
		// Autour de la droite base-cible : l'angle entre chaque joint interieur et le pole.
		const NkVec3f d = Normalize(Sub(target, base), V3(0.f, 1.f, 0.f));
		NkVec3f vp = Sub(pole, base);
		vp = Sub(vp, Scale(d, Dot(vp, d)));
		for (uint32 k = 1; k + 1 < 5u; ++k) {
			NkVec3f vj = Sub(Origin(m[c[k]]), base);
			vj = Sub(vj, Scale(d, Dot(vj, d)));
			worstSide = std::fmax(worstSide, AngleDeg(vj, vp));
		}
	}
	std::printf("  [CT2] pole a l'oppose du pli de depart, puis du meme cote : joints interieurs a %.4f deg du "
				"demi-plan du pole au pire "
				"(autour de la droite base-cible) ; bout a %.3f mm\n",
				(double)worstSide, (double)(worstTip * 1000.f));
	ASSERT_TRUE_MSG(worstSide < 1.f, "chaque joint interieur plie du cote du pole, dans le plan qui le contient");
	ASSERT_TRUE_MSG(worstTip < 1e-4f, "avec le pole, le bout atteint toujours la cible");
}

// -----------------------------------------------------------------------------
// CT3 : LE DOSAGE DE LA CHAINE EST UN VRAI POIDS. Au poids 0 : la pose donnee, au
// bit pres. Au poids 0,5 : chaque rotation locale de la chaine a fait la MOITIE de
// l'angle qu'elle fait au poids 1, autour du meme axe (le point milieu : c'est lui
// qui distingue un poids d'un tout-ou-rien, note du 26/09).    [mutation : weight_full]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT3_The_chain_weight_is_a_true_weight) {
	NkMutations _m;
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 c[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	const NkVec3f target = Add(Origin(t.world[0]), V3(0.45f, 0.35f, 0.3f));
	NkRtChainIKSettings s;
	NkVector<NkMat4f> zero = t.world, half = t.world, full = t.world;
	s.weight = 0.f;
	NkRtSolveChainIK(t.rig, t.local.Data(), zero.Data(), c, 9u, target, s);
	const bool intact = std::memcmp(zero.Data(), t.world.Data(), sizeof(NkMat4f) * t.world.Size()) == 0;
	s.weight = 1.f;
	NkRtSolveChainIK(t.rig, t.local.Data(), full.Data(), c, 9u, target, s);
	s.weight = 0.5f;
	NkRtSolveChainIK(t.rig, t.local.Data(), half.Data(), c, 9u, target, s);
	NkVector<NkMat4f> lp, ld;
	lp.Resize(t.rig.Count());
	ld.Resize(t.rig.Count());
	t.rig.WorldToLocal(full.Data(), lp.Data());
	t.rig.WorldToLocal(half.Data(), ld.Data());
	float32 worst = 0.f, angleMax = 0.f;
	for (uint32 k = 0; k < 9; ++k) {
		const NkRtQuat q0 = QFromMat(t.local[k]);
		const NkVec3f vFull = QToRotVec(QMul(QConj(q0), QFromMat(lp[k])));
		const NkVec3f vHalf = QToRotVec(QMul(QConj(q0), QFromMat(ld[k])));
		// La moitie du vecteur rotation : meme axe, moitie de l'angle.
		worst = std::fmax(worst, Length(Sub(vHalf, Scale(vFull, 0.5f))) / kDeg);
		angleMax = std::fmax(angleMax, Length(vFull) / kDeg);
	}
	std::printf("  [CT3] poids 0 : pose intacte au bit pres = %d ; poids 0,5 : chaque os a %.4f deg de la moitie de sa "
				"rotation au poids 1 "
				"(la plus grande y fait %.2f deg)\n",
				intact ? 1 : 0, (double)worst, (double)angleMax);
	ASSERT_TRUE_MSG(intact, "au poids 0, la pose donnee au bit pres");
	ASSERT_TRUE_MSG(angleMax > 5.f, "le cas mesure fait vraiment tourner la chaine");
	ASSERT_TRUE_MSG(worst < 0.01f, "au poids 0,5, chaque os fait la moitie de son angle");
}

// -----------------------------------------------------------------------------
// CT4 : LA VISEE, SANS ROULIS. La tete de l'humanoide aux reperes quelconques vise
// quinze cibles devant elle (lacet de -60 a 60, tangage de -35 a 35 degres) : son
// axe d'avant les atteint (0,01 deg), son haut reste dans le plan vertical de la
// visee (aucun roulis) et du cote du ciel, la queue de cheval suit.
//                                                          [mutation : aim_no_up]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT4_Aim_without_roll) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 head = (uint32)hu.h.head;
	const NkRtQuat q0 = QFromMat(hu.world[head]);
	NkRtAimSettings s;
	s.aimAxis = QRotate(QConj(q0), V3(0.f, 0.f, 1.f)); // l'avant du personnage, dit dans le repere de la tete
	s.upAxis = QRotate(QConj(q0), V3(0.f, 1.f, 0.f));
	float32 worstAim = 0.f, worstRoll = 0.f, worstTail = 0.f, minTop = 1.f;
	for (int32 i = 0; i < 15; ++i) {
		const float32 yaw = (-60.f + 120.f * (float32)(i % 5) / 4.f) * kDeg;
		const float32 pitch = (-35.f + 35.f * (float32)(i / 5)) * kDeg;
		const NkVec3f dir = V3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
		NkVector<NkMat4f> m = hu.world;
		const NkVec3f target = Madd(Origin(m[head]), dir, 2.f);
		const float32 remaining = NkRtAimBone(hu.rig, hu.local.Data(), m.Data(), head, target, s);
		const NkRtQuat q = QFromMat(m[head]);
		const NkVec3f before = QRotate(q, s.aimAxis), top = QRotate(q, s.upAxis);
		worstAim = std::fmax(worstAim, std::fmax(AngleDeg(before, dir), remaining / kDeg));
		const NkVec3f side = Normalize(Cross(before, V3(0.f, 1.f, 0.f)), V3(1.f, 0.f, 0.f));
		worstRoll = std::fmax(worstRoll, std::fabs(std::asin(Clamp(Dot(top, side), -1.f, 1.f))) / kDeg);
		minTop = std::fmin(minTop, top.y);
		worstTail = std::fmax(worstTail, GapMat(m[(uint32)hu.h.tail0], m[head] * hu.local[(uint32)hu.h.tail0]));
	}
	std::printf("  [CT4] 15 cibles : visee a %.4f deg, roulis %.4f deg au pire, haut de la tete a y >= %.3f, queue de "
				"cheval a %.2e de la tete\n",
				(double)worstAim, (double)worstRoll, (double)minTop, (double)worstTail);
	ASSERT_TRUE_MSG(worstAim < 0.01f, "l'axe d'avant atteint chaque cible");
	ASSERT_TRUE_MSG(worstRoll < 0.01f && minTop > 0.f,
					"le haut de la tete reste dans le plan vertical de la visee, du cote du ciel");
	ASSERT_TRUE_MSG(worstTail < 1e-5f, "le sous-arbre de l'os suit");
}

// -----------------------------------------------------------------------------
// CT5 : LE CONE ET LE DOSAGE DE LA VISEE. Un cone de 30 degres : une cible a 20
// degres est atteinte ; une cible a 100 degres arrete l'axe a 30 degres EXACTEMENT,
// dans le plan (visee de depart, cible), et la fonction rend les 70 qui manquent.
// Au poids 0,5 (sans cone), la tete fait la moitie de la rotation du poids 1.
//                                       [mutations : aim_no_limit ; weight_full]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT5_The_cone_and_weight_of_the_aim) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 head = (uint32)hu.h.head;
	const NkRtQuat q0 = QFromMat(hu.world[head]);
	NkRtAimSettings s;
	s.aimAxis = QRotate(QConj(q0), V3(0.f, 0.f, 1.f));
	s.upAxis = QRotate(QConj(q0), V3(0.f, 1.f, 0.f));
	s.maxAngle = 30.f * kDeg;
	const NkVec3f a0 = V3(0.f, 0.f, 1.f);
	// Dans le cone.
	NkVector<NkMat4f> m = hu.world;
	const NkVec3f d20 = V3(std::sin(20.f * kDeg), 0.f, std::cos(20.f * kDeg));
	const float32 r20 = NkRtAimBone(hu.rig, hu.local.Data(), m.Data(), head, Madd(Origin(m[head]), d20, 2.f), s);
	// Hors du cone : 100 degres a gauche et un peu plus haut.
	m = hu.world;
	const NkVec3f d100 = Normalize(V3(std::sin(100.f * kDeg), 0.2f, std::cos(100.f * kDeg)), V3(1.f, 0.f, 0.f));
	const float32 r100 = NkRtAimBone(hu.rig, hu.local.Data(), m.Data(), head, Madd(Origin(m[head]), d100, 2.f), s);
	const NkVec3f before = QRotate(QFromMat(m[head]), s.aimAxis);
	const float32 opening = AngleDeg(a0, before);
	const float32 offPlane = std::fabs(Dot(before, Normalize(Cross(a0, d100), V3(0.f, 1.f, 0.f))));
	const float32 expectedRemainder = AngleDeg(a0, d100) - 30.f;
	std::printf("  [CT5] cone de 30 deg : cible a 20 deg atteinte a %.4f deg ; cible a %.2f deg : axe a %.4f deg du "
				"depart, hors du plan %.2e, "
				"reste %.4f deg (attendu %.4f)\n",
				(double)(r20 / kDeg), (double)AngleDeg(a0, d100), (double)opening, (double)offPlane,
				(double)(r100 / kDeg), (double)expectedRemainder);
	ASSERT_TRUE_MSG(r20 / kDeg < 0.01f, "une cible dans le cone est atteinte");
	ASSERT_TRUE_MSG(std::fabs(opening - 30.f) < 0.01f && offPlane < 1e-4f,
					"hors du cone, l'axe s'arrete au bord, vers la cible");
	ASSERT_TRUE_MSG(std::fabs(r100 / kDeg - expectedRemainder) < 0.01f, "la fonction rend l'angle qui manque");

	// Le dosage.
	s.maxAngle = 3.14159265f;
	const NkVec3f d =
		Normalize(V3(std::sin(50.f * kDeg), std::sin(15.f * kDeg), std::cos(50.f * kDeg)), V3(0.f, 0.f, 1.f));
	NkVector<NkMat4f> full = hu.world, half = hu.world;
	s.weight = 1.f;
	NkRtAimBone(hu.rig, hu.local.Data(), full.Data(), head, Madd(Origin(full[head]), d, 2.f), s);
	s.weight = 0.5f;
	NkRtAimBone(hu.rig, hu.local.Data(), half.Data(), head, Madd(Origin(half[head]), d, 2.f), s);
	const NkVec3f vFull = QToRotVec(QMul(QConj(q0), QFromMat(full[head])));
	const NkVec3f vHalf = QToRotVec(QMul(QConj(q0), QFromMat(half[head])));
	const float32 gap = Length(Sub(vHalf, Scale(vFull, 0.5f))) / kDeg;
	std::printf("  [CT5] poids 0,5 : la tete a %.4f deg de la moitie de sa rotation au poids 1 (%.2f deg)\n",
				(double)gap, (double)(Length(vFull) / kDeg));
	ASSERT_TRUE_MSG(gap < 0.01f, "au poids 0,5, la tete fait la moitie de la rotation");
}

// -----------------------------------------------------------------------------
// CT6 : LES LIMITES D'ANGLE. Un balancement admis en ellipse (40 x 20 degres) et
// une torsion de -30 a 50 degres, autour d'une reference quelconque. 400 rotations
// tirees au hasard (jusqu'a 150 degres) : apres la borne, toutes sont dans
// l'ellipse et dans la torsion ; celles qui y etaient sont rendues au bit pres ; un
// balancement borne garde sa direction. Puis sur un os de la pose monde (l'avant-
// bras) : borne, et la main suit.                             [mutation : limit_off]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT6_Angle_limits) {
	NkMutations _m;
	NkRtSwingTwistLimit lim;
	lim.twistAxis = Normalize(V3(0.2f, 1.f, 0.1f), V3(0.f, 1.f, 0.f));
	lim.swingAxis = V3(0.f, 0.f, 1.f);
	lim.swing1 = 40.f * kDeg;
	lim.swing2 = 20.f * kDeg;
	lim.twistMin = -30.f * kDeg;
	lim.twistMax = 50.f * kDeg;
	const NkRtQuat ref = QFromAxisAngle(Normalize(V3(0.4f, -0.3f, 0.8f), V3(1.f, 0.f, 0.f)), 1.1f);
	NkLcg g;
	uint32 inside = 0, clamped = 0, wrongBit = 0;
	float32 worstEllipse = 0.f, worstTwist = 0.f, worstDirection = 0.f;
	for (int32 i = 0; i < 400; ++i) {
		const NkVec3f v = Scale(Normalize(V3(g.S(), g.S(), g.S()), V3(1.f, 0.f, 0.f)), 150.f * kDeg * g.U());
		const NkRtQuat before = QMul(ref, QFromRotVec(v));
		float32 s1a, s2a, ta;
		NkRtMeasureSwingTwist(before, ref, lim, s1a, s2a, ta);
		NkRtQuat q = before;
		const bool bound = NkRtLimitSwingTwist(q, ref, lim);
		float32 s1, s2, tw;
		NkRtMeasureSwingTwist(q, ref, lim, s1, s2, tw);
		const float32 e = (s1 / lim.swing1) * (s1 / lim.swing1) + (s2 / lim.swing2) * (s2 / lim.swing2);
		worstEllipse = std::fmax(worstEllipse, e);
		worstTwist = std::fmax(worstTwist, std::fmax(lim.twistMin - tw, tw - lim.twistMax) / kDeg);
		if (!bound) {
			++inside;
			wrongBit += std::memcmp(&q, &before, sizeof(NkRtQuat)) != 0 ? 1u : 0u;
		} else {
			++clamped;
			if (s1a * s1a + s2a * s2a > (2.f * kDeg) * (2.f * kDeg)) {
				const float32 da = std::atan2(s2a, s1a), dp = std::atan2(s2, s1);
				float32 dd = std::fabs(da - dp);
				dd = std::fmin(dd, 2.f * 3.14159265f - dd);
				worstDirection = std::fmax(worstDirection, dd / kDeg);
			}
		}
	}
	std::printf("  [CT6] 400 rotations : %u admises (%u changees), %u bornees ; ellipse a %.6f au pire (1 = le bord), "
				"torsion a %.4f deg au-dela "
				"au pire, direction du balancement a %.4f deg\n",
				inside, wrongBit, clamped, (double)worstEllipse, (double)worstTwist, (double)worstDirection);
	ASSERT_TRUE_MSG(inside > 20u && clamped > 20u, "le tirage exerce les deux cas");
	ASSERT_TRUE_MSG(worstEllipse < 1.001f, "le balancement reste dans l'ellipse");
	ASSERT_TRUE_MSG(worstTwist < 0.01f, "la torsion reste dans ses bornes");
	ASSERT_TRUE_MSG(wrongBit == 0u, "une rotation admise est rendue au bit pres");
	ASSERT_TRUE_MSG(worstDirection < 0.05f, "un balancement borne garde sa direction");

	// Sur un os de la pose monde : l'avant-bras gauche plie de 120 degres.
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 forearm = (uint32)hu.h.foreArmL, hand = (uint32)hu.h.handL;
	const NkRtQuat refLocal = QFromMat(hu.local[forearm]);
	NkVector<NkMat4f> local = hu.local, m;
	m.Resize(hu.rig.Count());
	NkRtSwingTwistLimit elbow;
	elbow.twistAxis = Normalize(Origin(hu.local[hand]), V3(0.f, 1.f, 0.f)); // l'axe de l'avant-bras, dans son repere
	elbow.swingAxis = Normalize(Cross(elbow.twistAxis, V3(1.f, 0.f, 0.f)), V3(0.f, 0.f, 1.f));
	local[forearm] = MatFrom(QMul(refLocal, QFromAxisAngle(elbow.swingAxis, 120.f * kDeg)), V3(1.f, 1.f, 1.f),
							 Origin(local[forearm]));
	hu.rig.LocalToWorld(local.Data(), m.Data());
	elbow.swing1 = 60.f * kDeg;
	elbow.swing2 = 60.f * kDeg;
	const bool bound = NkRtLimitBone(hu.rig, local.Data(), m.Data(), forearm, refLocal, elbow);
	NkVector<NkMat4f> l2;
	l2.Resize(hu.rig.Count());
	hu.rig.WorldToLocal(m.Data(), l2.Data());
	float32 s1, s2, tw;
	NkRtMeasureSwingTwist(QFromMat(l2[forearm]), refLocal, elbow, s1, s2, tw);
	const float32 bal = std::sqrt(s1 * s1 + s2 * s2) / kDeg;
	const float32 follows = GapMat(m[hand], m[forearm] * local[hand]);
	std::printf("  [CT6] avant-bras plie de 120 deg, borne a 60 : balancement %.4f deg, la main a %.2e de son os\n",
				(double)bal, (double)follows);
	ASSERT_TRUE_MSG(bound && std::fabs(bal - 60.f) < 0.01f, "l'os de la pose est ramene au bord de sa limite");
	ASSERT_TRUE_MSG(follows < 1e-5f, "la main suit l'avant-bras borne");
}

// -----------------------------------------------------------------------------
// CT7 : LA COPIE DE ROTATION. La tete (cible) copie l'avant-bras gauche (source),
// sur l'humanoide aux reperes quelconques. L'avant-bras tourne de 50 degres autour
// d'un axe quelconque de son repere : (a) la tete tourne de la MEME rotation du
// monde, autour de son pivot, et la queue de cheval suit ; (b) au facteur 0,5, de
// la moitie ; (c) le thorax (parent de la source) tourne de 40 degres, la source
// restant a sa reference : la tete ne bouge pas (l'oeil ne bouge pas quand la tete
// tourne : la paupiere non plus) ; (d) torsion seule : la tete ne prend que les 25
// degres de torsion, autour de l'axe de la source ; (e) en repere local : local
// de la tete = local donne * ecart.     [mutations : copy_world_naive ; weight_full]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT7_Copy_rotation) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 src = (uint32)hu.h.foreArmL, head = (uint32)hu.h.head, tail = (uint32)hu.h.tail0;
	const NkRtQuat ref = QFromMat(hu.local[src]);
	const NkVec3f axis = Normalize(V3(0.6f, -0.3f, 0.75f), V3(1.f, 0.f, 0.f));
	const NkRtQuat D = QFromAxisAngle(axis, 50.f * kDeg);
	NkVector<NkMat4f> local = hu.local, before;
	before.Resize(hu.rig.Count());
	local[src] = MatFrom(QMul(ref, D), V3(1.f, 1.f, 1.f), Origin(local[src]));
	hu.rig.LocalToWorld(local.Data(), before.Data());
	const NkRtQuat refWorld = QMul(QFromMat(before[(uint32)hu.rig.Parent(src)]), ref);
	const NkRtQuat Dw = QMul(QMul(refWorld, D), QConj(refWorld));
	const NkRtQuat headBefore = QFromMat(before[head]);
	NkRtCopyRotationSettings s;
	// (a) et (b)
	float32 gapFull = 0.f, gapHalf = 0.f, pivot = 0.f, follows = 0.f;
	{
		NkVector<NkMat4f> m = before;
		NkRtCopyRotation(hu.rig, local.Data(), m.Data(), src, ref, head, s);
		const NkVec3f done = QToRotVec(QMul(QFromMat(m[head]), QConj(headBefore)));
		gapFull = Length(Sub(done, QToRotVec(Dw))) / kDeg;
		pivot = Distance(Origin(m[head]), Origin(before[head]));
		follows = GapMat(m[tail], m[head] * local[tail]);
		m = before;
		s.factor = 0.5f;
		NkRtCopyRotation(hu.rig, local.Data(), m.Data(), src, ref, head, s);
		const NkVec3f half = QToRotVec(QMul(QFromMat(m[head]), QConj(headBefore)));
		gapHalf = Length(Sub(half, Scale(QToRotVec(Dw), 0.5f))) / kDeg;
		s.factor = 1.f;
	}
	// (c) le parent de la source tourne, la source a sa reference.
	float32 moveParent = 0.f;
	{
		NkVector<NkMat4f> l = hu.local, m;
		m.Resize(hu.rig.Count());
		const uint32 thorax = (uint32)hu.h.chest;
		l[thorax] = MatFrom(QMul(QFromMat(l[thorax]), QFromAxisAngle(V3(0.f, 1.f, 0.f), 40.f * kDeg)),
							V3(1.f, 1.f, 1.f), Origin(l[thorax]));
		hu.rig.LocalToWorld(l.Data(), m.Data());
		const NkMat4f t0 = m[head];
		NkRtCopyRotation(hu.rig, l.Data(), m.Data(), src, ref, head, s);
		moveParent = GapMat(m[head], t0);
	}
	// (d) torsion seule : 30 degres de balancement puis 25 de torsion autour de l'axe de l'os.
	float32 gapTwist = 0.f;
	{
		const NkVec3f boneAxis = Normalize(Origin(hu.local[(uint32)hu.h.handL]), V3(0.f, 1.f, 0.f));
		const NkRtQuat sw =
			QFromAxisAngle(Normalize(Cross(boneAxis, V3(0.f, 0.f, 1.f)), V3(1.f, 0.f, 0.f)), 30.f * kDeg);
		const NkRtQuat tw = QFromAxisAngle(boneAxis, 25.f * kDeg);
		NkVector<NkMat4f> l = hu.local, m;
		m.Resize(hu.rig.Count());
		l[src] = MatFrom(QMul(ref, QMul(sw, tw)), V3(1.f, 1.f, 1.f), Origin(l[src]));
		hu.rig.LocalToWorld(l.Data(), m.Data());
		const NkRtQuat t0 = QFromMat(m[head]);
		NkRtCopyRotationSettings st;
		st.twistOnly = true;
		st.twistAxis = boneAxis;
		NkRtCopyRotation(hu.rig, l.Data(), m.Data(), src, ref, head, st);
		const NkRtQuat rm = QMul(QFromMat(m[(uint32)hu.rig.Parent(src)]), ref);
		const NkVec3f expected = Scale(QRotate(rm, boneAxis), 25.f * kDeg);
		gapTwist = Length(Sub(QToRotVec(QMul(QFromMat(m[head]), QConj(t0))), expected)) / kDeg;
	}
	// (e) en repere local.
	float32 gapLocal = 0.f;
	{
		NkVector<NkMat4f> m = before, l2;
		l2.Resize(hu.rig.Count());
		NkRtCopyRotationSettings sl;
		sl.space = NkRtCopySpace::NK_RtCopySpace_Local;
		NkRtCopyRotation(hu.rig, local.Data(), m.Data(), src, ref, head, sl);
		hu.rig.WorldToLocal(m.Data(), l2.Data());
		gapLocal = Length(QToRotVec(QMul(QConj(QMul(QFromMat(local[head]), D)), QFromMat(l2[head])))) / kDeg;
	}
	std::printf("  [CT7] (a) meme rotation du monde a %.4f deg, pivot a %.2e m, queue de cheval a %.2e ; (b) facteur "
				"0,5 a %.4f deg de la moitie ; "
				"(c) le thorax tourne de 40 deg : la tete bouge de %.2e ; (d) torsion seule a %.4f deg ; (e) repere "
				"local a %.4f deg\n",
				(double)gapFull, (double)pivot, (double)follows, (double)gapHalf, (double)moveParent, (double)gapTwist,
				(double)gapLocal);
	ASSERT_TRUE_MSG(gapFull < 0.01f && pivot < 1e-6f && follows < 1e-5f,
					"la cible prend la rotation du monde de la source, autour de son pivot");
	ASSERT_TRUE_MSG(gapHalf < 0.01f, "au facteur 0,5, la moitie de la rotation");
	ASSERT_TRUE_MSG(moveParent < 1e-5f, "la rotation du parent de la source n'est pas copiee");
	ASSERT_TRUE_MSG(gapTwist < 0.01f, "torsion seule : la cible ne prend que la torsion");
	ASSERT_TRUE_MSG(gapLocal < 0.01f, "en repere local : local donne * ecart");
}

namespace {
	/// La Catmull-Rom uniforme du banc, ecrite ICI (independante de celle du produit),
	/// bouts prolonges par reflexion, echantillonnee tres finement.
	void ReferenceCurve(const NkVec3f *q, uint32 m, NkVector<NkVec3f> &out) {
		out.Clear();
		for (uint32 i = 0; i + 1 < m; ++i) {
			const NkVec3f p1 = q[i], p2 = q[i + 1];
			const NkVec3f p0 = i > 0 ? q[i - 1] : Sub(Scale(p1, 2.f), p2);
			const NkVec3f p3 = i + 2 < m ? q[i + 2] : Sub(Scale(p2, 2.f), p1);
			for (uint32 j = 0; j <= 500; ++j) {
				const float32 t = (float32)j / 500.f;
				// La forme matricielle de Catmull-Rom (tension 1/2).
				NkVec3f r = Scale(p1, 2.f);
				r = Add(r, Scale(Sub(p2, p0), t));
				r = Add(r, Scale(Add(Sub(Scale(p0, 2.f), Scale(p1, 5.f)), Sub(Scale(p2, 4.f), p3)), t * t));
				r = Add(r, Scale(Add(Sub(Scale(p1, 3.f), p0), Sub(p3, Scale(p2, 3.f))), t * t * t));
				out.PushBack(Scale(r, 0.5f));
			}
		}
	}

	/// La distance d'un point a une ligne brisee.
	float32 DistanceToLine(const NkVec3f &x, const NkVector<NkVec3f> &l) {
		float32 d = 1e9f;
		for (usize i = 0; i + 1 < l.Size(); ++i) {
			const NkVec3f ab = Sub(l[i + 1], l[i]);
			const float32 aa = Dot(ab, ab);
			const float32 t = aa > 0.f ? Clamp(Dot(Sub(x, l[i]), ab) / aa, 0.f, 1.f) : 0.f;
			d = std::fmin(d, Distance(x, Madd(l[i], ab, t)));
		}
		return d;
	}
} // namespace

// -----------------------------------------------------------------------------
// CT8 : LA CHAINE SUR UNE COURBE (la colonne, la queue, le serpent). Le tentacule de
// neuf joints (1,20 m) sur une courbe en S de cinq points, donnee a 0,4 m de la base
// (elle est ramenee sur la base) : chaque joint est SUR la courbe (mesuree par une
// Catmull-Rom ecrite dans le banc), la base ne bouge pas, aucun os ne s'allonge,
// rien ne depasse. Sur une courbe trop courte (0,5 m), la suite continue droit et
// la fonction le dit. Au poids 0 : la pose donnee au bit pres.   [mutation : spline_chord]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT8_The_chain_on_a_curve) {
	NkMutations _m;
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 c[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	const NkVec3f shift = V3(0.4f, 0.f, 0.f);
	const NkVec3f pts[5] = {Add(V3(0.f, 1.f, 0.f), shift), Add(V3(0.3f, 1.3f, 0.f), shift),
							Add(V3(0.f, 1.6f, 0.1f), shift), Add(V3(-0.3f, 1.9f, 0.f), shift),
							Add(V3(0.f, 2.3f, 0.f), shift)};
	NkVec3f onBase[5];
	for (int32 i = 0; i < 5; ++i) {
		onBase[i] = Sub(pts[i], shift);
	}
	NkVector<NkVec3f> reference;
	ReferenceCurve(onBase, 5u, reference);
	NkVector<NkMat4f> m = t.world;
	float32 before[9], after[9];
	Lengths(m, c, 9u, before);
	NkRtSplineIKSettings s;
	const float32 outside = NkRtSolveSplineIK(t.rig, t.local.Data(), m.Data(), c, 9u, pts, 5u, s);
	Lengths(m, c, 9u, after);
	float32 worstCurve = 0.f, worstLong = 0.f;
	for (uint32 k = 0; k < 9; ++k) {
		worstCurve = std::fmax(worstCurve, DistanceToLine(Origin(m[k]), reference));
	}
	for (uint32 k = 0; k < 8; ++k) {
		worstLong = std::fmax(worstLong, std::fabs(after[k] - before[k]));
	}
	const float32 base = Distance(Origin(m[0]), Origin(t.world[0]));
	std::printf("  [CT8] courbe en S : joints a %.4f mm de la courbe au pire, base a %.2e m, os allonges de %.2e mm, "
				"hors courbe %.4f m\n",
				(double)(worstCurve * 1000.f), (double)base, (double)(worstLong * 1000.f), (double)outside);
	ASSERT_TRUE_MSG(worstCurve < 5e-4f, "chaque joint est sur la courbe (0,5 mm)");
	ASSERT_TRUE_MSG(base < 1e-6f && worstLong < 1e-5f, "la base ne bouge pas, aucun os ne s'allonge");
	ASSERT_TRUE_MSG(outside == 0.f, "la courbe est assez longue : rien ne depasse");

	// Une courbe trop courte : droit dans la tangente de fin.
	NkVector<NkMat4f> m2 = t.world;
	const NkVec3f shortOnes[2] = {V3(0.f, 1.f, 0.f), V3(0.f, 1.5f, 0.f)};
	const float32 outside2 = NkRtSolveSplineIK(t.rig, t.local.Data(), m2.Data(), c, 9u, shortOnes, 2u, s);
	float32 worstStraight = 0.f;
	for (uint32 k = 1; k < 9; ++k) {
		const NkVec3f o = Origin(m2[k]);
		worstStraight = std::fmax(worstStraight, std::sqrt(o.x * o.x + o.z * o.z));
	}
	std::printf(
		"  [CT8] courbe de 0,5 m : %.4f m de chaine hors de la courbe (environ 0,75), joints a %.2e m de la droite\n",
		(double)outside2, (double)worstStraight);
	ASSERT_TRUE_MSG(outside2 > 0.6f && outside2 < 0.9f && worstStraight < 1e-5f,
					"une courbe trop courte : la suite continue droit, et c'est dit");

	// Au poids 0 : la pose donnee au bit pres.
	NkVector<NkMat4f> m3 = t.world;
	s.weight = 0.f;
	NkRtSolveSplineIK(t.rig, t.local.Data(), m3.Data(), c, 9u, pts, 5u, s);
	ASSERT_TRUE_MSG(std::memcmp(m3.Data(), t.world.Data(), sizeof(NkMat4f) * t.world.Size()) == 0,
					"au poids 0, la pose donnee au bit pres");
}

namespace {
	bool FinalPose(const NkVector<NkMat4f> &m) {
		for (usize j = 0; j < m.Size(); ++j)
			for (int a = 0; a < 4; ++a)
				for (int b = 0; b < 4; ++b)
					if (!std::isfinite(m[j][a][b]))
						return false;
		return true;
	}
} // namespace

// -----------------------------------------------------------------------------
// CT9 : LES CAS DEGENERES NE CASSENT RIEN (un jeu les rencontre : une cible posee sur
// l'epaule, un regard sur son propre oeil). Une chaine FAUSSE (deux freres, un
// joint repete, 33 joints) est REFUSEE et la pose rendue au bit pres. Cible sur la
// base, pole sur la droite base-cible, visee de son propre centre, cone nul,
// limites nulles, courbe de longueur nulle : aucune valeur non finie, aucun os
// allonge, un cone nul ne tourne pas l'axe.                  [mutation : chain_no_check]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT9_Degenerate_cases_break_nothing) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	// Les chaines fausses.
	const uint32 siblings[3] = {(uint32)hu.h.upperArmL, (uint32)hu.h.upperArmR, (uint32)hu.h.foreArmR};
	const uint32 repeated[3] = {(uint32)hu.h.upperArmL, (uint32)hu.h.upperArmL, (uint32)hu.h.foreArmL};
	uint32 longOne[33];
	for (uint32 k = 0; k < 33; ++k) {
		longOne[k] = k % 5u;
	}
	uint32 changed = 0;
	{
		NkVector<NkMat4f> m = hu.world;
		NkRtSolveChainIK(hu.rig, hu.local.Data(), m.Data(), siblings, 3u, V3(0.5f, 1.f, 0.5f), NkRtChainIKSettings());
		NkRtSolveChainIK(hu.rig, hu.local.Data(), m.Data(), repeated, 3u, V3(0.5f, 1.f, 0.5f), NkRtChainIKSettings());
		NkRtSolveChainIK(hu.rig, hu.local.Data(), m.Data(), longOne, 33u, V3(0.5f, 1.f, 0.5f), NkRtChainIKSettings());
		const NkVec3f pts[2] = {V3(0.f, 0.f, 0.f), V3(1.f, 0.f, 0.f)};
		NkRtSolveSplineIK(hu.rig, hu.local.Data(), m.Data(), siblings, 3u, pts, 2u, NkRtSplineIKSettings());
		changed = std::memcmp(m.Data(), hu.world.Data(), sizeof(NkMat4f) * m.Size()) != 0 ? 1u : 0u;
	}
	// Les cas limites, sur un tentacule.
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 c[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	bool finished = true;
	float32 worstLong = 0.f;
	float32 before[9], after[9];
	Lengths(t.world, c, 9u, before);
	auto Check = [&](const NkVector<NkMat4f> &m) {
		finished = finished && FinalPose(m);
		Lengths(m, c, 9u, after);
		for (uint32 k = 0; k < 8; ++k) {
			worstLong = std::fmax(worstLong, std::fabs(after[k] - before[k]));
		}
	};
	{
		NkVector<NkMat4f> m = t.world;
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, 9u, Origin(m[0]),
						 NkRtChainIKSettings()); // la cible sur la base
		Check(m);
		m = t.world;
		NkRtChainIKSettings s;
		s.usePole = true;
		s.pole = Lerp(Origin(m[0]), Origin(m[8]), 0.3f); // le pole sur la droite base-bout
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, 9u, Lerp(Origin(m[0]), Origin(m[8]), 0.8f), s);
		Check(m);
		m = t.world;
		const NkVec3f same[3] = {V3(1.f, 1.f, 1.f), V3(1.f, 1.f, 1.f),
								 V3(1.f, 1.f, 1.f)}; // une courbe de longueur nulle
		NkRtSolveSplineIK(t.rig, t.local.Data(), m.Data(), c, 9u, same, 3u, NkRtSplineIKSettings());
		Check(m);
	}
	// La visee de son propre centre, et un cone nul.
	float32 zeroCone = 0.f;
	{
		NkVector<NkMat4f> m = hu.world;
		const uint32 head = (uint32)hu.h.head;
		NkRtAimSettings s;
		NkRtAimBone(hu.rig, hu.local.Data(), m.Data(), head, Origin(m[head]), s);
		finished = finished && FinalPose(m);
		m = hu.world;
		s.maxAngle = 0.f;
		NkRtAimBone(hu.rig, hu.local.Data(), m.Data(), head, Add(Origin(m[head]), V3(1.f, 0.f, 0.f)), s);
		finished = finished && FinalPose(m);
		zeroCone = AngleDeg(TransformDir(m[head], s.aimAxis), TransformDir(hu.world[head], s.aimAxis));
	}
	// Des limites nulles : tout ecart est retire.
	float32 remainingLimit = 0.f;
	{
		NkRtSwingTwistLimit zeroLimit;
		zeroLimit.swing1 = zeroLimit.swing2 = 0.f;
		zeroLimit.twistMin = zeroLimit.twistMax = 0.f;
		const NkRtQuat ref = QFromAxisAngle(V3(0.f, 1.f, 0.f), 0.3f);
		NkRtQuat q = QMul(ref, QFromRotVec(V3(0.4f, -0.2f, 0.9f)));
		NkRtLimitSwingTwist(q, ref, zeroLimit);
		remainingLimit = Length(QToRotVec(QMul(QConj(ref), q))) / kDeg;
		finished = finished && std::isfinite(q.x) && std::isfinite(q.w);
	}
	std::printf("  [CT9] chaines fausses : pose changee = %u ; cas limites : tout fini = %d, os allonges de %.2e mm ; "
				"cone nul : axe tourne de %.4f deg ; "
				"limites nulles : il reste %.4f deg\n",
				changed, finished ? 1 : 0, (double)(worstLong * 1000.f), (double)zeroCone, (double)remainingLimit);
	ASSERT_TRUE_MSG(changed == 0u, "une chaine fausse est refusee, la pose rendue au bit pres");
	ASSERT_TRUE_MSG(finished, "aucune valeur non finie");
	ASSERT_TRUE_MSG(worstLong < 1e-5f, "aucun os ne s'allonge, meme dans les cas limites");
	ASSERT_TRUE_MSG(zeroCone < 0.01f, "un cone nul ne tourne pas l'axe");
	ASSERT_TRUE_MSG(remainingLimit < 0.01f, "des limites nulles retirent tout l'ecart");
}

// -----------------------------------------------------------------------------
// CT10 : L'ALLONGE DOUCE : LE GENOU NE CLAQUE PAS. La jambe gauche de l'humanoide
// (IK a charniere, allonge 1) suit une cible qui s'eloigne de la hanche de 0,85 L a
// 1,10 L par pas de 1 mm. Sans allonge douce, le dernier millimetre avant la jambe
// tendue deplie le genou de plusieurs degres (le temoin le voit : > 3 degres) ; avec
// une douceur de 5 cm, jamais plus de 1 degre par millimetre. La distance douce est
// continue et de pente 1 a L - s, et ne depasse jamais L.   [mutation : soft_reach_off]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT10_Soft_stretch_the_knee_does_not_snap) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 a = (uint32)hu.h.thighL, b = (uint32)hu.h.shinL, c = (uint32)hu.h.footL;
	const NkVec3f hip = Origin(hu.world[a]);
	const float32 L = Distance(hip, Origin(hu.world[b])) + Distance(Origin(hu.world[b]), Origin(hu.world[c]));
	const NkVec3f dir = Normalize(V3(0.f, -1.f, 0.15f), V3(0.f, -1.f, 0.f));
	const float32 softness = 0.05f;
	float32 worst[2] = {0.f, 0.f}; // 0 : sans allonge douce, 1 : avec
	for (int32 mode = 0; mode < 2; ++mode) {
		float32 before = -1.f;
		for (int32 i = 0; i <= 250; ++i) {
			const float32 d = 0.85f * L + 0.001f * (float32)i;
			NkVector<NkMat4f> m = hu.world;
			const NkVec3f target = NkRtSoftReachTarget(hip, Madd(hip, dir, d), L, mode == 0 ? 0.f : softness);
			NkRtSolveTwoBoneHinge(hu.rig, hu.local.Data(), m.Data(), a, b, c, target, V3(0.f, 0.f, 1.f), 1.f);
			const float32 bend = AngleDeg(Sub(Origin(m[b]), Origin(m[a])), Sub(Origin(m[c]), Origin(m[b])));
			if (before >= 0.f) {
				worst[mode] = std::fmax(worst[mode], std::fabs(bend - before));
			}
			before = bend;
		}
	}
	// La fonction elle-meme : continue, de pente 1 a L - s des deux cotes (derivees a
	// droite et a gauche ; une difference centree a cheval sur le raccord lirait la
	// moyenne des deux pentes, pas la continuite), sous L.
	const float32 ds = L - softness, e = 1e-4f;
	const float32 f0 = NkRtSoftReachDistance(ds, L, softness);
	const float32 slopeR = (NkRtSoftReachDistance(ds + e, L, softness) - f0) / e;
	const float32 slopeL = (f0 - NkRtSoftReachDistance(ds - e, L, softness)) / e;
	const float32 slope = std::fabs(slopeR - 1.f) > std::fabs(slopeL - 1.f) ? slopeR : slopeL;
	const float32 farthest = NkRtSoftReachDistance(2.f * L, L, softness);
	std::printf("  [CT10] jambe de %.3f m, cible de 0,85 L a 1,10 L par mm : le genou bouge au pire de %.3f deg/mm "
				"sans allonge douce, de %.3f "
				"deg/mm avec (douceur 5 cm) ; pente a L - s : %.4f ; a 2 L la distance douce vaut %.5f m (< L)\n",
				(double)L, (double)worst[0], (double)worst[1], (double)slope, (double)farthest);
	ASSERT_TRUE_MSG(worst[0] > 3.f, "sans allonge douce, le temoin voit le genou claquer");
	ASSERT_TRUE_MSG(worst[1] < 1.f, "avec l'allonge douce, jamais plus d'un degre par millimetre");
	// « Sous L » est vrai en reel ; en float, exp(-17) se perd et une cible a 2 L donne
	// L exactement (mesure) : le critere est « jamais au-dela ».
	ASSERT_TRUE_MSG(std::fabs(slope - 1.f) < 0.01f && farthest <= L,
					"la distance douce est continue, de pente 1 a L - s, et ne depasse jamais L");
}

// -----------------------------------------------------------------------------
// CT11 : LE PASSAGE FK -> IK SANS SAUT. Le bras gauche est pose en FK (bras leve,
// coude plie de 70 degres, main tournee). On bascule en IK : cible = la main, son
// orientation = celle de la main, pole = NkRtPoleFromPose. (a) Depuis la pose FK
// elle-meme (l'image du passage) : l'IK rend la pose, os par os. (b) Depuis le repos
// (bras presque tendu) : le coude et la main reviennent a leur place FK, la main a
// son orientation ; le roulis du bras, lui, vient du depart de l'IK : il est imprime,
// pas juge (c'est la limite dite).                             [mutation : pole_flat]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT11_FK_IK_switch_without_jump) {
	NkMutations _m;
	NkHuman hu;
	ASSERT_TRUE(hu.Climb());
	const uint32 a = (uint32)hu.h.upperArmL, b = (uint32)hu.h.foreArmL, c = (uint32)hu.h.handL;
	// La pose FK.
	NkVector<NkMat4f> lfk = hu.local, fk;
	fk.Resize(hu.rig.Count());
	const NkVec3f forwardAxis = Normalize(Origin(hu.local[c]), V3(0.f, 1.f, 0.f));
	lfk[a] =
		MatFrom(QMul(QFromMat(hu.local[a]), QFromAxisAngle(Normalize(V3(0.3f, 0.2f, 0.9f), V3(1.f, 0.f, 0.f)), 1.1f)),
				V3(1.f, 1.f, 1.f), Origin(hu.local[a]));
	lfk[b] = MatFrom(QMul(QFromMat(hu.local[b]), QFromAxisAngle(AnyPerpendicular(forwardAxis), 70.f * kDeg)),
					 V3(1.f, 1.f, 1.f), Origin(hu.local[b]));
	lfk[c] = MatFrom(QMul(QFromMat(hu.local[c]), QFromAxisAngle(V3(0.f, 1.f, 0.f), 0.6f)), V3(1.f, 1.f, 1.f),
					 Origin(hu.local[c]));
	hu.rig.LocalToWorld(lfk.Data(), fk.Data());
	// Le passage.
	const uint32 chain[3] = {a, b, c};
	NkRtChainIKSettings s;
	s.usePole = true;
	s.pole = NkRtPoleFromPose(fk.Data(), a, b, c, 0.3f, V3(0.f, 0.f, -1.f));
	s.useEndRotation = true;
	s.endRotation = QFromMat(fk[c]);
	const NkVec3f target = Origin(fk[c]);
	// (a) depuis la pose FK.
	NkVector<NkMat4f> m = fk;
	NkRtSolveChainIK(hu.rig, lfk.Data(), m.Data(), chain, 3u, target, s);
	float32 fromFk = 0.f;
	for (uint32 k = 0; k < 3; ++k) {
		fromFk = std::fmax(fromFk, GapMat(m[chain[k]], fk[chain[k]]));
	}
	// (b) depuis le repos.
	NkVector<NkMat4f> r = hu.world;
	NkRtSolveChainIK(hu.rig, hu.local.Data(), r.Data(), chain, 3u, target, s);
	const float32 elbow = Distance(Origin(r[b]), Origin(fk[b])), hand = Distance(Origin(r[c]), Origin(fk[c]));
	const float32 handOrientation = AngleDeg(TransformDir(r[c], V3(1.f, 0.f, 0.f)), TransformDir(fk[c], V3(1.f, 0.f, 0.f))) +
							   AngleDeg(TransformDir(r[c], V3(0.f, 1.f, 0.f)), TransformDir(fk[c], V3(0.f, 1.f, 0.f)));
	const float32 roll = Length(QToRotVec(QMul(QConj(QFromMat(fk[a])), QFromMat(r[a])))) / kDeg;
	std::printf("  [CT11] (a) depuis la pose FK : os a %.2e de la FK ; (b) depuis le repos : coude a %.4f mm, main a "
				"%.4f mm, orientation de la main "
				"a %.4f deg ; roulis du bras %.2f deg (non juge : il vient du depart)\n",
				(double)fromFk, (double)(elbow * 1000.f), (double)(hand * 1000.f), (double)handOrientation, (double)roll);
	ASSERT_TRUE_MSG(fromFk < 1e-4f, "a l'image du passage, l'IK rend la pose FK");
	ASSERT_TRUE_MSG(elbow < 1e-4f && hand < 1e-4f, "depuis le repos, le coude et la main reviennent a leur place FK");
	ASSERT_TRUE_MSG(handOrientation < 0.02f, "et la main a son orientation FK");
}

namespace {
	/// Le plus grand pli (degres) aux joints interieurs d'une chaine.
	float32 MaxBend(const NkVector<NkMat4f> &m, const uint32 *c, uint32 n) {
		float32 worst = 0.f;
		for (uint32 k = 1; k + 1 < n; ++k) {
			worst = std::fmax(
				worst, AngleDeg(Sub(Origin(m[c[k]]), Origin(m[c[k - 1]])), Sub(Origin(m[c[k + 1]]), Origin(m[c[k]]))));
		}
		return worst;
	}
} // namespace

// -----------------------------------------------------------------------------
// CT12 : LE PLI BORNE PENDANT LA RESOLUTION. Le tentacule (ses joints plient de 14 a
// 20 degres au repos), pli maximal 15 degres. (a) Une cible a 0,35 de sa longueur :
// il faudrait s'enrouler ; la chaine ne plie nulle part au-dela de 15 degres et dit
// qu'elle n'atteint pas. (b) Une cible a 0,9 de sa longueur, a 20 degres de sa
// direction : atteinte (0,1 mm), sans plier au-dela de 15.        [mutation : bend_free]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, CT12_The_bend_clamped_during_the_solve) {
	NkMutations _m;
	NkTentacle t;
	ASSERT_TRUE(t.Climb());
	const uint32 c[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
	const float32 bendRest = MaxBend(t.world, c, 9u);
	NkRtChainIKSettings s;
	s.maxBend = 15.f * kDeg;
	s.iterations = 64; // une chaine bornee converge plus lentement (mesure : 0,15 mm apres 24 passes)
	const NkVec3f base = Origin(t.world[0]);
	const NkVec3f chord = Normalize(Sub(Origin(t.world[8]), base), V3(0.f, 1.f, 0.f));
	// (a) trop pres : il faudrait s'enrouler.
	NkVector<NkMat4f> m = t.world;
	const NkRtChainIKResult ra =
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, 9u, Madd(base, chord, 0.35f * 1.2f), s);
	const float32 bendA = MaxBend(m, c, 9u);
	// (b) loin, a 20 degres de la corde.
	m = t.world;
	const NkVec3f dirB = QRotate(QFromAxisAngle(AnyPerpendicular(chord), 20.f * kDeg), chord);
	const NkRtChainIKResult rb =
		NkRtSolveChainIK(t.rig, t.local.Data(), m.Data(), c, 9u, Madd(base, dirB, 0.9f * 1.2f), s);
	const float32 bendB = MaxBend(m, c, 9u);
	std::printf("  [CT12] pli au repos %.2f deg ; (a) cible a 0,35 L : pli max %.4f deg, il manque %.4f m (atteint = "
				"%d) ; (b) cible a 0,9 L : "
				"pli max %.4f deg, bout a %.4f mm en %u passes\n",
				(double)bendRest, (double)bendA, (double)ra.distance, ra.reached ? 1 : 0, (double)bendB,
				(double)(rb.distance * 1000.f), rb.iterations);
	ASSERT_TRUE_MSG(bendRest > 15.f, "le cas mesure part au-dela de la borne");
	ASSERT_TRUE_MSG(bendA < 15.01f && !ra.reached && ra.distance > 0.05f,
					"trop pres : aucun joint ne plie au-dela, et la chaine dit qu'elle n'atteint pas");
	ASSERT_TRUE_MSG(bendB < 15.01f && rb.distance < 1e-4f, "une cible atteignable est atteinte sans plier au-dela");
}
