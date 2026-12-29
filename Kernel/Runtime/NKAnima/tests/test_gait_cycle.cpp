// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnima/tests/test_gait_cycle.cpp — LE BANC DU CYCLE DE MARCHE ANALYSE
// (Motion/NkGaitCycle.h, 13/10/2026).
//
// D'ou il vient : le patient virtuel de PV3DE marchait par un cycle fabrique a la main.
// Pour jouer la marche capturee par l'artiste sur un personnage dont le trajet est
// decide ailleurs, il faut separer ce que la racine fait a vitesse constante (la
// foulee) de ce qu'elle fait en plus (le reste), et donner les pieds dans le repere
// qui avance : un pied plante y recule a la vitesse de la marche.
//
// Chaque critere est MESURE (la valeur est imprimee) ; la mutation, posee dans le
// MEME binaire par NK_RT_MUTATION :
//
//   la foulee est retiree de la racine et des pieds      gait_no_stride   (GC1, GC2, GC3)
//
//   NK_RT_MUTATION=gait_no_stride ./Build/Tests/Debug-Windows/NKAnima_Tests.exe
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
using nkentseu::math::NkVec3f;

namespace {

	struct Mutations {
			Mutations() {
				const char *e = std::getenv("NK_RT_MUTATION");
				NkRtSetMutations((e != nullptr && std::strstr(e, "gait_no_stride") != nullptr)
									 ? (uint32)NK_RtMutation_Gait_No_Stride
									 : 0u);
			}

			~Mutations() {
				NkRtSetMutations(0u);
			}
	};

	constexpr float32 kPi = 3.14159265358979f;
	constexpr float32 kStride = 1.2f;	///< metres par cycle
	constexpr float32 kDuration = 1.4f; ///< secondes par cycle
	constexpr float32 kSupport = 0.6f;	///< part du cycle ou un pied est au sol
	constexpr float32 kAnkle = 0.1f;	///< hauteur de la cheville, pied a plat
	constexpr usize kImages = 57;

	float32 Smooth(float32 u) {
		return u * u * (3.f - 2.f * u);
	}

	/// UNE MARCHE DE SYNTHESE, dont tout est connu : la racine avance d'une foulee par
	/// cycle, rebondit deux fois (2 cm) et prend de l'elan a chaque pas (3 cm) ; chaque
	/// pied est plante 60 % du cycle, puis vole d'une foulee. `echelle` : la taille du
	/// personnage.
	void Stair(float32 scale, NkVector<NkVec3f> &root, NkVector<NkVector<NkVec3f>> &feet) {
		root.Resize(kImages);
		feet.Resize(2);
		for (int32 i = 0; i < 2; ++i) {
			feet[(usize)i].Resize(kImages);
		}
		for (usize k = 0; k < kImages; ++k) {
			const float32 u = (float32)k / (float32)(kImages - 1);
			root[k] = NkVec3f(0.f, (0.9f + 0.02f * (std::cos(4.f * kPi * u) - 1.f)) * scale,
							  (kStride * u + 0.03f * std::sin(4.f * kPi * u)) * scale);
			for (int32 i = 0; i < 2; ++i) {
				// Le pied 1 est en opposition : il a une demi-foulee et un demi-cycle de retard.
				const float32 v0 = u + 0.5f * (float32)i;
				const float32 turns = std::floor(v0);
				const float32 v = v0 - turns;
				float32 z = kStride * (turns - 0.5f * (float32)i), y = kAnkle;
				if (v >= kSupport) {
					const float32 w = (v - kSupport) / (1.f - kSupport);
					z += kStride * Smooth(w);
					y += 0.08f * std::sin(kPi * w);
				}
				feet[(usize)i][k] = NkVec3f((i == 0 ? 0.1f : -0.1f) * scale, y * scale, z * scale);
			}
		}
	}

	float32 Spread(const NkVec3f &a, const NkVec3f &b) {
		const float32 x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
		return std::sqrt(x * x + y * y + z * z);
	}

} // namespace

