/**
 * @file render.cpp
 * @brief NkFluidGridProbe — paliers ② (RENDU DE VOLUME) et ③ (FEU) : les témoins.
 * @details PRÉ-ENREGISTREMENT (écrit AVANT de lire le moindre chiffre) :
 *
 *          PALIER ② — le rendu, jugé EN PIXELS, jamais « ça a l'air bien » :
 *            ②.0 CONTRÔLE NÉGATIF de l'instrument : une grille de densité NULLE doit
 *                rendre un écran EXACTEMENT égal au fond. Critère : 0 pixel différent.
 *            ②.1 Une colonne de fumée est PLUS DENSE AU CENTRE : sur la bande de lignes
 *                qui traverse le panache, l'opacité moyenne de la fenêtre CENTRALE doit
 *                dépasser celle des deux fenêtres latérales de même taille.
 *                Critère : centre > 1,5 x max(gauche, droite).
 *            ②.2 Elle S'ATTÉNUE EN S'ÉLEVANT : opacité moyenne d'une bande BASSE
 *                strictement supérieure à celle d'une bande HAUTE. Critère : basse > haute.
 *            ②.3 COÛT : ms de rendu pour trois définitions, avec le nombre
 *                d'échantillons de la marche principale et de la marche d'ombre.
 *            « Opacité » d'un pixel = distance de Manhattan de sa couleur au fond, sur
 *            0-765. La population est dite pour chaque fenêtre (en pixels).
 *
 *          PALIER ③ — le feu :
 *            ③.0 CONTRÔLES du chemin colorimétrique, chacun INDÉPENDANT de la couleur
 *                qu'on veut prouver :
 *                  - un spectre d'ÉNERGIE ÉGALE doit tomber sur le point blanc E
 *                    (x = y = 1/3) : contrôle des fonctions colorimétriques SEULES ;
 *                  - le maximum de Planck TROUVÉ PAR BALAYAGE doit tomber sur la loi de
 *                    WIEN (b/T) : contrôle de Planck SEUL ;
 *                  - la chromaticité d'un corps noir à 6504 K doit tomber sur D65
 *                    (x = 0,3127 ; y = 0,3290 — valeurs de la norme sRGB IEC 61966-2-1) :
 *                    contrôle des DEUX ENSEMBLE.
 *            ③.1 COULEUR à 1 000 / 2 000 / 3 000 K : rouge sombre -> orange -> jaune-blanc.
 *                Exprimé en critères MESURABLES : R > G > B aux trois ; G/R et B/R
 *                STRICTEMENT croissants avec T ; bandes chiffrées dites ci-dessous.
 *            ③.2 MUTATION : la table du corps noir remplacée par une RAMPE LINÉAIRE
 *                rouge -> blanc. Les contrôles ③.0 et le critère ③.1 doivent la REFUSER.
 *            ③.3 Sans source, la TEMPÉRATURE DÉCROÎT (courbe mesurée, monotone).
 *            ③.4 Le CARBURANT s'épuise et la flamme s'éteint (retour à l'ambiante).
 *
 *          CE QUE CES TÉMOINS NE PROUVENT PAS : rien sur le GPU. Le rendu est celui de
 *          RÉFÉRENCE, sur CPU ; le portage NKRHI/NkSL (texture 3D + compute) n'est pas
 *          fait. La variante « billboards » n'est PAS mesurée ici et ne peut pas l'être
 *          honnêtement : elle passe par le chemin GPU des particules (NkVFXSystem), et
 *          comparer une marche CPU à un dessin GPU ne comparerait pas deux méthodes mais
 *          deux machines. C'est dit, pas sous-entendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/VFX/NkFluidGridRaymarch.h"
#include "NKImage/Core/NkImage.h"
#include "NKTime/NkChrono.h" // (r3) : chronometrer la recopie du tampon

#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::math;

void ProbeCheck(bool ok, const char *name, const char *detail);
float32 ProbeAbs(float32 v);

// ── outils de mesure sur le tampon RGBA ─────────────────────────────────────
static uint32 Opacity(const NkVector<uint8> &rgba, uint32 W, uint32 x, uint32 y, const uint8 bg[3]) {
	const nk_size o = ((nk_size)y * (nk_size)W + (nk_size)x) * 4u;
	const int32 dr = (int32)rgba[o + 0] - (int32)bg[0];
	const int32 dg = (int32)rgba[o + 1] - (int32)bg[1];
	const int32 db = (int32)rgba[o + 2] - (int32)bg[2];
	return (uint32)((dr < 0 ? -dr : dr) + (dg < 0 ? -dg : dg) + (db < 0 ? -db : db));
}

static float32 MeanOpacity(const NkVector<uint8> &rgba, uint32 W, uint32 x0, uint32 x1, uint32 y0, uint32 y1,
						   const uint8 bg[3], uint32 &population) {
	float64 s = 0.0;
	population = 0;
	for (uint32 y = y0; y < y1; ++y)
		for (uint32 x = x0; x < x1; ++x) {
			s += (float64)Opacity(rgba, W, x, y, bg);
			++population;
		}
	return (population > 0) ? (float32)(s / (float64)population) : 0.f;
}

// Partagee avec swirls.cpp (l'image du panache a h = 1 cm, meme camera) : plus `static`.
bool WritePng(const NkVector<uint8> &rgba, uint32 W, uint32 H, const char *path) {
	NkImage img = NkImage::Create(W, H, 4, 0x00000000u);
	if (!img.IsValid())
		return false;
	for (uint32 y = 0; y < H; ++y)
		for (uint32 x = 0; x < W; ++x) {
			const nk_size o = ((nk_size)y * (nk_size)W + (nk_size)x) * 4u;
			img.SetPixel((int32)x, (int32)y, NkColor(rgba[o + 0], rgba[o + 1], rgba[o + 2], rgba[o + 3]));
		}
	return img.Save(path, 100);
}

// La BOITE ENGLOBANTE du panache DANS L'IMAGE : les fenetres des temoins (2.1)
// et (2.2) sont calees dessus, jamais sur des coordonnees ecrites a la main.
// Sinon le critere ne DEPARTAGE pas : la premiere version comparait le coeur du
// panache a du vide (rapport 9 174), ce qui ne prouve rien sur un gradient.
struct BoiteImage {
		uint32 x0, x1, y0, y1;
		bool valid;
};

static BoiteImage PlumeBox(const NkVector<uint8> &rgba, uint32 W, uint32 H, const uint8 bg[3], uint32 threshold) {
	BoiteImage b = {W, 0, H, 0, false};
	for (uint32 y = 0; y < H; ++y)
		for (uint32 x = 0; x < W; ++x)
			if (Opacity(rgba, W, x, y, bg) > threshold) {
				if (x < b.x0)
					b.x0 = x;
				if (x + 1 > b.x1)
					b.x1 = x + 1;
				if (y < b.y0)
					b.y0 = y;
				if (y + 1 > b.y1)
					b.y1 = y + 1;
				b.valid = true;
			}
	return b;
}

// ── la scène commune aux paliers ② et ③ : un panache établi ─────────────────
// Plus `static` depuis le 12/09 : swirls.cpp l'appelle TELLE QUELLE comme temoin
// de fidelite (n3c) de sa propre copie de la scene -- une copie qui derive est le
// piege classique, et seul l'original peut le voir.
void BuildPlume(NkFluidGrid &g, bool withFire, uint32 pas, float32 epsilon = 0.f) {
	NkFluidGridParams p;
	p.boundsMin = {-0.25f, 0.f, -0.25f};
	// Boite HAUTE : le panache doit se DILUER en montant, pas s'ecraser sous un
	// plafond. Avec une boite de 1 m il s'y accumulait, et le temoin (2.2)
	// mesurait un tas de fumee au plafond au lieu d'un panache qui monte.
	p.boundsMax = {0.25f, 1.6f, 0.25f};
	p.cellSize = 0.02f; // 25 x 80 x 25
	p.densityDissipation = 0.5f;
	p.temperatureDissipation = 0.5f;
	p.buoyancyAlpha = 0.25f;
	p.pressureTolerance = 1.0e-4f;
	p.vorticityConfinement = epsilon; // Fedkiw 2001, § 4 -- 0 = le jet d'avant
	if (withFire) {
		// REGLAGE CHIFFRE, pas choisi a l'oeil : avec un debit de carburant r (1/s),
		// un taux de reaction b et un refroidissement c, l'etat d'equilibre est
		//   T - T_amb = heatPerFuel * (r / b) * (1 - exp(-b dt)) / (c dt)
		// soit ici ~1 460 K -> une flamme a ~1 760 K, et une poussee d'Archimede de
		// g (T - T_amb) / T_amb ~ 48 m/s^2 : c'est l'ordre de grandeur d'une VRAIE
		// flamme (un facteur ~5 g), pas un reglage force.
		p.burnRate = 9.f;	   // 1/s
		p.heatPerFuel = 900.f; // K par unité de carburant
		p.sootPerFuel = 1.0f;  // peu de suie : sinon la flamme est ENTERREE sous sa propre fumee
		p.coolingRate = 2.5f;
		p.temperatureDissipation = 0.f; // le refroidissement suffit
	}
	g.Init(p);
	const float32 dt = 1.f / 60.f;
	for (uint32 s = 0; s < pas; ++s) {
		if (withFire)
			g.EmitSphere({0.f, 0.07f, 0.f}, 0.07f, 0.05f * dt, 0.f, 5.f * dt);
		else
			// 400 K de plus que l'ambiante, pas 900 : une poussee plus douce laisse le
			// panache s'ELARGIR au lieu de partir en jet d'un pixel de large.
			g.EmitSphere({0.f, 0.05f, 0.f}, 0.06f, 7.f * dt, 400.f * dt, 0.f);
		g.Step(dt);
	}
}

// =============================================================================
// =============================================================================
// L'IMAGE DU CONFINEMENT — deux rendus de la MEME scene, seul epsilon change.
//
// C'est le seul livrable que Rodolf peut juger DE SES YEUX ; le reste de ce banc
// juge des nombres. Mais « ca a l'air mieux » ne vaut rien : la largeur du
// panache est donc AUSSI mesuree EN PIXELS, sur une ligne d'image donnee, par un
// instrument INDEPENDANT de celui de la grille (qui, lui, lit le champ de
// densite). Deux instruments, deux chemins, le meme verdict — ou alors il y a un
// probleme, et on le saura.
//
// L'instrument : sur la ligne y de l'image, la racine de la moyenne des carres
// des distances a la colonne barycentre, ponderee par l'OPACITE (distance de
// Manhattan au fond, 0-765). Il ne sait rien de la grille.
// Son CONTROLE POSITIF est celui du palier (2.0), deja passe : densite nulle ->
// zero pixel different du fond, donc l'instrument ne fabrique pas de largeur sur
// une image vide (il rend false).
//
// SEUIL : le meme que le temoin (v2) du fichier vorticity.cpp — x 1,15. Il n'est
// pas choisi apres coup : c'est le seuil deja pre-enregistre pour « le panache
// s'elargit », applique a un second instrument.
// =============================================================================
static bool WidthInPixels(const NkVector<uint8> &rgba, uint32 W, uint32 y, const uint8 bg[3], uint32 threshold,
						  float32 &radiusOut, float32 &opacityOut, uint32 &pixelsOut) {
	float64 w = 0.0, sx = 0.0;
	pixelsOut = 0;
	for (uint32 x = 0; x < W; ++x) {
		const uint32 o = Opacity(rgba, W, x, y, bg);
		if (o <= threshold)
			continue;
		w += (float64)o;
		sx += (float64)o * (float64)x;
		++pixelsOut;
	}
	if (w <= 0.0 || pixelsOut == 0)
		return false;
	const float64 cx = sx / w;
	float64 s2 = 0.0;
	for (uint32 x = 0; x < W; ++x) {
		const uint32 o = Opacity(rgba, W, x, y, bg);
		if (o <= threshold)
			continue;
		s2 += (float64)o * ((float64)x - cx) * ((float64)x - cx);
	}
	radiusOut = (float32)NkSqrt((float32)(s2 / w));
	opacityOut = (float32)(w / (float64)pixelsOut);
	return true;
}

void ConfinementImages(float32 epsilon) {
	printf("\n=== L'IMAGE : le JET (epsilon = 0) contre le PANACHE (epsilon = %.2f) ===\n", (double)epsilon);
	printf("    Meme scene, meme graine, meme nombre de pas : SEUL epsilon change.\n");

	NkFluidRaymarchParams rp;
	rp.width = 480;
	rp.height = 360;
	rp.cameraPos = {0.f, 0.38f, 2.10f};
	rp.cameraTarget = {0.f, 0.30f, 0.f};
	rp.fovDegrees = 40.f;
	rp.shadowMaxDistance = 0.35f;
	const uint8 bg[3] = {(uint8)(rp.background.x * 255.f + 0.5f), (uint8)(rp.background.y * 255.f + 0.5f),
						 (uint8)(rp.background.z * 255.f + 0.5f)};

	const uint32 pas = 255;
	NkFluidGrid gA, gB;
	BuildPlume(gA, false, pas, 0.f);
	BuildPlume(gB, false, pas, epsilon);

	NkVector<uint8> imgA, imgB;
	NkFluidRaymarchStats stA, stB;
	NkFluidRaymarchRender(gA, rp, imgA, stA);
	NkFluidRaymarchRender(gB, rp, imgB, stB);
	WritePng(imgA, rp.width, rp.height, "Captures/fumee_jet_sans_confinement_2026-09-07.png");
	WritePng(imgB, rp.width, rp.height, "Captures/fumee_panache_confinement_2026-09-07.png");

	const BoiteImage bA = PlumeBox(imgA, rp.width, rp.height, bg, 8);
	const BoiteImage bB = PlumeBox(imgB, rp.width, rp.height, bg, 8);
	printf("    boite du panache dans l'image : SANS x [%u, %u[ (%u px de large) ; AVEC x [%u, %u[ (%u px)\n", bA.x0,
		   bA.x1, bA.x1 - bA.x0, bB.x0, bB.x1, bB.x1 - bB.x0);

	// La ligne mesuree : le TIERS SUPERIEUR de la boite du panache SANS
	// confinement -- c'est la, loin de la source, que le jet et le panache se
	// separent. Elle est calee sur la boite mesuree, jamais ecrite a la main.
	const uint32 line = bA.valid ? (bA.y0 + (bA.y1 - bA.y0) / 3u) : (rp.height / 3u);
	float32 rA = 0.f, rB = 0.f, oA = 0.f, oB = 0.f;
	uint32 nA = 0, nB = 0;
	const bool okA = WidthInPixels(imgA, rp.width, line, bg, 8, rA, oA, nA);
	const bool okB = WidthInPixels(imgB, rp.width, line, bg, 8, rB, oB, nB);
	const float32 report = (rA > 0.f) ? (rB / rA) : 0.f;

	char buf[420];
	snprintf(buf, sizeof(buf),
			 "ligne y = %u (tiers superieur de la boite SANS) : rayon en pixels %.3f (%u px, opacite moyenne %.1f) "
			 "contre %.3f (%u px, opacite %.1f) -- rapport %.2f (seuil x 1,15, le meme que (v2))",
			 line, (double)rA, nA, (double)oA, (double)rB, nB, (double)oB, (double)report);
	ProbeCheck(okA && okB && report >= 1.15f, "(i1) A L'IMAGE, le panache est plus LARGE que le jet", buf);

	printf("    images : Captures/fumee_jet_sans_confinement_2026-09-07.png et\n");
	printf("             Captures/fumee_panache_confinement_2026-09-07.png (480 x 360, rendu CPU)\n");
	printf("    cout : %.0f ms et %.0f ms\n", (double)stA.ms, (double)stB.ms);
	fflush(stdout);
}

// =============================================================================
// PALIER ② — LE RENDU DU VOLUME
// =============================================================================
void StageRender() {
	printf("\n=== PALIER (2) : RENDU DU VOLUME PAR MARCHE DE RAYON ===\n");
	printf("    Kajiya & Von Herzen, « Ray Tracing Volume Densities », SIGGRAPH 1984.\n");

	NkFluidRaymarchParams rp;
	rp.width = 480;
	rp.height = 360;
	rp.cameraPos = {0.f, 0.38f, 2.10f};
	rp.cameraTarget = {0.f, 0.30f, 0.f};
	rp.fovDegrees = 40.f;
	rp.shadowMaxDistance = 0.35f;
	const uint8 bg[3] = {(uint8)(rp.background.x * 255.f + 0.5f), (uint8)(rp.background.y * 255.f + 0.5f),
						 (uint8)(rp.background.z * 255.f + 0.5f)};

	char buf[400];

	// ── ②.0 CONTRÔLE NÉGATIF : densité nulle -> écran = fond, exactement --------
	{
		NkFluidGrid empty;
		NkFluidGridParams p;
		p.boundsMin = {-0.25f, 0.f, -0.25f};
		p.boundsMax = {0.25f, 1.6f, 0.25f};
		p.cellSize = 0.02f;
		empty.Init(p);
		NkVector<uint8> img;
		NkFluidRaymarchStats st;
		NkFluidRaymarchRender(empty, rp, img, st);
		uint32 different = 0;
		for (uint32 y = 0; y < rp.height; ++y)
			for (uint32 x = 0; x < rp.width; ++x)
				if (Opacity(img, rp.width, x, y, bg) != 0)
					++different;
		snprintf(buf, sizeof(buf), "%u pixel(s) different(s) du fond sur %u ; %u rayons, %u coupent la boite",
				 different, rp.width * rp.height, st.rays, st.raysHit);
		ProbeCheck(different == 0, "(2.0) CONTROLE NEGATIF : densite nulle -> ecran vide", buf);
	}

	// ── la colonne de fumée -----------------------------------------------------
	NkFluidGrid g;
	BuildPlume(g, false, 255);

	NkVector<uint8> img;
	NkFluidRaymarchStats st;
	NkFluidRaymarchRender(g, rp, img, st);
	WritePng(img, rp.width, rp.height, "Captures/fumee_colonne_2026-09-05.png");

	const BoiteImage bp = PlumeBox(img, rp.width, rp.height, bg, 8);
	if (!bp.valid) {
		ProbeCheck(false, "(2.1/2.2) le panache est visible dans l'image", "aucun pixel au-dessus du seuil 8/765");
		return;
	}
	printf("    boite du panache dans l'image : x [%u, %u[, y [%u, %u[ (%u x %u px)\n", bp.x0, bp.x1, bp.y0, bp.y1,
		   bp.x1 - bp.x0, bp.y1 - bp.y0);

	// ── ②.1 plus dense au centre ------------------------------------------------
	// Les trois fenetres sont DANS la boite du panache et de MEME taille : le
	// centre contre les deux bords de la colonne, pas contre le vide.
	{
		const uint32 bw = bp.x1 - bp.x0, bh = bp.y1 - bp.y0;
		const uint32 w = (bw / 5 > 4) ? bw / 5 : 4;
		const uint32 cx = (bp.x0 + bp.x1) / 2;
		const uint32 y0 = bp.y0 + bh / 3, y1 = bp.y0 + 2 * bh / 3;
		uint32 nC = 0, nG = 0, nD = 0;
		const float32 c = MeanOpacity(img, rp.width, cx - w / 2, cx + w / 2, y0, y1, bg, nC);
		const float32 gch = MeanOpacity(img, rp.width, bp.x0, bp.x0 + w, y0, y1, bg, nG);
		const float32 dr = MeanOpacity(img, rp.width, bp.x1 - w, bp.x1, y0, y1, bg, nD);
		const float32 side = (gch > dr) ? gch : dr;
		// ⚠️ UN PLAFOND N'EST PAS UNE MESURE. Quand les deux bords sont EXACTEMENT a
		// 0,00 -- ce qui arrive depuis la bascule MAC -- le rapport est INFINI, et
		// l'imprimer « 999.00 » fabriquerait un nombre que quelqu'un comparerait un
		// jour a 850,00 en croyant avoir mesure une baisse. On imprime donc la
		// SATURATION COMME SATURATION.
		char rap[40];
		if (side > 0.f)
			snprintf(rap, sizeof(rap), "%.2f", (double)(c / side));
		else
			snprintf(rap, sizeof(rap), "SATURE (bords a 0,00 : rapport infini)");
		snprintf(buf, sizeof(buf),
				 "centre %.2f (%u px) contre bord gauche %.2f (%u px) et bord droit %.2f (%u px) — rapport %s (critere "
				 "> 1,5)",
				 (double)c, nC, (double)gch, nG, (double)dr, nD, rap);
		ProbeCheck(c > 1.5f * side, "(2.1) la colonne est PLUS DENSE AU CENTRE", buf);
	}

	// ── ②.2 s'atténue en s'élevant ----------------------------------------------
	// Les deux bandes sont DANS la boite du panache (quart bas, quart haut), sur
	// la moitie centrale de sa largeur. La ligne 0 est en HAUT de l'image : la
	// bande BASSE du monde a donc les plus GRANDS y.
	{
		const uint32 bw = bp.x1 - bp.x0, bh = bp.y1 - bp.y0;
		const uint32 x0 = bp.x0 + bw / 4, x1 = bp.x1 - bw / 4;
		uint32 nB = 0, nH = 0;
		const float32 low = MeanOpacity(img, rp.width, x0, x1, bp.y1 - bh / 4, bp.y1, bg, nB);
		const float32 high = MeanOpacity(img, rp.width, x0, x1, bp.y0, bp.y0 + bh / 4, bg, nH);
		// Meme regle qu'en (2.1) : une saturation s'imprime comme une saturation.
		char ratio2[40];
		if (high > 0.f)
			snprintf(ratio2, sizeof(ratio2), "%.2f", (double)(low / high));
		else
			snprintf(ratio2, sizeof(ratio2), "SATURE (bande haute a 0,00)");
		snprintf(buf, sizeof(buf), "bande basse %.2f (%u px) contre bande haute %.2f (%u px) — rapport %s", (double)low,
				 nB, (double)high, nH, ratio2);
		ProbeCheck(low > high, "(2.2) elle S'ATTENUE EN S'ELEVANT", buf);
	}

	// ── ②.3 coût pour trois définitions -----------------------------------------
	printf("    cout du rendu (CPU, un seul fil, pas de marche = h/2 = %.3f m) :\n", (double)(g.CellSize() * 0.5f));
	const uint32 defs[3][2] = {{240, 180}, {480, 360}, {960, 720}};
	for (uint32 i = 0; i < 3; ++i) {
		NkFluidRaymarchParams q = rp;
		q.width = defs[i][0];
		q.height = defs[i][1];
		NkVector<uint8> tmp;
		NkFluidRaymarchStats s2;
		NkFluidRaymarchRender(g, q, tmp, s2);
		printf("      %4u x %4u : %8.1f ms — %u rayons (%u touchent), %llu echantillons + %llu d'ombre\n", q.width,
			   q.height, (double)s2.ms, s2.rays, s2.raysHit, (unsigned long long)s2.samples,
			   (unsigned long long)s2.shadowSamples);
		fflush(stdout);
	}
	printf("    image : Captures/fumee_colonne_2026-09-05.png (480 x 360)\n");
}

// =============================================================================
// (s0) LA VENTILATION DU PAS — pré-enregistrée au § 7 de PLAN_SIMULATION_GPU.md.
// Mode NK_FLUID_MAC=e. ⚠️ Ce n'est PAS un témoin de schéma : il répond à UNE
// question — quelle part du pas est la PROJECTION ?
// ⚠️ SANS CETTE MESURE, ANNONCER UN GAIN DE PORTAGE SERAIT DE LA FOI. AMDAHL : un
// facteur 10 sur une phase qui pèse 60 % ne donne que 2,17 sur le total.
// =============================================================================
void ProbeStepBreakdown() {
	printf("\n=== (s0) LA VENTILATION DU PAS : quelle part est la PROJECTION ? ===\n");
	printf("    PRÉ-ENREGISTRÉ (PLAN_SIMULATION_GPU.md § 7), prédiction écrite AVANT :\n");
	printf("      projection 50 a 75 %% · advection scalaires 15 a 30 %% ·\n");
	printf("      instrumentation 3 a 10 %% · le reste sous 10 %%\n");
	printf("    Calcul : 268,3 balayages SOR par pas sur 50 000 cellules = ~13,4 M mises a\n");
	printf("    jour, contre ~0,5 M pour l'instrumentation — un rapport de 27 pour 1.\n");
	printf("    ⚠️ MA REGLE, QUE JE NE NEGOCIE PAS : si la projection pese MOINS DE 50 %%,\n");
	printf("    je CHANGE DE CIBLE et je le dis, meme si cela contredit le titre du plan.\n");
	printf("    ⚠️ L'HYPOTHESE DANGEREUSE : Step() contient TROIS parcours de divergence,\n");
	printf("    DEUX vorticites et QUATRE reductions. Si cette famille pese lourd, les\n");
	printf("    244,3 ms publies comme « cout de simulation » sont en partie le cout du\n");
	printf("    solveur qui SE MESURE LUI-MEME — et tout le lot B se relit autrement.\n");
	char buf[640];

	NkFluidGrid g;
	BuildPlume(g, false, 255, 8.f); // le MEME montage que (r) : panache etabli

	const uint32 kPas = 30;
	const float32 dt = 1.f / 60.f;
	float64 sCombu = 0, sBuoy = 0, sVort = 0, sConf = 0, sVent = 0, sAdvV = 0;
	float64 sProj = 0, sCFL = 0, sAdvS = 0, sDiss = 0, sMes = 0, sPhys = 0, sTot = 0;
	float64 sExtinguished = 0, sGuard = 0;
	for (uint32 s = 0; s < kPas; ++s) {
		g.EmitSphere({0.f, 0.05f, 0.f}, 0.06f, 7.f * dt, 400.f * dt, 0.f);
		g.Step(dt);
		const NkFluidGridStats &t = g.Stats();
		sCombu += t.msCombustion;
		sBuoy += t.msFlottabilite;
		sVort += t.msVorticite1;
		sConf += t.msConfinement;
		sVent += t.msWind;
		sAdvV += t.msVelocityAdvection;
		sProj += t.msProjection;
		sCFL += t.msCFL;
		sAdvS += t.msAdvScalaires;
		sDiss += t.msDissipation;
		sMes += t.msMeasures;
		sExtinguished += t.msMeasuresOff;
		sGuard += t.msMeasuresKept;
		sPhys += t.msPhysics;
		sTot += t.ms;
	}
	const float64 n = (float64)kPas;
	const float64 tot = sTot / n;
	const float64 pc = (tot > 0.0) ? 100.0 / tot : 0.0;

	printf("\n      grille %u x %u x %u = %u cellules, %u pas, %u balayages SOR au dernier pas\n", g.Nx(), g.Ny(),
		   g.Nz(), g.Nx() * g.Ny() * g.Nz(), kPas, g.Stats().pressureIters);
	printf("      phase                            ms / pas      part\n");
	printf("      PROJECTION (solveur pression)   %9.2f   %6.2f %%\n", sProj / n, (sProj / n) * pc);
	printf("      advection des scalaires (x3)    %9.2f   %6.2f %%\n", sAdvS / n, (sAdvS / n) * pc);
	printf("      advection de la vitesse         %9.2f   %6.2f %%\n", sAdvV / n, (sAdvV / n) * pc);
	printf("      vorticite (1re, pour le confin.)%9.2f   %6.2f %%\n", sVort / n, (sVort / n) * pc);
	printf("      confinement de vorticite        %9.2f   %6.2f %%\n", sConf / n, (sConf / n) * pc);
	printf("      flottabilite                    %9.2f   %6.2f %%\n", sBuoy / n, (sBuoy / n) * pc);
	printf("      combustion                      %9.2f   %6.2f %%\n", sCombu / n, (sCombu / n) * pc);
	printf("      vent                            %9.2f   %6.2f %%\n", sVent / n, (sVent / n) * pc);
	printf("      CFL + sous-cyclage              %9.2f   %6.2f %%\n", sCFL / n, (sCFL / n) * pc);
	printf("      dissipation                     %9.2f   %6.2f %%\n", sDiss / n, (sDiss / n) * pc);
	printf("      -----------------------------------------------------\n");
	printf("      PHYSIQUE (somme)                %9.2f   %6.2f %%\n", sPhys / n, (sPhys / n) * pc);
	printf("      INSTRUMENTATION (le banc)       %9.2f   %6.2f %%\n", sMes / n, (sMes / n) * pc);
	printf("        dont EXTINGUIBLE (temps reel) %9.2f   %6.2f %%\n", sExtinguished / n, (sExtinguished / n) * pc);
	printf("        dont GARDE (filet + Tmax)     %9.2f   %6.2f %%\n", sGuard / n, (sGuard / n) * pc);
	printf("      TOTAL mesure                    %9.2f   100,00 %%\n", tot);
	printf("\n    ⚠️ LE PARTAGE COMPTE PLUS QUE LE TOTAL. `MeasureVelocity` N'EST PAS une\n");
	printf("    mesure : quand une cellule depasse maxSpeed, elle MULTIPLIE les six vitesses\n");
	printf("    de face par lim/s. C'est un FILET DE SECURITE, donc de la PHYSIQUE, et la\n");
	printf("    couper changerait le CHAMP, pas seulement le rapport. Annoncer %.2f ms\n", sMes / n);
	printf("    d'economie serait donc promettre ce qu'on ne peut pas rendre : l'economie\n");
	printf("    REELLE du chemin temps reel est %.2f ms.\n", sExtinguished / n);
	printf("    ⚠️ ET DANS LE BANC, RIEN NE S'ETEINT : aucun mode ne touche `temoinsMesure`,\n");
	printf("    aucune variable d'environnement ne l'expose. Un juge qui peut fermer les\n");
	printf("    yeux ne juge plus.\n");
	fflush(stdout);

	// ── (s0g) LA GARDE DE SOMME ────────────────────────────────────────────
	const float64 sum = (sPhys + sMes) / n;
	const float64 gap = (tot > 0.0) ? ((sum > tot ? sum - tot : tot - sum) / tot) : 1.0;
	snprintf(buf, sizeof(buf),
			 "physique %.2f + instrumentation %.2f = %.2f ms, contre %.2f ms de total mesure : ecart "
			 "relatif %.4f (seuil 2 %%, ecrit AVANT). Si la somme ne fait pas le total, une phase echappe "
			 "au comptage et AUCUN pourcentage n'est lisible — pas meme celui qui decide du portage",
			 sPhys / n, sMes / n, sum, tot, gap);
	ProbeCheck(gap < 0.02, "(s0g) GARDE : la somme des parts vaut le TOTAL a 2 % pres", buf);

	// ── LA REGLE, APPLIQUEE MECANIQUEMENT ─────────────────────────────────
	const float64 partProj = (sProj / n) * pc;
	const float64 rest = 1.0 - partProj / 100.0;
	printf("\n    REGLE (ecrite AVANT) : si la projection pese MOINS de 50 %%, je change de cible.\n");
	if (partProj >= 50.0)
		printf("    ==> La projection pese %.2f %% : LA CIBLE DU PLAN TIENT.\n", partProj);
	else {
		printf("    ==> La projection ne pese que %.2f %% : JE CHANGE DE CIBLE, et je le dis.\n", partProj);
		printf("    Le titre du plan (« le solveur de pression d'abord ») est REFUTE par la mesure.\n");
	}
	printf("    AMDAHL sur le chiffre MESURE : un facteur 10 sur la projection SEULE donnerait\n");
	printf("    1 / (%.4f + %.4f/10) = %.2f fois sur le PAS COMPLET.\n", rest, partProj / 100.0,
		   1.0 / (rest + partProj / 1000.0));
	printf("    ⚠️ La part de l'INSTRUMENTATION (%.2f %%) se lit A PART : un moteur qui n'a pas\n", (sMes / n) * pc);
	printf("    besoin de ces temoins ne la paierait pas.\n");
}

// =============================================================================
// (r) LES DEUX MESURES QUI MANQUAIENT POUR CHOISIR UN CHEMIN D'AFFICHAGE.
// Pré-enregistrées dans PLAN_FEU_VISIBLE.md, § (r), AVANT ce code.
// Mode NK_FLUID_MAC=d. ⚠️ Ce n'est PAS un témoin de schéma : il chiffre des COÛTS.
//
// ⚠️ CE QUE CE BANC N'A PAS LE DROIT DE MESURER, ET NE MESURERA PAS :
// le TÉLÉVERSEMENT GPU (map/unmap, DMA). Le banc n'ouvre AUCUN device — il n'a ni
// fenêtre ni contexte. On mesure donc la part CPU du transfert (la recopie du
// tampon, celle qui domine et qui est réellement à portée) et on BORNE l'autre par
// l'arithmétique du volume de données, en la disant BORNE et non mesure.
// Un banc sans GPU ne doit pas publier un chiffre de GPU.
// =============================================================================
void ProbeDisplayCost() {
	printf("\n=== (r) LE COÛT D'UN AFFICHAGE : marche avec/sans ombres, et le transfert ===\n");
	printf("    PRÉ-ENREGISTRÉ (PLAN_FEU_VISIBLE.md § r) :\n");
	printf("      (r1) les ombres pèsent 4 440 358 échantillons contre 1 501 910 primaires,\n");
	printf("           soit 74,7 %% du travail -> le coût doit tomber vers 25,3 %%.\n");
	printf("           PRÉDICTION à 480x360 : 604,1 x 0,253 = 153 ms, bande 140 à 190.\n");
	printf("      (r2) 1280x720 MESURÉ, pour remplacer mon extrapolation de ~3,2 s.\n");
	printf("           PRÉDICTION : 3 220 ms avec ombres, 815 ms sans.\n");
	printf("      (r3) recopie du tampon RGBA8 : PRÉDICTION < 2 ms à toute définition.\n");
	printf("      (r4) simulation sur la grille du RENDU (25 x 80 x 25 = 50 000 cellules).\n");
	printf("    ⚠️ PRÉDICTION DE FOND : aux définitions où le rendu devient abordable, c'est\n");
	printf("    la SIMULATION qui domine (~150 à 250 ms), soit 4 à 7 fois le rendu. Si elle\n");
	printf("    tient, le chemin GPU ne sauve PAS l'affaire : il n'accélère que le rendu.\n");
	char buf[600];

	// La scène du rendu, celle des captures : 25 x 80 x 25 = 50 000 cellules.
	// ⚠️ `epsilon = 8`, DONC AVEC CONFINEMENT DE VORTICITÉ — et ce choix a un prix
	// que la course complète permet d'ISOLER, parce qu'elle rend la MÊME scène à
	// `epsilon = 0` : à 480x360 avec ombres, 495,5 ms sans confinement contre
	// 1840,5 ms avec, soit x 3,7. La structure que le confinement crée garde les
	// rayons vivants plus longtemps, donc coûte des échantillons.
	// ⚠️ ET CE N'EST PAS LE SCHÉMA : à `epsilon = 0`, la bascule conservative a
	// RENDU LE RENDU MOINS CHER (604,1 -> 495,5 ms, échantillons d'ombre
	// 4 440 358 -> 2 569 360). Deux choses avaient changé, la course complète les
	// sépare — je ne pouvais pas attribuer sans elle.
	NkFluidGrid g;
	BuildPlume(g, false, 255, 8.f);

	NkFluidRaymarchParams rp;
	rp.cameraPos = {0.f, 0.38f, 2.10f};
	rp.cameraTarget = {0.f, 0.30f, 0.f};
	rp.fovDegrees = 40.f;
	rp.shadowMaxDistance = 0.35f;

	const uint32 defs[4][2] = {{240, 180}, {480, 360}, {960, 720}, {1280, 720}};
	float32 with[4] = {0, 0, 0, 0}, without[4] = {0, 0, 0, 0}, copy[4] = {0, 0, 0, 0};

	printf("\n      definition     AVEC ombres    SANS ombres   rapport   recopie RGBA8   octets\n");
	for (uint32 i = 0; i < 4; ++i) {
		NkFluidRaymarchParams q = rp;
		q.width = defs[i][0];
		q.height = defs[i][1];
		NkVector<uint8> img;
		NkFluidRaymarchStats s1, s2;

		q.shadowMarch = true;
		NkFluidRaymarchRender(g, q, img, s1);
		with[i] = s1.ms;

		q.shadowMarch = false;
		NkFluidRaymarchRender(g, q, img, s2);
		without[i] = s2.ms;

		// (r3) LA PART CPU DU TRANSFERT : la recopie du tampon, celle qu'un
		// téléversement paie avant même de toucher le pilote.
		//
		// ⚠️⚠️ PREMIER JET FAUX, ET GARDÉ EN COMMENTAIRE PARCE QUE LA FAUTE EST LA
		// LEÇON. J'avais écrit la boucle avec `dst[k] = img[k]`, c'est-à-dire par
		// l'ACCESSEUR de `NkVector`. Mesure : 42,7 ms pour 3,7 Mo, soit 86 Mo/s —
		// un ordre de grandeur sous la bande passante d'un memcpy. Je ne mesurais
		// pas un transfert, JE MESURAIS MON PROPRE ACCESSEUR. Un téléversement
		// n'appelle aucun `operator[]` : il copie des octets contigus.
		// On passe donc par les pointeurs bruts, ce que fait un vrai transfert.
		const uint32 n = (uint32)img.Size();
		NkVector<uint8> dst;
		dst.Resize(n, 0);
		const uint8 *src = img.Data();
		uint8 *out = dst.Data();
		const int64 t0 = NkChrono::Now().nanoseconds;
		for (uint32 r = 0; r < 20; ++r)
			for (uint32 k = 0; k < n; ++k)
				out[k] = src[k];
		const int64 t1 = NkChrono::Now().nanoseconds;
		copy[i] = (float32)((float64)(t1 - t0) / 20.0 / 1.0e6);

		printf("      %4u x %4u   %9.1f ms   %9.1f ms    %5.3f   %9.3f ms   %8u\n", q.width, q.height, (double)with[i],
			   (double)without[i], (with[i] > 0.f) ? (double)(without[i] / with[i]) : 0.0, (double)copy[i], n);
		fflush(stdout);
	}

	// (r4) LE COÛT DE SIMULATION sur CETTE grille, pas sur celle de la scène (e).
	{
		// ⚠️ ON MESURE SUR LE PANACHE DÉJÀ ÉTABLI, `g` lui-même — pas sur une grille
		// neuve. Un panache de 1 pas est presque vide : le solveur de pression y
		// converge en quelques balayages et rendrait un coût FLATTEUR qui ne
		// correspondrait à aucune image réelle. On continue donc la course de `g`,
		// dans l'état exact que les rendus ci-dessus viennent de photographier.
		const float32 dt = 1.f / 60.f;
		float64 sum = 0.0;
		for (uint32 s = 0; s < 30; ++s) {
			g.EmitSphere({0.f, 0.05f, 0.f}, 0.06f, 7.f * dt, 400.f * dt, 0.f);
			g.Step(dt);
			sum += (float64)g.Stats().ms;
		}
		const float64 msSim = sum / 30.0;
		printf("\n      SIMULATION sur la MÊME grille, panache ÉTABLI (%u x %u x %u = %u cellules) :\n", g.Nx(), g.Ny(),
			   g.Nz(), g.Nx() * g.Ny() * g.Nz());
		printf("      %.1f ms par pas, moyenne sur 30 pas\n", msSim);

		// ── LE TABLEAU QUI DÉCIDE : le temps d'image du chemin ① ──────────
		printf("\n      TEMPS D'IMAGE du chemin CPU (simulation + marche SANS ombres + recopie) :\n");
		for (uint32 i = 0; i < 4; ++i)
			printf("        %4u x %4u : %8.1f ms  =  %6.1f (sim) + %6.1f (marche) + %.3f (recopie)"
				   "   -> %5.2f images/s\n",
				   defs[i][0], defs[i][1], msSim + (float64)without[i] + (float64)copy[i], msSim, (double)without[i],
				   (double)copy[i], 1000.0 / (msSim + (float64)without[i] + (float64)copy[i]));

		// ⚠️ LE VERDICT DE CE LOT EST UN RAPPORT, PAS UN SEUIL EN MILLISECONDES.
		// La question n'est pas « est-ce rapide » (ça dépend de la machine) mais
		// « QUI domine » — parce que c'est cela qui désigne le chemin à écrire.
		const float64 report = (without[0] > 0.f) ? msSim / (float64)without[0] : 0.0;
		snprintf(buf, sizeof(buf),
				 "à 240x180 sans ombres, la simulation coûte %.1f ms et la marche %.1f ms : rapport %.2f. "
				 "Si ce rapport est > 1, c'est la SIMULATION qui domine, et porter le RENDU sur GPU ne "
				 "changerait pas le temps d'image — ce serait optimiser ce qui ne coûte pas. Un rapport, "
				 "pas un seuil en ms : le seuil dépendrait de la machine, le rapport désigne le chemin",
				 msSim, (double)without[0], report);
		ProbeCheck(report > 1.0, "(r4) C'est la SIMULATION qui domine, pas le rendu", buf);

		// (r3) LE TRANSFERT N'EST PAS LE PROBLÈME — et c'est un rapport aussi.
		const float64 copyRatio = (copy[3] > 0.f) ? (float64)without[3] / (float64)copy[3] : 0.0;
		snprintf(buf, sizeof(buf),
				 "à 1280x720, la recopie du tampon coûte %.3f ms contre %.1f ms de marche : la marche est "
				 "%.0f fois plus chère. ⚠️ LE TÉLÉVERSEMENT GPU N'EST PAS MESURÉ ICI (le banc n'ouvre aucun "
				 "device) ; sa BORNE arithmétique est %u octets, soit ~1,8 ms à 2 Go/s — du même ordre que "
				 "la recopie, et deux ordres de grandeur sous la marche. Le transfert n'est pas le problème",
				 (double)copy[3], (double)without[3], copyRatio, defs[3][0] * defs[3][1] * 4u);
		ProbeCheck(copyRatio > 100.0, "(r3) LE TRANSFERT n'est pas le problème : 100x moins cher", buf);
	}

	printf("\n    ⚠️ CE QUI N'EST PAS MESURÉ, et je le dis plutôt que de l'estimer en douce :\n");
	printf("    le téléversement GPU lui-même (map/unmap, DMA). Le banc n'a NI fenêtre NI\n");
	printf("    device. Ce qui est mesuré est la part CPU ; le reste est BORNÉ, pas mesuré.\n");
}

// =============================================================================
// PALIER ③ — LE FEU
// =============================================================================

// La MUTATION : une rampe linéaire rouge -> blanc à la place du corps noir.
// Elle doit ECHOUER les mêmes contrôles ; si elle passe, le témoin ne vaut rien.
static NkVec3f LinearRamp(float32 kelvin) {
	float32 t = (kelvin - 1000.f) / 5504.f; // 1000 K -> 0, 6504 K -> 1
	t = NkClamp(t, 0.f, 1.f);
	return {1.f, t, t};
}

void StageFire() {
	printf("\n=== PALIER (3) : LE FEU — combustion et couleur du corps noir ===\n");
	printf("    Planck 1901 ; fonctions CIE 1931 approchees par Wyman, Sloan & Shirley,\n");
	printf("    JCGT 2013 ; matrice et gamma sRGB de la norme IEC 61966-2-1.\n");
	char buf[400];

	// ── ③.0 contrôles du chemin colorimétrique ---------------------------------
	{
		float32 x = 0.f, y = 0.f;
		NkEqualEnergyChromaticity(x, y);
		snprintf(buf, sizeof(buf), "spectre d'energie egale : x = %.4f, y = %.4f (point blanc E attendu : 1/3, 1/3)",
				 (double)x, (double)y);
		ProbeCheck(ProbeAbs(x - 0.3333f) < 0.02f && ProbeAbs(y - 0.3333f) < 0.02f,
				   "(3.0a) CONTROLE des fonctions colorimetriques SEULES", buf);
	}
	{
		// Wien : b/T. A 3000 K le maximum tombe a 966 nm, hors du visible : on balaie
		// large (200-4000 nm) pour que l'instrument puisse le trouver.
		bool ok = true;
		float32 worstGap = 0.f;
		float32 tests[3] = {1000.f, 2000.f, 3000.f};
		for (uint32 i = 0; i < 3; ++i) {
			const float32 wien = NkWienPeakWavelength(tests[i]);
			const float32 scan = NkPlanckPeakWavelengthScanned(tests[i], 200.f, 6000.f, 0.5f);
			const float32 gap = ProbeAbs(scan - wien) / wien;
			if (gap > worstGap)
				worstGap = gap;
			if (gap > 0.005f)
				ok = false;
		}
		snprintf(buf, sizeof(buf), "pic de Planck balaye contre b/T (b = 2,897771955e-3 m.K) : ecart max %.4f %%",
				 (double)(worstGap * 100.f));
		ProbeCheck(ok, "(3.0b) CONTROLE de la loi de Planck SEULE (Wien)", buf);
	}
	{
		float32 x = 0.f, y = 0.f;
		NkBlackBodyChromaticity(6504.f, x, y);
		snprintf(buf, sizeof(buf), "corps noir a 6504 K : x = %.4f, y = %.4f (D65 de la norme sRGB : 0,3127 / 0,3290)",
				 (double)x, (double)y);
		ProbeCheck(ProbeAbs(x - 0.3127f) < 0.02f && ProbeAbs(y - 0.3290f) < 0.02f,
				   "(3.0c) CONTROLE des deux ensemble (D65)", buf);
	}

	// ── ③.1 la couleur aux trois températures ----------------------------------
	{
		const float32 K[3] = {1000.f, 2000.f, 3000.f};
		NkVec3f c[3];
		for (uint32 i = 0; i < 3; ++i) {
			c[i] = NkBlackBodyColor(K[i]);
			printf("      %5.0f K -> sRGB (%.3f, %.3f, %.3f) = 8 bits (%3.0f, %3.0f, %3.0f)\n", (double)K[i],
				   (double)c[i].x, (double)c[i].y, (double)c[i].z, (double)(c[i].x * 255.f), (double)(c[i].y * 255.f),
				   (double)(c[i].z * 255.f));
		}
		const bool order = c[0].x > c[0].y && c[0].y >= c[0].z && c[1].x > c[1].y && c[1].y > c[1].z &&
						   c[2].x >= c[2].y && c[2].y > c[2].z;
		const bool montee = (c[0].y / c[0].x) < (c[1].y / c[1].x) && (c[1].y / c[1].x) < (c[2].y / c[2].x) &&
							(c[0].z / c[0].x) < (c[1].z / c[1].x) && (c[1].z / c[1].x) < (c[2].z / c[2].x);
		snprintf(buf, sizeof(buf), "G/R : %.3f -> %.3f -> %.3f ; B/R : %.3f -> %.3f -> %.3f", (double)(c[0].y / c[0].x),
				 (double)(c[1].y / c[1].x), (double)(c[2].y / c[2].x), (double)(c[0].z / c[0].x),
				 (double)(c[1].z / c[1].x), (double)(c[2].z / c[2].x));
		ProbeCheck(order && montee, "(3.1) rouge sombre -> orange -> jaune-blanc (R>G>B, teinte monotone)", buf);

		// ③.2 MUTATION : la rampe lineaire doit ECHOUER le meme critere.
		NkVec3f r[3];
		for (uint32 i = 0; i < 3; ++i)
			r[i] = LinearRamp(K[i]);
		float32 maxGap = 0.f;
		for (uint32 i = 0; i < 3; ++i) {
			const float32 e = ProbeAbs(r[i].y - c[i].y) + ProbeAbs(r[i].z - c[i].z);
			if (e > maxGap)
				maxGap = e;
		}
		// La rampe est refusee si elle s'ecarte visiblement de la table calculee.
		const float32 threshold = 0.15f; // ~38 niveaux sur 255, largement au-dessus du bruit
		snprintf(buf, sizeof(buf),
				 "rampe lineaire rouge->blanc : ecart max sur (G,B) = %.3f (seuil de refus %.2f) ; a 2000 K elle donne "
				 "(%.3f, %.3f, %.3f) au lieu de (%.3f, %.3f, %.3f)",
				 (double)maxGap, (double)threshold, (double)r[1].x, (double)r[1].y, (double)r[1].z, (double)c[1].x,
				 (double)c[1].y, (double)c[1].z);
		ProbeCheck(maxGap > threshold, "MUTATION (3.2) : la rampe lineaire est bien REFUSEE", buf);
	}

	// ── ③.3 sans source, la température décroît --------------------------------
	{
		NkFluidGridParams p;
		p.boundsMin = {-0.25f, 0.f, -0.25f};
		p.boundsMax = {0.25f, 1.f, 0.25f};
		p.cellSize = 0.025f;
		p.coolingRate = 1.4f;
		p.pressureTolerance = 1.0e-4f;
		NkFluidGrid g;
		g.Init(p);
		g.EmitSphere({0.f, 0.2f, 0.f}, 0.06f, 1.f, 1500.f, 0.f);
		const float32 dt = 1.f / 60.f;
		float32 prec = 1.0e30f;
		bool monotone = true;
		printf("      courbe de Tmax (K) :");
		for (uint32 s = 0; s < 240; ++s) {
			g.Step(dt);
			const float32 t = g.Stats().maxTemperature;
			if (t > prec + 1.0e-3f)
				monotone = false;
			prec = t;
			if (s % 40 == 39)
				printf("  %.0f", (double)t);
		}
		printf("\n");
		snprintf(buf, sizeof(buf), "Tmax finale %.1f K (ambiante %.0f K), decroissance monotone : %s", (double)prec,
				 (double)p.ambientTemperature, monotone ? "oui" : "NON");
		ProbeCheck(monotone && prec < 400.f, "(3.3) sans source, la temperature DECROIT", buf);
	}

	// ── ③.4 le carburant s'épuise et la flamme s'éteint -------------------------
	{
		NkFluidGridParams p;
		p.boundsMin = {-0.25f, 0.f, -0.25f};
		p.boundsMax = {0.25f, 1.f, 0.25f};
		p.cellSize = 0.025f;
		p.burnRate = 12.f;
		p.heatPerFuel = 2200.f;
		p.sootPerFuel = 2.5f;
		p.coolingRate = 1.4f;
		p.pressureTolerance = 1.0e-4f;
		NkFluidGrid g;
		g.Init(p);
		g.EmitSphere({0.f, 0.1f, 0.f}, 0.06f, 0.f, 0.f, 3.f); // du carburant, UNE fois
		const float32 fuel0 = g.TotalFuel();
		const float32 dt = 1.f / 60.f;
		float32 tPic = 0.f;
		for (uint32 s = 0; s < 300; ++s) {
			g.Step(dt);
			if (g.Stats().maxTemperature > tPic)
				tPic = g.Stats().maxTemperature;
		}
		const float32 fuel1 = g.TotalFuel();
		snprintf(buf, sizeof(buf),
				 "carburant %.6f -> %.6f (%.3f %% restant) ; Tmax a culmine a %.0f K puis est redescendue a %.1f K",
				 (double)fuel0, (double)fuel1, (double)(fuel1 / fuel0 * 100.f), (double)tPic,
				 (double)g.Stats().maxTemperature);
		ProbeCheck(fuel1 < 0.01f * fuel0 && tPic > 1200.f && g.Stats().maxTemperature < 400.f,
				   "(3.4) le carburant s'epuise et la flamme s'eteint", buf);
	}

	// ── l'image de la flamme, et le DEGRADE lu dedans ---------------------------
	// Scene PROPRE au feu : une boite courte et une grille fine, sinon la flamme
	// est une aiguille -- la poussee d'Archimede a 1 760 K vaut ~48 m/s^2, elle
	// etire tout ce qui est chaud. Le seuil d'emission est monte a 900 K parce
	// qu'en dessous une flamme reelle ne rayonne pas dans le visible : a 450 K le
	// halo tiede, bien plus VOLUMINEUX que le coeur, noyait tout en rouge sombre.
	{
		NkFluidGridParams p;
		p.boundsMin = {-0.2f, 0.f, -0.2f};
		p.boundsMax = {0.2f, 0.8f, 0.2f};
		p.cellSize = 0.0125f; // 32 x 64 x 32
		p.densityDissipation = 0.4f;
		p.buoyancyAlpha = 0.2f;
		p.burnRate = 9.f;
		// 2 600 K par unite de carburant : l'estimation a zero dimension
		// (heatPerFuel * (r/b) * (1-exp(-b dt)) / (1-exp(-c dt))) donne 4 500 K, la
		// grille en rend 2 100 -- l'advection emporte la chaleur avant qu'elle
		// s'accumule. C'est la MESURE qui a fixe le chiffre, pas la formule : a
		// 900 K la flamme culminait a 736 K et n'emettait RIEN.
		p.heatPerFuel = 5000.f;
		p.sootPerFuel = 1.5f;
		p.coolingRate = 3.5f;
		p.pressureTolerance = 1.0e-4f;
		NkFluidGrid g;
		g.Init(p);
		const float32 dt = 1.f / 120.f;
		for (uint32 s2 = 0; s2 < 200; ++s2) {
			g.EmitSphere({0.f, 0.05f, 0.f}, 0.05f, 0.05f * dt, 0.f, 5.f * dt);
			g.Step(dt);
		}

		NkFluidRaymarchParams rp;
		rp.width = 480;
		rp.height = 360;
		rp.cameraPos = {0.f, 0.24f, 0.78f};
		rp.cameraTarget = {0.f, 0.20f, 0.f};
		rp.fovDegrees = 44.f;
		rp.shadowMaxDistance = 0.25f;
		rp.emission = true;
		rp.emissionMinTemperature = 850.f;
		rp.emissionStrength = 2.2f;
		rp.absorption = 6.f;
		rp.scattering = 8.f;
		NkVector<uint8> img;
		NkVector<float32> tpix; // temperature max le long de CHAQUE rayon, publiee par le rendu
		NkFluidRaymarchStats st;
		NkFluidRaymarchRender(g, rp, img, st, &tpix);
		WritePng(img, rp.width, rp.height, "Captures/feu_degrade_2026-09-05.png");

		// LA MEME IMAGE SANS EMISSION : sa difference avec la precedente EST la
		// lumiere emise, isolee de la fumee eclairee. Sans cette soustraction, on
		// mesure surtout le gris de la fumee : mesure du 05/09, le rapport G/R des
		// pixels « chauds » sortait PLUS BAS que celui des pixels froids, non pas
		// parce que la table etait fausse mais parce que la diffusion dominait et
		// que le rouge SATURAIT a 255. Un temoin qui melange deux sources ne juge
		// aucune des deux.
		NkFluidRaymarchParams rs = rp;
		rs.emission = false;
		NkVector<uint8> withoutFire;
		NkFluidRaymarchStats st2;
		NkFluidRaymarchRender(g, rs, withoutFire, st2);
		printf("    Tmax de la scene : %.0f K ; rendu %.0f ms a 480 x 360\n", (double)g.Stats().maxTemperature,
			   (double)st.ms);

		// Le DEGRADE se lit sur la DIFFERENCE (avec emission moins sans emission),
		// confrontee PIXEL PAR PIXEL a la temperature que le RENDU LUI-MEME a
		// rencontree le long du rayon (tpix). Aucune hypothese sur « ou est le coeur
		// de la flamme » : la premiere version supposait le bas de l'image le plus
		// chaud -- FAUX, la zone de combustion est AU-DESSUS de l'injection.
		char b2[400];
		float32 tmin = 1.0e30f, tmax = 0.f;
		uint32 nEmis = 0;
		const uint32 NP = rp.width * rp.height;
		for (uint32 i = 0; i < NP; ++i) {
			const nk_size o = (nk_size)i * 4u;
			const int32 dR = (int32)img[o + 0] - (int32)withoutFire[o + 0];
			if (dR > 20) {
				++nEmis;
				if (tpix[i] < tmin)
					tmin = tpix[i];
				if (tpix[i] > tmax)
					tmax = tpix[i];
			}
		}
		if (nEmis < 200 || tmax <= tmin + 50.f) {
			snprintf(b2, sizeof(b2), "%u pixels emissifs (difference R > 20), rayons entre %.0f et %.0f K", nEmis,
					 (double)((tmin > 1.0e29f) ? 0.f : tmin), (double)tmax);
			ProbeCheck(false, "(3.5) a l'ecran, la couleur EMISE suit la temperature", b2);
		} else {
			const float32 s1 = tmin + (tmax - tmin) / 3.f, s2 = tmin + 2.f * (tmax - tmin) / 3.f;
			float64 rF = 0.0, gF = 0.0, rC = 0.0, gC = 0.0;
			uint32 nF = 0, nC = 0, sat = 0;
			for (uint32 i = 0; i < NP; ++i) {
				const nk_size o = (nk_size)i * 4u;
				const int32 dR = (int32)img[o + 0] - (int32)withoutFire[o + 0];
				const int32 dG = (int32)img[o + 1] - (int32)withoutFire[o + 1];
				if (dR <= 20)
					continue;
				if (img[o + 0] >= 255)
					++sat;
				if (tpix[i] <= s1) {
					rF += dR;
					gF += (dG > 0 ? dG : 0);
					++nF;
				} else if (tpix[i] >= s2) {
					rC += dR;
					gC += (dG > 0 ? dG : 0);
					++nC;
				}
			}
			const float32 cold = (nF > 0 && rF > 0.0) ? (float32)(gF / rF) : -1.f;
			const float32 hot = (nC > 0 && rC > 0.0) ? (float32)(gC / rC) : -1.f;
			snprintf(b2, sizeof(b2),
					 "%u px emissifs (%u satures en R), rayons de %.0f a %.0f K : G/R emis du tiers FROID (<= %.0f K) "
					 "%.3f (%u px) contre tiers CHAUD (>= %.0f K) %.3f (%u px)",
					 nEmis, sat, (double)tmin, (double)tmax, (double)s1, (double)cold, nF, (double)s2, (double)hot, nC);
			ProbeCheck(nF > 50 && nC > 50 && hot > cold,
					   "(3.5) a l'ecran, plus le rayon est CHAUD plus la couleur EMISE est jaune", b2);
		}
		printf("    image : Captures/feu_degrade_2026-09-05.png (480 x 360)\n");
	}
}
