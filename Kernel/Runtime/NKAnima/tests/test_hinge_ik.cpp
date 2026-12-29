// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_hinge_ik.cpp — LE BANC DE L'IK A DEUX OS A CHARNIERE
// (Realtime/NkRtHingeIK.h, 13/10/2026).
//
// D'ou il vient : le corps du patient virtuel de PV3DE passe sur NKAnima. Son IK des
// bras gardait le coude en charniere ; celle de NKAnima (NkRtSolveTwoBone, ecrite
// pour les jambes) tourne l'os du bas par le plus court chemin. La regle de PV3DE
// vient ici, eprouvee ici.
//
// Chaque critere est MESURE (la valeur est imprimee) ; la mutation, posee dans le
// MEME binaire par NK_RT_MUTATION :
//
//   l'os du haut roule, le milieu ne fait que plier      twobone_no_roll   (HK1)
//
//   NK_RT_MUTATION=twobone_no_roll ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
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

	float32 Rad(float32 deg) {
		return deg * 3.14159265358979f / 180.f;
	}

	struct Mutations {
			Mutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				NkRtSetMutations((e != nullptr && std::strstr(e, "twobone_no_roll") != nullptr)
									 ? (uint32)NK_RtMutation_Twobone_No_Roll
									 : 0u);
			}

			~Mutations() {
				NkRtSetMutations(0u);
			}
	};

	/// Le bras droit de l'humanoide d'essai, le coude DEJA plie de 30 degres. SA
	/// charniere est alors la normale du plan (bras, avant-bras), dans le repere de
	/// l'avant-bras : c'est autour d'elle, et d'elle seule, que l'IK doit le tourner.
	struct Arm {
			NkRtTestHumanoid h;
			NkRtRig rig;
			NkVector<NkMat4f> local, world;
			NkRtQuat beforeRef, beforeBend;
			NkVec3f hinge;
			float32 l1 = 0.f, l2 = 0.f;

			bool Climb(bool twisted) {
				NkRtMakeTestHumanoid(h, twisted);
				if (!rig.Build(h.parents.Data(), (uint32)h.parents.Size(), h.names.Data())) {
					return false;
				}
				local.Resize(rig.Count());
				world.Resize(rig.Count());
				for (uint32 j = 0; j < rig.Count(); ++j) {
					local[j] = h.bindLocal[j];
				}
				beforeRef = QFromMat(h.bindLocal[(usize)h.foreArmR]);
				const NkVec3f forwardAxis = Normalize(Origin(h.bindLocal[(usize)h.handR]), V3(0.f, 1.f, 0.f));
				beforeBend = QMul(beforeRef, QFromAxisAngle(AnyPerpendicular(forwardAxis), Rad(30.f)));
				// L'axe du bras vu du repere de l'avant-bras plie, et la normale de leur plan.
				const NkVec3f armAxis =
					QRotate(QConj(beforeBend), Normalize(Origin(h.bindLocal[(usize)h.foreArmR]), V3(0.f, 1.f, 0.f)));
				hinge = Normalize(Cross(forwardAxis, armAxis), AnyPerpendicular(forwardAxis));
				local[(usize)h.foreArmR] =
					MatFrom(beforeBend, V3(1.f, 1.f, 1.f), Origin(h.bindLocal[(usize)h.foreArmR]));
				rig.LocalToWorld(local.Data(), world.Data());
				l1 = Distance(Origin(world[(usize)h.upperArmR]), Origin(world[(usize)h.foreArmR]));
				l2 = Distance(Origin(world[(usize)h.foreArmR]), Origin(world[(usize)h.handR]));
				return true;
			}

			/// Ce que l'IK a fait tourner l'avant-bras (depuis le coude plie), en vecteur rotation, dans son repere.
			NkVec3f CurrentFlexion() {
				NkVector<NkMat4f> l;
				l.Resize(rig.Count());
				rig.WorldToLocal(world.Data(), l.Data());
				return QToRotVec(QMul(QConj(beforeBend), QFromMat(l[(usize)h.foreArmR])));
			}
	};

} // namespace