// -----------------------------------------------------------------------------
// GC1 — LA FOULEE, LA VITESSE, LE RESTE. La foulee d'un cycle est retrouvee (1,2 m),
// la vitesse aussi (0,857 m/s) ; le reste de la racine est nul aux deux bouts et
// vaut, au quart du cycle, le rebond connu (-4 cm) ; les pieds, dans le repere
// moyen, BOUCLENT (la derniere image vaut la premiere).
//                                                      [mutation : gait_no_stride]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, GC1_Stride_speed_and_rest_of_a_walk_cycle) {
	Mutations _m;
	NkVector<NkVec3f> root;
	NkVector<NkVector<NkVec3f>> feet;
	Stair(1.f, root, feet);
	NkGaitCycle g;
	ASSERT_TRUE_MSG(NkAnalyseGait(root, feet, kDuration, 0.f, g) && g.Valid(), "le cycle s'analyse");
	const NkVec3f quarter = NkGaitRootResidual(g, 0.25f);
	const float32 tips = std::fmax(Spread(g.residual[0], NkVec3f(0.f, 0.f, 0.f)),
								   Spread(g.residual[kImages - 1], NkVec3f(0.f, 0.f, 0.f)));
	float32 loop = 0.f;
	for (uint32 i = 0; i < 2u; ++i) {
		loop = std::fmax(loop, Spread(g.feet[i].track[0], g.feet[i].track[kImages - 1]));
	}
	std::printf("  [GC1] foulee %.4f m (attendue %.4f), vitesse %.4f m/s ; reste aux bouts %.1e ; rebond au quart du "
				"cycle %.4f m ; boucle des pieds %.1e m\n",
				(double)g.StrideLength(), (double)kStride, (double)g.Speed(), (double)tips, (double)quarter.y,
				(double)loop);
	ASSERT_TRUE_MSG(std::fabs(g.StrideLength() - kStride) < 1e-5f,
					"la foulee est le deplacement de la racine sur un cycle");
	ASSERT_TRUE_MSG(std::fabs(g.Speed() - kStride / kDuration) < 1e-5f, "la vitesse est la foulee par la duree");
	ASSERT_TRUE_MSG(tips < 1e-5f, "le reste de la racine est nul aux deux bouts");
	ASSERT_TRUE_MSG(std::fabs(quarter.y + 0.04f) < 1e-4f && std::fabs(quarter.x) < 1e-6f,
					"le reste rend le rebond du bassin");
	ASSERT_TRUE_MSG(loop < 1e-5f, "dans le repere moyen, les pieds bouclent");
	ASSERT_TRUE_MSG(std::fabs(g.feet[0].floor - kAnkle) < 1e-6f && NkGaitFootLift(g, 0u, 0.8f) > 0.07f &&
						NkGaitFootLift(g, 0u, 0.3f) < 1e-5f,
					"la levee du pied : nulle en appui, 8 cm au milieu du vol");
}

// -----------------------------------------------------------------------------
// GC2 — UN HOTE QUI AVANCE A LA VITESSE DU CYCLE GARDE SES PIEDS PLANTES. L'hote
// avance en ligne droite a `Speed()` ; il pose chaque pied a « son repere + la piste
// du pied ». Sur trois cycles, un pied plante ne bouge pas dans le monde ; chaque
// pied est plante 60 % du cycle ; il y a toujours un pied au sol.
//                                                      [mutation : gait_no_stride]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, GC2_At_cycle_speed_a_planted_foot_stays_planted) {
	Mutations _m;
	NkVector<NkVec3f> root;
	NkVector<NkVector<NkVec3f>> feet;
	Stair(1.f, root, feet);
	NkGaitCycle g;
	ASSERT_TRUE_MSG(NkAnalyseGait(root, feet, kDuration, 0.f, g), "le cycle s'analyse");
	const float32 v = g.Speed();
	const NkVec3f before =
		g.StrideLength() > 0.f
			? NkVec3f(g.stride.x / g.StrideLength(), g.stride.y / g.StrideLength(), g.stride.z / g.StrideLength())
			: NkVec3f(0.f, 0.f, 1.f);
	float32 slide = 0.f;
	bool oneOnGround = true;
	NkVec3f anchor[2];
	bool anchored[2] = {false, false};
	const int32 step = 1200; // 400 par cycle
	for (int32 n = 0; n <= step; ++n) {
		const float32 t = 3.f * kDuration * (float32)n / (float32)step;
		const float32 phase = t / kDuration;
		const NkVec3f frame(g.origin.x + before.x * v * t, g.origin.y + before.y * v * t,
							g.origin.z + before.z * v * t);
		bool onGround = false;
		for (uint32 i = 0; i < 2u; ++i) {
			const NkVec3f p = NkGaitFootPoint(g, i, phase);
			const NkVec3f world(frame.x + p.x, frame.y + p.y, frame.z + p.z);
			// Plante, et loin des bords de son appui (une image de marge de chaque cote).
			const float32 margin = 1.5f / (float32)(kImages - 1);
			const bool planted = NkGaitFootPlanted(g, i, phase) && NkGaitFootPlanted(g, i, phase - margin) &&
								 NkGaitFootPlanted(g, i, phase + margin);
			onGround = onGround || NkGaitFootPlanted(g, i, phase);
			if (!planted) {
				anchored[i] = false;
				continue;
			}
			if (!anchored[i]) {
				anchored[i] = true;
				anchor[i] = world;
			}
			slide = std::fmax(slide, Spread(world, anchor[i]));
		}
		oneOnGround = oneOnGround && onGround;
	}
	std::printf("  [GC2] l'hote avance a %.4f m/s sur 3 cycles : un pied plante bouge de %.2e m au plus ; plantes %.0f "
				"%% et %.0f %% du cycle ; "
				"toujours un pied au sol : %s ; glissement du clip lui-meme : %.1e m\n",
				(double)v, (double)slide, 100.0 * (double)g.feet[0].plantedShare,
				100.0 * (double)g.feet[1].plantedShare, oneOnGround ? "oui" : "NON",
				(double)std::fmax(g.feet[0].slip, g.feet[1].slip));
	ASSERT_TRUE_MSG(slide < 2e-4f, "a la vitesse du cycle, un pied plante ne bouge pas dans le monde");
	ASSERT_TRUE_MSG(std::fabs(g.feet[0].plantedShare - kSupport) < 0.06f &&
						std::fabs(g.feet[1].plantedShare - kSupport) < 0.06f,
					"chaque pied est plante la part du cycle qu'il faut");
	ASSERT_TRUE_MSG(oneOnGround, "en marchant, il y a toujours un pied au sol");
	ASSERT_TRUE_MSG(g.feet[0].slip < 1e-5f && g.feet[1].slip < 1e-5f, "le clip de synthese ne glisse pas");
}

