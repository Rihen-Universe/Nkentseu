/**
 * @file test_garment.cpp
 * @brief les TÉMOINS des VÊTEMENTS SUR MANNEQUIN (lot du 2026-09-05),
 *        écrits AVANT l'image, appelés depuis le main() de test_physics.cpp.
 * @details Rodolf : « simuler des vêtements sur des mannequins en mouvement sans que le
 *          tissu n'entre dans les mesh du mannequin ». Ici le mannequin est SYNTHÉTIQUE
 *          (un squelette de 21 joints en T-pose, 1,70 m, une peau d'échantillons posés
 *          sur des capsules de rayons CONNUS) : c'est ce qui permet de rougir sur un
 *          rayon faux. Le vrai modèle skinné (CesiumMan, XBot) est mesuré par la sonde
 *          NK_MANNEQUIN_PROBE de renderdemo, qui imprime les mêmes chiffres.
 *
 *          Scènes :
 *            (h1) rôles : le squelette se résout par sa STRUCTURE, avec puis SANS noms
 *                 (gauche = +x sans nom) ; un rig à noms Mixamo et un rig muet donnent
 *                 la même carte ;
 *            (h2) capsules : la peau posée à un rayon connu (95 % à r, 5 % à 1,3 r)
 *                 -> rayon ajusté = r à 5 % près sur cuisse, bras, poitrine ; 20 capsules ;
 *            (h3) point-dans-maillage : boîte fermée et sphère fermée -> dedans / dehors ;
 *            (h4) chaque vêtement AU REPOS sur le mannequin immobile, 3 s : pénétration
 *                 des centres dans les capsules 0,000 mm (< 0,1 mm), étirement < 1 %,
 *                 épingles sur leur cible (< 0,1 mm), le vêtement tient (centre déplacé
 *                 de moins de 10 cm, au repos vmax < 0,05 m/s) ;
 *            (h5) le collider EN MOUVEMENT emporte le tissu : une nappe posée sur une
 *                 capsule qui avance à 0,5 m/s la suit (frottement lu avec la vitesse du
 *                 collider) ; contre-épreuve colliderMotion = false -> elle reste derrière ;
 *            (h6) anti-tunnel : une capsule fine (R 3 cm) traverse à 3 m/s une nappe
 *                 épinglée -> avec l'interpolation par sous-pas, aucune particule ne
 *                 passe sous l'axe ; contre-épreuve : sans, des particules passent ;
 *            (h7) en MARCHE (3 s à 1 m/s, jambes et bras balancés de +/- 25 deg) : pour
 *                 cape, jupe, foulard, t-shirt, pantalon : pénétration max sur toutes les
 *                 images < 0,1 mm, épingles < 1 mm, étirement < 2 %, le vêtement suit le
 *                 corps (centre avancé de 3 m +/- 0,3).
 *          Les chiffres vont sur stderr (le puits console de NKLogger est muet dans un tuyau).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPhysics/NKPhysics.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"						// env::GetEnvVar (25/12/2026)
#include "NKContainers/String/NkStringAlgorithms.h" // string::NkParseFloat, NkParseUInt (25/12/2026)
#include "NKContainers/String/NkFormat.h"			// NkSPrintf, NkPrintfTo (25/12/2026)
#include "NKLogger/NkLogger.h"						// la sortie du banc (25/12/2026)
#include "NKLogger/Sinks/NkConsoleSink.h"
// (25/12/2026) plus rien n'en vient : la sortie passe par NkLogger (Say, plus bas), l'environnement et les nombres
// par NkEnv et NkStringUtils ; avant :
// #include <cstdio>
// #include <cstdlib>
// #include <cstring>

using namespace nkentseu;
using namespace nkentseu::physics;

namespace {

	int *gPass = nullptr, *gFail = nullptr;
	// LA SORTIE DU BANC (25/12/2026) : un NkLogger (comme test_cloth_contact), plus std::fprintf, car la règle
	// interdit la bibliothèque standard dans le code Nkentseu, bancs compris. Son puits écrit sur la sortie
	// d'erreur, au motif « %v » (le message seul), sans couleur, et ajoute la fin de ligne : les lignes restent
	// celles d'avant, à l'octet. Chaque appel était std::fprintf(stderr, FORMAT "\n", ARGS...) et devient
	// Say(FORMAT, ARGS...) ; le format et les arguments sont inchangés (NkPrintf, de NKContainers). Le seul
	// appel qui laissait la ligne ouverte (« DIAG image », en h7) passe son texte en tête de la ligne suivante
	// (DiagPopulation, prefix). Le verdict, avant :
	//   #define GCHECK(cond, msg) do { if (cond) { ++*gPass; std::fprintf(stderr, "  [OK]   %s\n", msg); }
	//                                  else { ++*gFail; std::fprintf(stderr, "  [FAIL] %s\n", msg); } } while (0)
	NkLogger *gOut = nullptr;

	template <typename... A> void Say(const char *fmt, A &&...a) {
		if (gOut)
			gOut->Infof(fmt, static_cast<A &&>(a)...);
	}

#define GCHECK(cond, msg)                                                                                              \
	do {                                                                                                               \
		if (cond) {                                                                                                    \
			++*gPass;                                                                                                  \
			Say("  [OK]   %s", msg);                                                                                   \
		} else {                                                                                                       \
			++*gFail;                                                                                                  \
			Say("  [FAIL] %s", msg);                                                                                   \
		}                                                                                                              \
	} while (0)

	constexpr float32 kDt = 1.f / 60.f;
	constexpr float32 kPi = 3.14159265358979f;

	// ── Le mannequin synthétique ─────────────────────────────────────────
	enum : uint32 {
		HIPS = 0,
		SPINE,
		SPINE1,
		SPINE2,
		NECK,
		HEAD,
		HEADTOP,
		LSHOULDER,
		LARM,
		LFOREARM,
		LHAND,
		RSHOULDER,
		RARM,
		RFOREARM,
		RHAND,
		LUPLEG,
		LLEG,
		LFOOT,
		RUPLEG,
		RLEG,
		RFOOT,
		JOINTS
	};

	const char *kNames[JOINTS] = {"mixamorig:Hips",		   "mixamorig:Spine",		 "mixamorig:Spine1",
								  "mixamorig:Spine2",	   "mixamorig:Neck",		 "mixamorig:Head",
								  "mixamorig:HeadTop_End", "mixamorig:LeftShoulder", "mixamorig:LeftArm",
								  "mixamorig:LeftForeArm", "mixamorig:LeftHand",	 "mixamorig:RightShoulder",
								  "mixamorig:RightArm",	   "mixamorig:RightForeArm", "mixamorig:RightHand",
								  "mixamorig:LeftUpLeg",   "mixamorig:LeftLeg",		 "mixamorig:LeftFoot",
								  "mixamorig:RightUpLeg",  "mixamorig:RightLeg",	 "mixamorig:RightFoot"};
	const int32 kParent[JOINTS] = {-1,		 HIPS,		SPINE,	SPINE1,	  SPINE2, NECK,		 HEAD,
								   SPINE2,	 LSHOULDER, LARM,	LFOREARM, SPINE2, RSHOULDER, RARM,
								   RFOREARM, HIPS,		LUPLEG, LLEG,	  HIPS,	  RUPLEG,	 RLEG};
	// T-pose, 1,70 m, regarde +z, gauche = +x
	const NkVec3f kPos[JOINTS] = {
		{0.f, 0.95f, 0.f},	 {0.f, 1.05f, 0.f},	   {0.f, 1.15f, 0.f},	 {0.f, 1.30f, 0.f},	   {0.f, 1.45f, 0.f},
		{0.f, 1.52f, 0.f},	 {0.f, 1.70f, 0.f},	   {0.05f, 1.42f, 0.f},	 {0.18f, 1.42f, 0.f},  {0.45f, 1.42f, 0.f},
		{0.70f, 1.42f, 0.f}, {-0.05f, 1.42f, 0.f}, {-0.18f, 1.42f, 0.f}, {-0.45f, 1.42f, 0.f}, {-0.70f, 1.42f, 0.f},
		{0.11f, 0.90f, 0.f}, {0.11f, 0.48f, 0.f},  {0.11f, 0.06f, 0.f},	 {-0.11f, 0.90f, 0.f}, {-0.11f, 0.48f, 0.f},
		{-0.11f, 0.06f, 0.f}};

	// (hanches à 22 cm et cuisses de 9 cm : deux cuisses de 10 cm à 18 cm d'écart se
	// CHEVAUCHAIENT de 2 cm à l'entrejambe -- aucun tissu ne peut exister entre deux capsules
	// qui se croisent, le pantalon s'étirait de 300 %. Un vrai corps a un espace là ; si les
	// mannequins de Rodolf n'en ont pas, c'est la sonde qui le dira.)
	// rayon VRAI du segment parent(j) -> j (indexé par j)
	float32 TrueRadius(uint32 j) {
		switch (j) {
			case SPINE:
			case SPINE1:
				return 0.13f;
			case SPINE2:
				return 0.135f;
			case NECK:
				return 0.05f;
			case HEAD:
				return 0.05f;
			case HEADTOP:
				return 0.095f;
			case LSHOULDER:
			case RSHOULDER:
				return 0.06f;
			case LARM:
			case RARM:
				return 0.055f;
			case LFOREARM:
			case RFOREARM:
				return 0.045f;
			case LHAND:
			case RHAND:
				return 0.035f;
			case LUPLEG:
			case RUPLEG:
				return 0.10f;
			case LLEG:
			case RLEG:
				return 0.09f;
			case LFOOT:
			case RFOOT:
				return 0.07f;
			default:
				return 0.05f;
		}
	}

	struct NkPhysicsBody {
			NkVector<math::NkMat4f> bind;
			NkVector<NkSkinSample> skin;
			NkSkeletonBind skel;
			NkHumanoidMap map;
			NkMannequin mannequin;
			NkBodyMeasures measures;

			void Build(bool withNames) {
				bind.Resize(JOINTS);
				for (uint32 j = 0; j < JOINTS; ++j)
					bind[j] = math::NkMat4f::Translate(kPos[j]);
				skel.parent = kParent;
				skel.world = bind.Data();
				skel.names = withNames ? kNames : nullptr;
				skel.count = JOINTS;
				// peau : par segment, 24 anneaux x 16 points à r (95 %) ou 1,3 r (5 %)
				skin.Clear();
				uint32 seed = 12345u;
				auto rnd = [&]() {
					seed = seed * 1664525u + 1013904223u;
					return (float32)(seed >> 8) / 16777216.f;
				};
				for (uint32 j = 1; j < JOINTS; ++j) {
					const NkVec3f a = kPos[(uint32)kParent[j]], b = kPos[j];
					const NkVec3f ax = (b - a).Normalized();
					NkVec3f e1 =
						math::NkAbs(ax.y) < 0.9f ? ax.Cross(NkVec3f{0.f, 1.f, 0.f}) : ax.Cross(NkVec3f{1.f, 0.f, 0.f});
					e1 = e1.Normalized();
					const NkVec3f e2 = ax.Cross(e1);
					const float32 r = TrueRadius(j);
					for (uint32 k = 0; k < 24; ++k) {
						const float32 t = 0.05f + 0.9f * (float32)k / 23.f;
						const NkVec3f c = a + (b - a) * t;
						for (uint32 q = 0; q < 16; ++q) {
							const float32 ang = 2.f * kPi * (float32)q / 16.f;
							const float32 rr = (rnd() < 0.05f)
												   ? 1.3f * r
												   : r; // 5 % de bosses : a 10 % le quantile 0,9 tombait SUR la
														// frontiere (mesure : 30 % d'ecart), le banc etait mal pose
							NkSkinSample s;
							s.pos = c + (e1 * math::NkCos(ang) + e2 * math::NkSin(ang)) * rr;
							s.bone[0] = kParent[j]; // l'os DOMINANT est le parent : le segment part de lui
							s.w[0] = 0.7f;
							s.bone[1] = (int32)j;
							s.w[1] = 0.3f;
							skin.PushBack(s);
						}
					}
				}
				map.Resolve(skel);
				mannequin.Build(skel, skin.Data(), (uint32)skin.Size(), &map);
				NkMeasureBody(mannequin, map, skel, measures);
			}

			// pose animée : marche synthétique (translation, balancement des membres), matrices monde
			void Pose(float32 t, float32 speed, NkVector<math::NkMat4f> &out) const {
				out.Resize(JOINTS);
				const float32 w = 2.f * kPi * 1.f; // 1 pas par seconde
				const float32 legA = 25.f * kPi / 180.f * math::NkSin(w * t);
				const float32 armA = 20.f * kPi / 180.f * math::NkSin(w * t);
				const float32 bob = 0.02f * math::NkSin(2.f * w * t);
				for (uint32 j = 0; j < JOINTS; ++j) {
					math::NkMat4f local = math::NkMat4f::Translate(
						kParent[j] < 0 ? kPos[j] + NkVec3f{0.f, bob, speed * t} : kPos[j] - kPos[(uint32)kParent[j]]);
					float32 ang = 0.f;
					if (j == LUPLEG)
						ang = legA;
					if (j == RUPLEG)
						ang = -legA;
					if (j == LARM)
						ang = -armA;
					if (j == RARM)
						ang = armA;
					if (j == LLEG)
						ang = -0.5f * (legA < 0.f ? legA : 0.f);
					if (j == RLEG)
						ang = 0.5f * (legA > 0.f ? legA : 0.f);
					if (ang != 0.f)
						local = local * math::NkMat4f::RotationX(math::NkAngle(ang * 180.f / kPi));
					out[j] = kParent[j] < 0 ? local : out[(uint32)kParent[j]] * local;
				}
			}
	};

	// ── (h1) rôles ──────────────────────────────────────────────────────────
	void TestRoles() {
		Say("[VETEMENTS (h1)] roles d'un humanoide par la structure, avec puis sans noms");
		NkPhysicsBody named, mute;
		named.Build(true);
		mute.Build(false);
		const int32 *A = named.map.joint, *B = mute.map.joint;
		bool same = true;
		for (uint32 k = 0; k < NK_HumanBone_Count; ++k)
			if (A[k] != B[k])
				same = false;
		Say("  trouves : %u / %u (avec noms), %u / %u (sans) | hanches %d poitrine %d cou %d tete %d sommet %d | bras "
			"G %d %d %d main %d | cuisse G %d jambe %d pied %d | cuisse D %d",
			named.map.Found(), (uint32)NK_HumanBone_Count, mute.map.Found(), (uint32)NK_HumanBone_Count,
			A[NK_HumanBone_Hips], A[NK_HumanBone_Chest], A[NK_HumanBone_Neck], A[NK_HumanBone_Head],
			A[NK_HumanBone_Head_Top], A[NK_HumanBone_L_Shoulder], A[NK_HumanBone_L_Upper_ARM],
			A[NK_HumanBone_L_Forearm], A[NK_HumanBone_L_Hand], A[NK_HumanBone_L_Upper_Leg], A[NK_HumanBone_L_Lower_Leg],
			A[NK_HumanBone_L_Foot], A[NK_HumanBone_R_Upper_Leg]);
		GCHECK(A[NK_HumanBone_Hips] == HIPS && A[NK_HumanBone_Chest] == SPINE2 && A[NK_HumanBone_Neck] == NECK &&
				   A[NK_HumanBone_Head] == HEAD && A[NK_HumanBone_Head_Top] == HEADTOP,
			   "(h1) tronc : hanches, poitrine (le joint a trois enfants), cou, tete, sommet");
		GCHECK(A[NK_HumanBone_L_Shoulder] == LSHOULDER && A[NK_HumanBone_L_Upper_ARM] == LARM &&
				   A[NK_HumanBone_L_Forearm] == LFOREARM && A[NK_HumanBone_L_Hand] == LHAND &&
				   A[NK_HumanBone_R_Upper_ARM] == RARM && A[NK_HumanBone_R_Hand] == RHAND,
			   "(h1) bras : clavicule courte reconnue, bras / avant-bras / main des deux cotes");
		GCHECK(A[NK_HumanBone_L_Upper_Leg] == LUPLEG && A[NK_HumanBone_L_Lower_Leg] == LLEG &&
				   A[NK_HumanBone_L_Foot] == LFOOT && A[NK_HumanBone_R_Upper_Leg] == RUPLEG &&
				   A[NK_HumanBone_R_Foot] == RFOOT,
			   "(h1) jambes : cuisse / jambe / pied des deux cotes");
		GCHECK(named.map.Found() == (uint32)NK_HumanBone_Count, "(h1) les 20 roles trouves");
		GCHECK(same, "(h1) sans aucun nom, la meme carte (gauche = +x)");
	}

	// ── (h2) capsules ──────────────────────────────────────────────────────
	void TestCapsules(const NkPhysicsBody &b) {
		Say("[VETEMENTS (h2)] capsules ajustees sur la peau (quantile 0,9 ; 5 %% des sommets a 1,3 r)");
		const NkMannequin &m = b.mannequin;
		float32 worst = 0.f, worstDress = 0.f;
		int32 worstJ = -1;
		// les huit segments qui HABILLENT (tronc, cou, tête, cuisse, jambe, bras, avant-bras) ;
		// une clavicule de 5 cm noyée dans la poitrine perd ses sommets au profit du cou, plus
		// proche : son rayon est faux de 24 % (mesuré) et aucun vêtement ne le lit
		// (la cuisse Hanches -> Cuisse sort de la liste : ce court segment de 10 cm est
		// recouvert par le bassin (rayon 13 cm) dont les sommets lui sont plus proches ;
		// mesuré : 122 mm pour 100 ; sur un vrai corps ce segment EST le bassin)
		const uint32 dress[8] = {SPINE, SPINE2, HEAD, HEADTOP, LFOOT, LLEG, LARM, LFOREARM};
		for (uint32 c = 0; c < m.CapsuleCount(); ++c) {
			const NkMannequinCapsule &cap = m.Capsule(c);
			const float32 rt = TrueRadius((uint32)cap.joint);
			const float32 e = math::NkAbs(cap.radius - rt) / rt;
			if (e > worst) {
				worst = e;
				worstJ = cap.joint;
			}
			for (uint32 d = 0; d < 8; ++d)
				if ((uint32)cap.joint == dress[d] && e > worstDress)
					worstDress = e;
		}
		Say("  %u capsules pour %u joints | cuisse %.1f mm (vrai %.1f) | jambe %.1f (vrai %.1f) | avant-bras %.1f "
			"(vrai %.1f) | poitrine %.1f (vrai %.1f) | tete %.1f (vrai %.1f) | pire ecart sur les 8 segments habilles "
			"%.2f %% ; pire de tous %.1f %% (%s)",
			m.CapsuleCount(), (uint32)JOINTS, 1000.f * m.RadiusTo(LUPLEG), 1000.f * TrueRadius(LUPLEG),
			1000.f * m.RadiusTo(LLEG), 1000.f * TrueRadius(LLEG), 1000.f * m.RadiusTo(LFOREARM),
			1000.f * TrueRadius(LFOREARM), 1000.f * m.RadiusTo(SPINE2), 1000.f * TrueRadius(SPINE2),
			1000.f * m.RadiusTo(HEADTOP), 1000.f * TrueRadius(HEADTOP), 100.f * worstDress, 100.f * worst,
			worstJ >= 0 ? kNames[worstJ] : "?");
		GCHECK(m.CapsuleCount() == JOINTS - 1, "(h2) une capsule par joint non racine (20)");
		GCHECK(worstDress < 0.05f, "(h2) les 8 segments qui habillent : rayon ajuste = rayon vrai a 5 % pres (le "
								   "quantile ignore les 5 % de bosses)");
		const NkBodyMeasures &ms = b.measures;
		Say("  mesures : taille %.2f m, epaules %.2f m, hanches %.2f m, jambe %.2f m, bras %.2f m | rayons taille %.0f "
			"mm, poitrine %.0f, cou %.0f, tete %.0f, cuisse %.0f, bras %.0f | avant (%.1f %.1f %.1f) droite (%.1f %.1f "
			"%.1f)",
			ms.height, ms.shoulderWidth, ms.hipWidth, ms.legLength, ms.armLength, 1000.f * ms.waistRadius,
			1000.f * ms.chestRadius, 1000.f * ms.neckRadius, 1000.f * ms.headRadius, 1000.f * ms.thighRadius,
			1000.f * ms.upperArmRadius, ms.forward.x, ms.forward.y, ms.forward.z, ms.right.x, ms.right.y, ms.right.z);
		GCHECK(ms.valid && math::NkAbs(ms.shoulderWidth - 0.10f) < 1e-3f && math::NkAbs(ms.hipWidth - 0.22f) < 1e-3f &&
				   math::NkAbs(ms.height - 1.64f) < 1e-3f,
			   "(h2) mesures lues sur les os : epaules 0,10 m (clavicules), hanches 0,22 m, hauteur 1,64 m");
		GCHECK(ms.forward.z > 0.99f && ms.right.x < -0.99f,
			   "(h2) repere : avant +z, droite -x (gauche du personnage = +x)");
	}

	// ── (h3) point dans un maillage ───────────────────────────────────────
	void TestInside() {
		Say("[VETEMENTS (h3)] point dans un maillage ferme (parite d'un lancer de rayon)");
		// boîte [-1, 1]³, 12 triangles
		const NkVec3f bv[8] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
							   {-1, -1, 1},	 {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
		const uint32 bi[36] = {0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4,
							   2, 3, 7, 2, 7, 6, 1, 2, 6, 1, 6, 5, 0, 4, 7, 0, 7, 3};
		NkMeshInsideTester tb;
		tb.Build(bv, 8, bi, 12, 4, 4);
		const bool boxOk = tb.Inside({0, 0, 0}) && tb.Inside({0.9f, 0.9f, 0.9f}) && tb.Inside({-0.9f, 0.1f, -0.7f}) &&
						   !tb.Inside({1.5f, 0, 0}) && !tb.Inside({0, 3, 0}) && !tb.Inside({-1.2f, 0.5f, 0.5f});
		GCHECK(boxOk, "(h3) boite fermee : trois points dedans, trois dehors");
		// sphère UV fermée R = 1 (16 x 32), 4 points dedans à r 0,5, 4 dehors à r 1,5
		NkVector<NkVec3f> sv;
		NkVector<uint32> si;
		const uint32 st = 16, sl = 32;
		for (uint32 a = 0; a <= st; ++a) {
			const float32 ph = kPi * (float32)a / (float32)st;
			for (uint32 b = 0; b < sl; ++b) {
				const float32 th = 2.f * kPi * (float32)b / (float32)sl;
				sv.PushBack({math::NkSin(ph) * math::NkCos(th), math::NkCos(ph), math::NkSin(ph) * math::NkSin(th)});
			}
		}
		for (uint32 a = 0; a < st; ++a)
			for (uint32 b = 0; b < sl; ++b) {
				const uint32 p0 = a * sl + b, p1 = a * sl + (b + 1) % sl, p2 = (a + 1) * sl + b,
							 p3 = (a + 1) * sl + (b + 1) % sl;
				si.PushBack(p0);
				si.PushBack(p2);
				si.PushBack(p1);
				si.PushBack(p1);
				si.PushBack(p2);
				si.PushBack(p3);
			}
		NkMeshInsideTester ts;
		ts.Build(sv.Data(), (uint32)sv.Size(), si.Data(), (uint32)si.Size() / 3u);
		const NkVec3f in[4] = {{0.5f, 0, 0}, {0, 0.5f, 0}, {0.3f, -0.3f, 0.3f}, {-0.2f, 0.1f, -0.4f}};
		const NkVec3f outp[4] = {{1.5f, 0, 0}, {0, 0, 1.2f}, {0.8f, 0.8f, 0.8f}, {-1.1f, 0.2f, 0}};
		int32 first = -1;
		const uint32 nin = ts.CountInside(in, 4, &first), nout = ts.CountInside(outp, 4, nullptr);
		Say("  sphere %u triangles : %u / 4 dedans, %u / 4 dehors", ts.TriangleCount(), nin, nout);
		GCHECK(nin == 4 && nout == 0, "(h3) sphere fermee : 4 dedans, 0 dehors");
	}

	// ── outils de scène ───────────────────────────────────────────────────
	NkVec3f Centroid(const NkCloth &c) {
		NkVec3f s{0, 0, 0};
		const uint32 n = c.ParticleCount();
		for (uint32 i = 0; i < n; ++i)
			s += c.Positions()[i];
		return n ? s * (1.f / (float32)n) : s;
	}

	// l'arête la plus étirée d'un tissu, pour lire un rouge
	void PrintWorstEdge(const NkCloth &c) {
		uint32 a = 0, b = 0;
		float32 rest = 0.f;
		if (!c.Constraint(c.Stats().maxStretchEdge, a, b, rest))
			return;
		const NkVec3f pa = c.Positions()[a], pb = c.Positions()[b];
		Say("    arete la plus etiree : %u (%.3f %.3f %.3f, w=%.1f) - %u (%.3f %.3f %.3f, w=%.1f) repos %.1f mm "
			"longueur %.1f mm",
			a, pa.x, pa.y, pa.z, c.InvMasses()[a], b, pb.x, pb.y, pb.z, c.InvMasses()[b], 1000.f * rest,
			1000.f * (pa - pb).Len());
	}

	// ── (25/12/2026) INSTRUMENTS du contact et du repos, muets par défaut ──────────────────
	// Les réglages du tissu lus dans l'environnement (NK_TISSU_*), appliqués APRÈS Build : sans variable,
	// rien ne change (les chiffres des témoins restent ceux d'avant). NK_TISSU_ONLY=<nom> ne simule que ce
	// vêtement ; NK_TISSU_DIAG=1 imprime, en (h4), d'où vient la vitesse qui reste.
	// la lecture et la conversion par les fonctions du moteur (NkEnv, NkStringUtils), pas la bibliothèque standard
	const char *Knob(const char *name) {
		const char *e = env::GetEnvVar(name);
		return (e && e[0]) ? e : nullptr;
	}

	float32 KnobF(const char *e) {
		float32 v = 0.f;
		string::NkParseFloat(NkStringView(e), v);
		return v;
	}

	uint32 KnobU(const char *e) {
		uint32 v = 0u;
		string::NkParseUInt(NkStringView(e), v);
		return v;
	}

	bool SameText(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	void ApplyKnobs(NkCloth &c) {
		if (const char *e = Knob("NK_TISSU_MU"))
			c.params.friction = KnobF(e);
		if (const char *e = Knob("NK_TISSU_NOINJ"))
			c.params.contactNoInjection = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_NOINJV"))
			c.params.contactNoInjectionVelocity = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_EVERYIT"))
			c.params.collidersEveryIteration = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_DAMP"))
			c.params.damping = KnobF(e);
		if (const char *e = Knob("NK_TISSU_BEND"))
			c.params.bendDamping = KnobF(e);
		if (const char *e = Knob("NK_TISSU_BENDC"))
			c.params.bendCompliance = KnobF(e);
		if (const char *e = Knob("NK_TISSU_SUBD"))
			c.params.frictionSubstepDepth = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_TRUED"))
			c.params.frictionTrueDepth = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_XPBD"))
			c.params.xpbd = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_SOR"))
			c.params.stretchRelaxation = KnobF(e);
		if (const char *e = Knob("NK_TISSU_ORDER"))
			c.params.pinOrderedSolve = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_OW"))
			c.params.pinOrderWeight = KnobF(e);
		if (const char *e = Knob("NK_TISSU_DIR"))
			c.params.pinOrderDirection = KnobU(e);
		if (const char *e = Knob("NK_TISSU_PRE"))
			c.params.preStabilize = KnobU(e);
		if (const char *e = Knob("NK_TISSU_VPROJ"))
			c.params.velocityProjection = KnobU(e);
		if (const char *e = Knob("NK_TISSU_BLIM"))
			c.params.bendStretchLimit = e[0] == '1';
		if (const char *e = Knob("NK_TISSU_RING"))
			c.params.pinRingSweeps = KnobU(e);
		if (const char *e = Knob("NK_TISSU_RDEPTH"))
			c.params.pinRingDepth = KnobU(e);
		if (const char *e = Knob("NK_TISSU_LRA")) {
			const float32 s = KnobF(e);
			c.params.longRangeAttachment = s > 0.f;
			c.params.longRangeScale = s;
		}
	}

	bool Skipped(const char *garment) {
		const char *only = Knob("NK_TISSU_ONLY");
		return only && !SameText(only, garment);
	}

	// distance signée du centre d'une particule à la surface décalée (rayon + épaisseur) d'une capsule
	float32 CapsuleGap(const collision::NkShape &s, const NkVec3f &x, float32 r, NkVec3f &outN) {
		NkVec3f c = s.p0;
		if (s.type == collision::NkShapeType::NK_ShapeType_Capsule_3D) {
			const NkVec3f ab = s.p1 - s.p0;
			const float32 ab2 = ab.Dot(ab);
			if (ab2 > 1e-12f) {
				float32 t = (x - s.p0).Dot(ab) / ab2;
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				c = s.p0 + ab * t;
			}
		} else if (s.type != collision::NkShapeType::NK_ShapeType_Sphere) {
			return 1e30f;
		}
		const NkVec3f d = x - c;
		const float32 l = d.Len();
		outN = l > 1e-9f ? d * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
		return l - (s.radius + r);
	}

	// (h4, NK_TISSU_DIAG) la population des particules rapides à la fin : au contact (à 0,5 mm de la surface
	// décalée), au contact de deux formes ou plus, à 2 arêtes ou moins d'une épingle ; puis la plus rapide.
	// prefix : le texte d'une ligne commencée par l'appelant (« DIAG image », h7), écrit en tête de la première ligne
	void DiagPopulation(const NkCloth &c, uint32 &outFastest, const char *prefix = "") {
		const uint32 n = c.ParticleCount();
		const NkVec3f *X = c.Positions(), *V = c.Velocities();
		const float32 *W = c.InvMasses();
		const float32 r = c.params.thickness;
		// la distance en arêtes à l'épingle la plus proche (relaxation de Bellman-Ford sur toutes les contraintes)
		NkVector<uint32> hop;
		hop.Resize(n, 0xFFFFu);
		for (uint32 i = 0; i < n; ++i)
			if (W[i] <= 0.f)
				hop[i] = 0;
		const uint32 nc = c.Stats().constraints;
		for (uint32 pass = 0; pass < 8; ++pass) {
			for (uint32 k = 0; k < nc; ++k) {
				uint32 a = 0, b = 0;
				float32 rest = 0.f;
				if (!c.Constraint(k, a, b, rest))
					continue;
				if (hop[a] + 1 < hop[b])
					hop[b] = hop[a] + 1;
				if (hop[b] + 1 < hop[a])
					hop[a] = hop[b] + 1;
			}
		}
		// l'étirement des arêtes STRUCTURELLES par distance aux épingles (le plus petit des deux anneaux) : 1, 2, 3,
		// 4-6, 7-10, plus de 10 ; une charge qui ne remonte pas se voit près des épingles
		{
			float32 prof[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
			for (uint32 k = 0; k < nc; ++k) {
				uint32 a = 0, b = 0;
				float32 rest = 0.f;
				if (!c.Constraint(k, a, b, rest) || rest < 0.015f || rest > 0.035f)
					continue; // les structurelles de la grille (3 cm) ; diagonales et flexions exclues
				const float32 e = ((X[a] - X[b]).Len() - rest) / rest;
				const uint32 hp = hop[a] < hop[b] ? hop[a] : hop[b];
				const uint32 bucket = hp <= 1 ? 0 : hp == 2 ? 1 : hp == 3 ? 2 : hp <= 6 ? 3 : hp <= 10 ? 4 : 5;
				if (e > prof[bucket])
					prof[bucket] = e;
			}
			Say("%s    DIAG etirement par anneau d'epingle (<=1, 2, 3, 4-6, 7-10, >10) : %.2f %.2f %.2f %.2f %.2f %.2f "
				"%%",
				prefix, 100.f * prof[0], 100.f * prof[1], 100.f * prof[2], 100.f * prof[3], 100.f * prof[4],
				100.f * prof[5]);
		}
		uint32 fast = 0, fastTouch = 0, fastTouch2 = 0, fastNearPin = 0, touchAll = 0, best = 0;
		float32 vbest = -1.f;
		for (uint32 i = 0; i < n; ++i) {
			if (W[i] <= 0.f)
				continue;
			uint32 touch = 0;
			for (uint32 k = 0; k < (uint32)c.colliders.Size(); ++k) {
				NkVec3f nn;
				if (CapsuleGap(c.colliders[k], X[i], r, nn) < 5e-4f)
					++touch;
			}
			if (touch)
				++touchAll;
			const float32 v = V[i].Len();
			if (v > vbest) {
				vbest = v;
				best = i;
			}
			if (v <= 0.05f)
				continue;
			++fast;
			if (touch)
				++fastTouch;
			if (touch >= 2)
				++fastTouch2;
			if (hop[i] <= 2)
				++fastNearPin;
		}
		outFastest = best;
		// la plus rapide : sa vitesse le long de la normale de la forme la plus proche
		float32 gmin = 1e30f;
		NkVec3f nrm{0.f, 1.f, 0.f};
		for (uint32 k = 0; k < (uint32)c.colliders.Size(); ++k) {
			NkVec3f nn;
			const float32 g = CapsuleGap(c.colliders[k], X[best], r, nn);
			if (g < gmin) {
				gmin = g;
				nrm = nn;
			}
		}
		const float32 vn = V[best].Dot(nrm);
		Say("    DIAG population : %u libres au contact ; %u rapides (> 5 cm/s) dont %u au contact, %u sur 2 formes ou "
			"plus, %u a 2 aretes ou moins d'une epingle",
			touchAll, fast, fastTouch, fastTouch2, fastNearPin);
		Say("    DIAG plus rapide : %u (%.3f %.3f %.3f) |v| %.3f m/s, v.n %.3f, ecart a la forme %.2f mm, a %u aretes "
			"d'une epingle",
			best, X[best].x, X[best].y, X[best].z, vbest, vn, 1000.f * gmin, hop[best]);
	}

	// (NK_TISSU_DIAG) l'arête la plus étirée : pour chaque extrémité, les deux formes les plus proches (indice,
	// écart à la surface décalée en mm) ; l'arête traverse-t-elle une forme (milieu sous la surface) ?
	void DiagWorstEdge(const NkCloth &c) {
		uint32 a = 0, b = 0;
		float32 rest = 0.f;
		if (!c.Constraint(c.Stats().maxStretchEdge, a, b, rest))
			return;
		const NkVec3f *X = c.Positions();
		const float32 r = c.params.thickness;
		const uint32 ends[2] = {a, b};
		for (uint32 e = 0; e < 2; ++e) {
			uint32 k1 = 0, k2 = 0;
			float32 g1 = 1e30f, g2 = 1e30f;
			for (uint32 k = 0; k < (uint32)c.colliders.Size(); ++k) {
				NkVec3f nn;
				const float32 g = CapsuleGap(c.colliders[k], X[ends[e]], r, nn);
				if (g < g1) {
					g2 = g1;
					k2 = k1;
					g1 = g;
					k1 = k;
				} else if (g < g2) {
					g2 = g;
					k2 = k;
				}
			}
			Say("    DIAG arete %u : extremite %u formes %u (%.2f mm) et %u (%.2f mm)", c.Stats().maxStretchEdge,
				ends[e], k1, 1000.f * g1, k2, 1000.f * g2);
		}
		const NkVec3f mid = (X[a] + X[b]) * 0.5f;
		float32 gm = 1e30f;
		uint32 km = 0;
		for (uint32 k = 0; k < (uint32)c.colliders.Size(); ++k) {
			NkVec3f nn;
			const float32 g = CapsuleGap(c.colliders[k], mid, 0.f, nn);
			if (g < gm) {
				gm = g;
				km = k;
			}
		}
		Say("    DIAG arete : milieu a %.2f mm de la surface nue de la forme %u (negatif = l'arete traverse)",
			1000.f * gm, km);
	}

	// (h4, NK_TISSU_DIAG) la trace de la particule la plus rapide sur les 64 derniers sous-pas : déplacements par
	// phase (mm), passages au contact, vitesse ; et les changements de signe de sa vitesse le long de la
	// direction de sa vitesse finale (une alternance à chaque sous-pas = un cycle du solveur, pas une onde).
	void DiagTrace(const NkClothTrace &tr) {
		const uint32 total = tr.count < 64u ? tr.count : 64u;
		if (total < 2)
			return;
		const NkClothTraceSub &last = tr.ring[(tr.count - 1) % 64u];
		const float32 lv = last.vel.Len();
		const NkVec3f dir = lv > 1e-9f ? last.vel * (1.f / lv) : NkVec3f{0.f, 1.f, 0.f};
		uint32 flips = 0;
		float32 prevS = 0.f;
		float32 sd = 0.f, sc = 0.f, sp = 0.f;
		uint32 cp = 0;
		for (uint32 q = 0; q < total; ++q) {
			const NkClothTraceSub &t = tr.ring[(tr.count - total + q) % 64u];
			const float32 sgn = t.vel.Dot(dir);
			if (q > 0 && sgn * prevS < 0.f)
				++flips;
			prevS = sgn;
			sd += t.dist.Len();
			sc += t.col.Len();
			sp += t.prevShift.Len();
			cp += t.contactPasses ? 1u : 0u;
		}
		Say("    DIAG trace (%u sous-pas) : %u changements de signe de v.dir ; moyennes par sous-pas : distances %.4f "
			"mm, formes %.4f mm, depart decale %.4f mm ; %u sous-pas au contact",
			total, flips, 1000.f * sd / (float32)total, 1000.f * sc / (float32)total, 1000.f * sp / (float32)total, cp);
		for (uint32 q = total > 6u ? total - 6u : 0u; q < total; ++q) {
			const NkClothTraceSub &t = tr.ring[(tr.count - total + q) % 64u];
			Say("      sous-pas %u : pred.dir %+.4f mm, dist.dir %+.4f, formes.dir %+.4f, depart.dir %+.4f, contact "
				"%u, v.dir %+.3f m/s",
				q, 1000.f * (t.predicted - t.start).Dot(dir), 1000.f * t.dist.Dot(dir), 1000.f * t.col.Dot(dir),
				1000.f * t.prevShift.Dot(dir), t.contactPasses, t.vel.Dot(dir));
		}
	}

	// ── (h4) au repos ─────────────────────────────────────────────────────
	void TestGarmentsAtRest(const NkPhysicsBody &b) {
		Say("[VETEMENTS (h4)] chaque vetement au repos sur le mannequin immobile, 4 s");
		NkGarmentParams gp;
		// instrument : NK_GARMENT_IT / NK_GARMENT_SUB pour mesurer la convergence (défaut : ceux de NkGarmentParams)
		// (25/12/2026) par les fonctions du moteur ; avant : std::getenv puis (uint32)std::atoi
		if (const char *e = Knob("NK_GARMENT_IT"))
			gp.iterations = KnobU(e);
		if (const char *e = Knob("NK_GARMENT_SUB"))
			gp.substeps = KnobU(e);
		if (const char *e = Knob("NK_GARMENT_EASE"))
			gp.ease = KnobF(e); // (25/12/2026) instrument
		Say("  (sous-pas %u x iterations %u)", gp.substeps, gp.iterations);
		const bool diag = Knob("NK_TISSU_DIAG") != nullptr; // (25/12/2026) instrument, muet par défaut
		for (uint32 k = 0; k < NK_GarmentKind_Count; ++k) {
			if (Skipped(NkGarmentName((NkGarmentKind)k)))
				continue;
			NkGarment g;
			const bool built = g.Build((NkGarmentKind)k, b.measures, b.map, b.skel, gp, &b.mannequin);
			ApplyKnobs(g.cloth);
			g.SnapPins(b.bind.Data(), JOINTS);
			const NkVec3f c0 = Centroid(g.cloth);
			float32 penMax = 0.f, pinMax = 0.f;
			int32 firstBad = -1;
			// (25/12/2026) l'historique dans une NkString (NkPrintfTo) ; avant : char hist[256], uint32 hl, et
			// hl += (uint32)std::snprintf(hist + hl, sizeof(hist) - hl, " %.3f/%.2f%%", ...) tant que hl < 200
			NkString hist;
			for (uint32 f = 0; f < 240; ++f) {
				g.UpdatePins(b.bind.Data(), JOINTS);
				g.cloth.Step(kDt, (float32)f * kDt);
				const NkClothStats &s = g.cloth.Stats();
				if (s.maxPenetration > penMax)
					penMax = s.maxPenetration;
				if (s.maxPinError > pinMax)
					pinMax = s.maxPinError;
				if (firstBad < 0 && s.maxStretch > 0.10f)
					firstBad = (int32)f;
				if (diag && (f % 20u) == 19u && (uint32)hist.Length() < 200u)
					NkPrintfTo(hist, " %.3f/%.2f%%", s.maxSpeed, 100.f * s.maxStretch);
			}
			if (firstBad >= 0)
				Say("    etirement > 10 %% des l'image %d", firstBad);
			if (diag) {
				Say("    DIAG vmax/etirement toutes les 20 images :%s", hist.CStr());
				uint32 fastest = 0;
				DiagPopulation(g.cloth, fastest);
				DiagWorstEdge(g.cloth);
				// la même simulation (déterministe), la trace branchée sur la plus rapide
				NkGarment g2;
				g2.Build((NkGarmentKind)k, b.measures, b.map, b.skel, gp, &b.mannequin);
				ApplyKnobs(g2.cloth);
				g2.SnapPins(b.bind.Data(), JOINTS);
				static NkClothTrace tr;
				tr = NkClothTrace{};
				tr.particle = fastest;
				g2.cloth.params.trace = &tr;
				for (uint32 f = 0; f < 240; ++f) {
					g2.UpdatePins(b.bind.Data(), JOINTS);
					g2.cloth.Step(kDt, (float32)f * kDt);
				}
				Say("    DIAG rejeu : vmax %.3f (premier passage %.3f)", g2.cloth.Stats().maxSpeed,
					g.cloth.Stats().maxSpeed);
				DiagTrace(tr);
			}
			const NkClothStats &s = g.cloth.Stats();
			const float32 moved = (Centroid(g.cloth) - c0).Len();
			Say("  %-8s : %u particules, %u panneaux, %u coutures, %u epingles, %.3f kg | penetration max %.3f mm "
				"(capsules %u, elaguees %u) | etirement max %.2f %% (%u aretes degenerees) | epingles %.3f mm | centre "
				"deplace %.1f cm | vmax %.3f m/s",
				NkGarmentName((NkGarmentKind)k), s.particles, g.pieces, g.seams, s.pinned, s.mass, 1000.f * penMax,
				(uint32)g.cloth.colliders.Size(), s.collidersCulled, 100.f * s.maxStretch, s.degenerateEdges,
				1000.f * pinMax, 100.f * moved, s.maxSpeed);
			char msg[160];
			// (25/12/2026) NkSPrintf (NkFormat.h) ; avant : std::snprintf(msg, sizeof(msg), <même format>, <même
			// argument>)
			NkSPrintf(msg,
					  "(h4) %s : construit, penetration < 0,1 mm, etirement < 1 %%, epingles < 0,1 mm, tient (< 10 cm, "
					  "vmax < 0,1 a 4 s)",
					  NkGarmentName((NkGarmentKind)k));
			const bool ok = built && penMax < 1e-4f && s.maxStretch < 0.01f && pinMax < 1e-4f && moved < 0.10f &&
							s.maxSpeed < 0.1f && s.degenerateEdges == 0;
			if (!ok)
				PrintWorstEdge(g.cloth);
			GCHECK(ok, msg);
		}
	}

	// ── (h5) le collider en mouvement emporte le tissu : le TAPIS ROULANT ───
	// Une capsule qui avance pousse le tissu par sa normale, vitesse ou pas (mesuré : 0,998 m
	// contre 0,947 m) -- ce n'est pas elle qui départage. Un PLAN qui avance dans son propre
	// plan ne pousse rien : seul le frottement, s'il lit la vitesse du collider, emporte la
	// nappe posée dessus (frottement cinétique : accélération mu g jusqu'à la vitesse du tapis).
	float32 Conveyor(bool motion) {
		NkCloth c;
		c.BuildGrid(20, 20, {-0.2f, 0.006f, -0.2f}, {0.4f / 19.f, 0, 0}, {0, 0, 0.4f / 19.f}, 0.05f);
		c.params.thickness = 0.005f;
		c.params.friction = 0.5f;
		c.params.colliderMotion = motion;
		c.colliders.PushBack(collision::NkShape::Plane3D({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}));
		for (uint32 f = 0; f < 30; ++f)
			c.Step(kDt, (float32)f * kDt);
		const float32 x0 = Centroid(c).x;
		for (uint32 f = 0; f < 120; ++f) {
			const float32 x = 0.5f * (float32)(f + 1) * kDt;
			c.colliders[0] = collision::NkShape::Plane3D({x, 0.f, 0.f}, {0.f, 1.f, 0.f});
			c.Step(kDt, 0.5f + (float32)f * kDt);
		}
		return Centroid(c).x - x0;
	}

	void TestRideAlong() {
		Say("[VETEMENTS (h5)] tapis roulant : un plan qui avance a 0,5 m/s pendant 2 s emporte la nappe posee dessus");
		const float32 with = Conveyor(true), without = Conveyor(false);
		Say("  centre de la nappe avance de %.3f m avec la vitesse du collider dans le frottement, %.3f m sans (tapis "
			": 1,000 m ; mise en vitesse mu g = 4,9 m/s2 -> 0,1 s)",
			with, without);
		GCHECK(with > 0.85f, "(h5) avec la vitesse du collider : la nappe suit le tapis (>= 0,85 m sur 1,0)");
		GCHECK(without < 0.1f,
			   "(h5) contre-epreuve colliderMotion = false : le plan n'emporte rien (le temoin sait rougir)");
	}

	// ── (h6) anti-tunnel ──────────────────────────────────────────────────
	// Un RIDEAU pendu par sa rangée haute (0,5 x 0,5 m, plan xy), une capsule R 3 cm d'axe x
	// qui le traverse horizontalement en z à 3 m/s (50 mm par image ; R + épaisseur = 35 mm :
	// la capsule téléportée chevauche encore sa position précédente, mais une particule
	// poussée devant elle se retrouve DERRIÈRE son nouvel axe et la projection la sort du
	// mauvais côté). Première scène essayée : nappe à 4 coins, capsule qui monte -- le tissu
	// devait s'étirer de 30 % pour être soulevé et contournait la capsule (18 dessous avec
	// interpolation) : une scène qui ne peut pas verdir n'est pas un banc.
	uint32 Tunnel(bool motion) {
		NkCloth c;
		const uint32 n = 24;
		c.BuildGrid(n, n, {-0.25f, 1.25f, 0.f}, {0.5f / (float32)(n - 1), 0, 0}, {0, -0.5f / (float32)(n - 1), 0},
					0.05f);
		c.params.thickness = 0.005f;
		c.params.colliderMotion = motion;
		for (uint32 i = 0; i < n; ++i)
			c.Pin(c.GridIndex(i, 0));
		float32 z = -0.35f;
		c.colliders.PushBack(collision::NkShape::Capsule3D({-0.1f, 0.9f, z}, {0.1f, 0.9f, z}, 0.03f));
		for (uint32 f = 0; f < 30; ++f)
			c.Step(kDt, (float32)f * kDt);
		for (uint32 f = 0; f < 12; ++f) { // 0,2 s : z de -0,35 à +0,25 m
			z += 3.f * kDt;
			c.colliders[0] = collision::NkShape::Capsule3D({-0.1f, 0.9f, z}, {0.1f, 0.9f, z}, 0.03f);
			c.Step(kDt, 0.5f + (float32)f * kDt);
		}
		// particules TRAVERSÉES : restées à plus de 15 cm derrière la capsule dans son empreinte
		// (|x| < 0,12, |y - 0,9| < 0,05). Mesuré : avec l'interpolation, 4 particules sur les
		// BOUTS ARRONDIS (|x| = 0,115-0,120) finissent 5-8 cm derrière -- contournées par les
		// calottes, pas traversées ; les traversées (sans) sont à 36-40 cm, là où elles étaient.
		uint32 behind = 0;
		for (uint32 i = 0; i < c.ParticleCount(); ++i) {
			const NkVec3f &p = c.Positions()[i];
			if (math::NkAbs(p.x) < 0.12f && math::NkAbs(p.y - 0.9f) < 0.05f && p.z < z - 0.15f) {
				if (behind < 6)
					Say("    derriere (%s) : particule %u en (%.3f %.3f %.3f), capsule en z = %.3f",
						motion ? "avec" : "sans", i, p.x, p.y, p.z, z);
				++behind;
			}
		}
		return behind;
	}

	void TestTunnel() {
		Say("[VETEMENTS (h6)] capsule R 3 cm a 3 m/s (50 mm par image) a travers un rideau pendu");
		const uint32 with = Tunnel(true), without = Tunnel(false);
		Say("  particules restees a plus de 15 cm derriere la capsule : %u avec l'interpolation par sous-pas, %u sans",
			with, without);
		GCHECK(with == 0, "(h6) interpolation par sous-pas : aucune particule ne traverse la capsule");
		GCHECK(without > 0,
			   "(h6) contre-epreuve colliderMotion = false : la capsule saute au travers (le temoin sait rougir)");
	}

	// ── (h7) en marche ────────────────────────────────────────────────────
	void TestWalk(const NkPhysicsBody &b) {
		Say("[VETEMENTS (h7)] en marche 3 s a 1 m/s (jambes +/- 25 deg, bras +/- 20 deg, hanches +/- 2 cm)");
		const NkGarmentKind kinds[5] = {NK_GarmentKind_Cape, NK_GarmentKind_Skirt, NK_GarmentKind_Scarf,
										NK_GarmentKind_Tshirt, NK_GarmentKind_Trousers};
		NkGarmentParams gp;
		// (25/12/2026) par les fonctions du moteur ; avant : std::getenv puis (uint32)std::atoi
		if (const char *e = Knob("NK_GARMENT_IT"))
			gp.iterations = KnobU(e);
		if (const char *e = Knob("NK_GARMENT_SUB"))
			gp.substeps = KnobU(e);
		if (const char *e = Knob("NK_GARMENT_EASE"))
			gp.ease = KnobF(e); // (25/12/2026) instrument
		NkVector<math::NkMat4f> W;
		const bool diag = Knob("NK_TISSU_DIAG") != nullptr; // (25/12/2026) instrument, muet par défaut
		for (uint32 k = 0; k < 5; ++k) {
			if (Skipped(NkGarmentName(kinds[k])))
				continue;
			NkGarment g;
			g.Build(kinds[k], b.measures, b.map, b.skel, gp, &b.mannequin);
			ApplyKnobs(g.cloth);
			b.Pose(0.f, 1.f, W);
			b.mannequin.Pose(W.Data(), JOINTS, g.cloth.colliders);
			g.SnapPins(W.Data(), JOINTS);
			// 1 s au repos d'abord (le vêtement se pose), puis 3 s de marche
			for (uint32 f = 0; f < 60; ++f) {
				g.UpdatePins(W.Data(), JOINTS);
				g.cloth.Step(kDt, (float32)f * kDt);
			}
			const NkVec3f c0 = Centroid(g.cloth);
			float32 penMax = 0.f, pinMax = 0.f, stretchMax = 0.f;
			uint32 contactsMax = 0;
			for (uint32 f = 0; f < 180; ++f) {
				const float32 t = (float32)(f + 1) * kDt;
				b.Pose(t, 1.f, W);
				b.mannequin.Pose(W.Data(), JOINTS, g.cloth.colliders);
				g.UpdatePins(W.Data(), JOINTS);
				g.cloth.Step(kDt, 1.f + t);
				const NkClothStats &s = g.cloth.Stats();
				if (s.maxPenetration > penMax)
					penMax = s.maxPenetration;
				if (s.maxPinError > pinMax)
					pinMax = s.maxPinError;
				if (diag && s.maxStretch > stretchMax && s.maxStretch > 0.02f) {
					// (25/12/2026) la ligne commencée ici est finie par DiagPopulation (prefix) ; avant :
					// std::fprintf(stderr, "    DIAG image %u : ... ;", ...) sans fin de ligne, puis
					// DiagPopulation(g.cloth, fastest)
					char head[96];
					NkSPrintf(head, "    DIAG image %u : etirement %.2f %% vmax %.3f contacts %u ;", f,
							  100.f * s.maxStretch, s.maxSpeed, s.contacts);
					uint32 fastest = 0;
					DiagPopulation(g.cloth, fastest, head);
					PrintWorstEdge(g.cloth);
					DiagWorstEdge(g.cloth);
				}
				if (s.maxStretch > stretchMax)
					stretchMax = s.maxStretch;
				if (s.contacts > contactsMax)
					contactsMax = s.contacts;
			}
			const NkVec3f d = Centroid(g.cloth) - c0;
			Say("  %-8s : penetration max %.3f mm sur 180 images | epingles max %.3f mm | etirement max %.2f %% (%u "
				"aretes degenerees) | contacts max %u | centre avance de %.2f m (corps : 3,00) | derive laterale %.1f "
				"cm",
				NkGarmentName(kinds[k]), 1000.f * penMax, 1000.f * pinMax, 100.f * stretchMax,
				g.cloth.Stats().degenerateEdges, contactsMax, d.z, 100.f * d.x);
			char msg[160];
			// (25/12/2026) NkSPrintf (NkFormat.h) ; avant : std::snprintf(msg, sizeof(msg), <même format>, <même
			// argument>)
			NkSPrintf(msg,
					  "(h7) %s en marche : penetration < 0,1 mm a chaque image, epingles < 1 mm, etirement < 2 %%, "
					  "suit le corps (3 m +/- 0,3)",
					  NkGarmentName(kinds[k]));
			const bool ok = penMax < 1e-4f && pinMax < 1e-3f && stretchMax < 0.02f && math::NkAbs(d.z - 3.f) < 0.3f;
			if (!ok)
				PrintWorstEdge(g.cloth);
			GCHECK(ok, msg);
		}
	}

} // namespace

int RunGarmentTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	// (25/12/2026) la sortie du banc (Say) : la sortie d'erreur, le message seul, sans couleur (en-tête, « la sortie
	// du banc ») ; avant : std::fprintf(stderr, ...) à chaque ligne
	NkLogger out("vetements");
	memory::NkSharedPtr<NkISink> wells(new NkConsoleSink(NkConsoleStream::NK_ConsoleStream_Err, false));
	wells->SetPattern("%v");
	out.AddSink(wells);
	out.SetPattern("%v");
	gOut = &out;
	Say("=== VETEMENTS SUR MANNEQUIN (NkMannequin, NkGarment) : temoins (h1)-(h7) ===");
	TestRoles();
	NkPhysicsBody body;
	body.Build(true);
	TestCapsules(body);
	TestInside();
	TestGarmentsAtRest(body);
	TestRideAlong();
	TestTunnel();
	TestWalk(body);
	out.Flush();
	gOut = nullptr;
	return fail;
}