// -----------------------------------------------------------------------------
// HK1 — LE COUDE RESTE UNE CHARNIERE. Douze cibles autour de l'epaule, sur des
// reperes droits puis quelconques : la main arrive (a 0,1 mm), les os gardent leur
// longueur, et l'avant-bras n'a tourne qu'autour de SA charniere (la part de sa
// rotation hors de l'axe est nulle).          [mutation : twobone_no_roll]
// Pour memoire, la meme cible par NkRtSolveTwoBone (l'IK des jambes) : la part hors
// de l'axe y est imprimee, elle n'est pas jugee.
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, HK1_Two_bone_IK_the_elbow_stays_a_hinge) {
	Mutations _m;
	for (int32 twisted = 0; twisted < 2; ++twisted) {
		float32 worstRemainder = 0.f, worstLength = 0.f, worstOffAxis = 0.f, worstLegs = 0.f, largestBend = 0.f;
		for (int32 k = 0; k < 12; ++k) {
			Arm b;
			ASSERT_TRUE(b.Climb(twisted != 0));
			const NkVec3f S = Origin(b.world[(usize)b.h.upperArmR]);
			// Une cible a 55 a 90 % de l'allonge, tout autour de l'epaule (devant, dessous,
			// en travers du corps).
			const float32 az = Rad(30.f * (float32)k), el = Rad(-50.f + 12.f * (float32)(k % 5));
			const float32 portee = (b.l1 + b.l2) * (0.55f + 0.035f * (float32)(k % 11));
			const NkVec3f target =
				Add(S, Scale(V3(std::cos(el) * std::sin(az), std::sin(el), std::cos(el) * std::cos(az)), portee));
			const NkVec3f pole = V3(0.3f, -1.f, -0.4f);
			// L'IK des jambes, sur une copie : pour memoire.
			{
				Arm j;
				ASSERT_TRUE(j.Climb(twisted != 0));
				(void)NkRtSolveTwoBone(j.rig, j.local.Data(), j.world.Data(), (uint32)j.h.upperArmR,
									   (uint32)j.h.foreArmR, (uint32)j.h.handR, target, pole);
				const NkVec3f r = j.CurrentFlexion();
				worstLegs = std::fmax(worstLegs, Length(Sub(r, Scale(j.hinge, Dot(r, j.hinge)))));
			}
			const float32 remaining =
				NkRtSolveTwoBoneHinge(b.rig, b.local.Data(), b.world.Data(), (uint32)b.h.upperArmR,
									  (uint32)b.h.foreArmR, (uint32)b.h.handR, target, pole);
			const NkVec3f E = Origin(b.world[(usize)b.h.foreArmR]), W = Origin(b.world[(usize)b.h.handR]);
			worstRemainder = std::fmax(worstRemainder, remaining);
			worstLength =
				std::fmax(worstLength, std::fmax(std::fabs(Distance(S, E) - b.l1), std::fabs(Distance(E, W) - b.l2)));
			const NkVec3f r = b.CurrentFlexion();
			worstOffAxis = std::fmax(worstOffAxis, Length(Sub(r, Scale(b.hinge, Dot(r, b.hinge)))));
			largestBend = std::fmax(largestBend, std::fabs(Dot(r, b.hinge)));
		}
		std::printf("  [HK1] reperes %s, 12 cibles : la main a %.2e m de la cible, les os a %.2e m de leur longueur, "
					"l'avant-bras hors de sa "
					"charniere de %.2e rad (il a plie jusqu'a %.2f rad de plus) ; pour memoire, l'IK des jambes : %.3f "
					"rad hors de l'axe\n",
					twisted ? "quelconques" : "droits", (double)worstRemainder, (double)worstLength,
					(double)worstOffAxis, (double)largestBend, (double)worstLegs);
		ASSERT_TRUE_MSG(worstRemainder < 1e-4f, "la main arrive a la cible (a 0,1 mm)");
		ASSERT_TRUE_MSG(worstLength < 1e-4f, "les deux os gardent leur longueur");
		ASSERT_TRUE_MSG(worstOffAxis < 2e-3f,
						"l'avant-bras ne tourne qu'autour de sa charniere (< 2e-3 rad hors de l'axe)");
		ASSERT_TRUE_MSG(largestBend > 0.3f, "le coude plie vraiment (le critere n'est pas vide)");
	}
}