// -----------------------------------------------------------------------------
// GC3 — TOUT EST LINEAIRE : UN PERSONNAGE AUX JAMBES PLUS COURTES. La meme marche a
// l'echelle 0,6 : la foulee, le reste, les pistes des pieds et leur hauteur a plat
// sont ceux du grand, multiplies par 0,6 ; les parts d'appui sont les memes.
//                                                      [mutation : gait_no_stride]
// -----------------------------------------------------------------------------
TEST_CASE(NKAnima, GC3_A_walk_cycle_scales_to_the_character) {
	Mutations _m;
	NkVector<NkVec3f> r1, r2;
	NkVector<NkVector<NkVec3f>> p1, p2;
	Stair(1.f, r1, p1);
	Stair(0.6f, r2, p2);
	NkGaitCycle larger, smaller;
	ASSERT_TRUE_MSG(NkAnalyseGait(r1, p1, kDuration, 0.f, larger) && NkAnalyseGait(r2, p2, kDuration, 0.f, smaller),
					"les deux cycles s'analysent");
	float32 worst = std::fabs(smaller.StrideLength() - 0.6f * larger.StrideLength());
	for (usize k = 0; k < kImages; ++k) {
		const NkVec3f a = larger.residual[k], b = smaller.residual[k];
		worst = std::fmax(worst, Spread(NkVec3f(0.6f * a.x, 0.6f * a.y, 0.6f * a.z), b));
		for (uint32 i = 0; i < 2u; ++i) {
			const NkVec3f c = larger.feet[i].track[k], d = smaller.feet[i].track[k];
			worst = std::fmax(worst, Spread(NkVec3f(0.6f * c.x, 0.6f * c.y, 0.6f * c.z), d));
		}
	}
	std::printf("  [GC3] a l'echelle 0,6 : foulee %.4f m (0,6 x %.4f) ; ecart avec le grand cycle mis a l'echelle : "
				"%.1e m ; appui %.0f %% et %.0f %%\n",
				(double)smaller.StrideLength(), (double)larger.StrideLength(), (double)worst,
				100.0 * (double)smaller.feet[0].plantedShare, 100.0 * (double)larger.feet[0].plantedShare);
	ASSERT_TRUE_MSG(std::fabs(smaller.StrideLength() - 0.6f * kStride) < 1e-5f,
					"la foulee suit la taille du personnage");
	ASSERT_TRUE_MSG(worst < 1e-5f, "le reste et les pistes des pieds suivent la taille du personnage");
	ASSERT_TRUE_MSG(std::fabs(smaller.feet[0].floor - 0.6f * kAnkle) < 1e-6f, "la hauteur de la cheville a plat aussi");
	ASSERT_TRUE_MSG(smaller.feet[0].plantedShare == larger.feet[0].plantedShare &&
						smaller.feet[1].plantedShare == larger.feet[1].plantedShare,
					"les parts d'appui ne dependent pas de la taille");
	// Des suites qui ne se correspondent pas sont refusees.
	NkVector<NkVector<NkVec3f>> wrong = p1;
	wrong[1].Resize(kImages - 3);
	NkGaitCycle noOffset;
	ASSERT_TRUE_MSG(!NkAnalyseGait(r1, wrong, kDuration, 0.f, noOffset) && !noOffset.Valid(),
					"une piste de pied plus courte que la racine est refusee");
}