// -----------------------------------------------------------------------------
// HK2 — HORS DE PORTEE : la cible est a deux longueurs de bras. Le bras se tend vers
// elle, jusqu'a 99,9 % de son allonge, et la distance restante est rendue ; le milieu
// se place du cote du pole.
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, HK2_Hinge_IK_out_of_reach_and_pole) {
	Mutations _m;
	Arm b;
	ASSERT_TRUE(b.Climb(true));
	const NkVec3f S = Origin(b.world[(usize)b.h.upperArmR]);
	const NkVec3f toFar = Normalize(V3(-0.4f, 0.2f, 1.f), V3(0.f, 0.f, 1.f));
	const NkVec3f farthest = Add(S, Scale(toFar, 2.f * (b.l1 + b.l2)));
	const float32 remaining =
		NkRtSolveTwoBoneHinge(b.rig, b.local.Data(), b.world.Data(), (uint32)b.h.upperArmR, (uint32)b.h.foreArmR,
							  (uint32)b.h.handR, farthest, V3(0.f, -1.f, 0.f));
	const NkVec3f W = Origin(b.world[(usize)b.h.handR]);
	const float32 stretch = Distance(S, W) / (b.l1 + b.l2);
	const float32 aim = Dot(Normalize(Sub(W, S), V3(0.f, 1.f, 0.f)), toFar);
	std::printf("  [HK2] hors de portee : le bras tendu a %.4f de son allonge, vers la cible a %.6f pres (cosinus), "
				"reste %.3f m\n",
				(double)stretch, (double)aim, (double)remaining);
	ASSERT_TRUE_MSG(std::fabs(stretch - kNkRtHingeReach) < 1e-3f,
					"le bras se tend a 99,9 % de son allonge, pas au-dela");
	ASSERT_TRUE_MSG(aim > 0.99999f, "le bras tendu vise la cible");
	ASSERT_TRUE_MSG(std::fabs(remaining - (2.f - kNkRtHingeReach) * (b.l1 + b.l2)) < 1e-3f,
					"la distance restante est rendue");
	// Le pole : la meme cible proche, deux poles opposes -- le coude change de cote.
	float32 side[2] = {0.f, 0.f};
	for (int32 p = 0; p < 2; ++p) {
		Arm c;
		ASSERT_TRUE(c.Climb(true));
		const NkVec3f s = Origin(c.world[(usize)c.h.upperArmR]);
		const NkVec3f target = Add(s, Scale(V3(0.f, -0.3f, 1.f), 0.6f * (c.l1 + c.l2)));
		const NkVec3f pole = V3(p == 0 ? 1.f : -1.f, 0.f, 0.f);
		(void)NkRtSolveTwoBoneHinge(c.rig, c.local.Data(), c.world.Data(), (uint32)c.h.upperArmR, (uint32)c.h.foreArmR,
									(uint32)c.h.handR, target, pole);
		side[p] = Dot(Sub(Origin(c.world[(usize)c.h.foreArmR]), s), pole);
	}
	std::printf("  [HK2] le coude du cote du pole : %+.3f m (pole a droite), %+.3f m (pole a gauche)\n",
				(double)side[0], (double)side[1]);
	ASSERT_TRUE_MSG(side[0] > 0.01f && side[1] > 0.01f, "le coude se place du cote du pole");
}
