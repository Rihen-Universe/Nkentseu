// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRenduRealisteMoteur.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (13/11/2026) L'API du rendu realiste dans le moteur : voir l'en-tete. Chaque calcul est DEPLACE de
// NKCraft/Render/NkRenduRealiste.cpp a l'identique (memes operations, memes types : le temoin au pixel le verifie).
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkRenduRealisteMoteur.h"
#include "NKRenderer/Tools/Realiste/NkArgileReglages.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKMemory/NkUtils.h" // (19/11/2026, trr9) NkMemCompare, NkMemCopy : la memoire du facteur du ciel
#include "NKCore/Text/NkOutput.h" // (18/11/2026) NkPrintfOutput : la ligne [ciel-physique]

namespace nkentseu {
	namespace renderer {

		NkRrEffetAmbiance NkRrEffetDeLAmbiance(const NkAmbiance &ambiance) {
			// NK_AMBIANCE_MUTATION=1 : la contre-epreuve du banc sans fenetre -- le jour, quelle que soit l'ambiance
			// (NKCraft, lui, refuse deja la pose avant d'arriver ici sous la meme variable)
			static const bool mutation = env::GetEnvVar("NK_AMBIANCE_MUTATION") != nullptr;
			const NkAmbiance &a = mutation ? NkAmbianceDe(0) : ambiance;
			NkRrEffetAmbiance r;
			r.soleil[0] = a.soleilAz;
			r.soleil[1] = a.soleilEl > 0.5f ? a.soleilEl : 0.5f;
			r.soleil[2] = a.soleilForce;
			r.turbidite = a.turbidite;
			r.cielAffiche = a.cielAffiche;
			r.ambianceDesc = a.ambianceDesc;
			if (a.soleil) {
				r.descSoleil = true;
				const float32 ds[6] = {a.soleilAz, a.soleilEl, a.soleilLux, a.soleilCoul[0], a.soleilCoul[1], a.soleilCoul[2]};
				for (int32 k = 0; k < 6; ++k)
					r.descSol[k] = ds[k];
			} else {
				// la nuit : ni soleil ni ciel (banc du 13/11 : le ciel « crepuscule » de la description restait clair
				// derriere la vitre, et l'exposition automatique le brulait en blanc)
				r.descSoleil = false;
				r.sansSoleil = true;
				r.sansCiel = true;
			}
			const char *j = "jour";
			const char *d = a.ambianceDesc ? a.ambianceDesc : "";
			int32 i = 0;
			while (d[i] && d[i] == j[i])
				++i;
			r.sansEmission = d[i] == 0 && j[i] == 0;
			r.expoAuto = true;
			r.cle = a.cle;
			r.contraste = a.contraste;
			r.saturation = a.saturation;
			r.chaleur = a.chaleur;
			r.indexAmbiance = NkAmbianceIndex(a.nom);
			r.sppMinTraceur = a.sppMinTraceur;
			return r;
		}

		void NkRrTransmissionSoleil(float32 elevDeg, float32 turb, float32 *rgb) {
			const float64 el = elevDeg < 0.5f ? 0.5 : (float64)elevDeg;
			const float64 z = 90.0 - el;
			const float64 cz = math::NkCos(z * 0.017453292519943295);
			const float64 m = 1.0 / (cz + 0.50572 * math::NkPow(96.07995 - z, -1.6364));
			float64 beta = 0.04608 * (float64)turb - 0.04586;
			if (beta < 0.0)
				beta = 0.0;
			const float64 lam[3] = {0.680, 0.550, 0.440};
			for (int32 i = 0; i < 3; ++i) {
				const float64 tauR = 0.008735 * math::NkPow(lam[i], -4.08);
				const float64 tauA = beta * math::NkPow(lam[i], -1.3);
				rgb[i] = (float32)math::NkExp(-m * (tauR + tauA));
			}
		}

		NkRrSoleilTempsReel NkRrCalculerSoleil(float32 azimutDeg, float32 hauteurDeg, float32 force, float32 turbidite,
											   bool physique, bool blanc) {
			NkRrSoleilTempsReel s;
			const float32 az = azimutDeg * 0.017453292f, el = hauteurDeg * 0.017453292f;
			const float32 ce = (float32)math::NkCos((float64)el), se = (float32)math::NkSin((float64)el);
			const float32 ca = (float32)math::NkCos((float64)az), sa = (float32)math::NkSin((float64)az);
			s.dir[0] = -ce * sa;
			s.dir[1] = -se;
			s.dir[2] = -ce * ca;
			float32 tr[3], tz[3];
			NkRrTransmissionSoleil(hauteurDeg, turbidite, tr);
			NkRrTransmissionSoleil(90.f, turbidite, tz);
			// couleur = transmission relative a celle du zenith, ramenee a un maximum de 1 ; l'intensite suit la
			// transmission verte (l'oeil, puis l'exposition, s'y font)
			float32 coul[3] = {tr[0] / tz[0], tr[1] / tz[1], tr[2] / tz[2]};
			const float32 mxc = coul[0] > coul[1] ? (coul[0] > coul[2] ? coul[0] : coul[2]) : (coul[1] > coul[2] ? coul[1] : coul[2]);
			for (int32 a = 0; a < 3; ++a)
				coul[a] /= (mxc > 1e-4f ? mxc : 1e-4f);
			// L'INTENSITE : le ciel du moteur est NORMALISE en exposition (coef[0].w, Hosek) -- il ne s'assombrit pas
			// au couchant comme le vrai (mesure du 09/11, `r5`). Par defaut la COULEUR suit la transmission, pas
			// l'intensite ; `physique` : les deux.
			s.intensite = force * (physique ? (tr[1] / tz[1]) : 1.f);
			if (blanc)
				coul[0] = coul[1] = coul[2] = 1.f;
			for (int32 a = 0; a < 3; ++a)
				s.couleur[a] = coul[a];
			return s;
		}

		NkRrNuitTempsReel NkRrCalculerNuit(bool sansCiel, bool prereglee) {
			static const bool mutation = env::GetEnvVar("NK_NUIT_MUTATION") != nullptr;
			NkRrNuitTempsReel n;
			n.cielCache = sansCiel && prereglee;
			n.nuit = sansCiel && prereglee && !mutation;
			n.fondNuit = n.nuit;
			return n;
		}

		NkRrAmbiantTempsReel NkRrCalculerAmbiant(float32 force, bool sansIbl, bool nuit) {
			NkRrAmbiantTempsReel a;
			const float32 f = (sansIbl || nuit) ? 0.f : force;
			a.intensite = f > 2.f ? 2.f : f;
			const float32 fc = f > 2.f ? f / 2.f : 1.f;
			a.teinte[0] = a.teinte[1] = a.teinte[2] = fc;
			return a;
		}

		void NkRrPariteSoleilCiel(float32 force, float32 lux, float32 *forceOut, float32 *facteurCiel) {
			const float32 forceLux = lux * 1e-3f;
			float32 f = force, k = 1.f;
			if (forceLux > force && force > 0.f) {
				f = forceLux;
				k = force / forceLux;
			}
			if (forceOut)
				*forceOut = f;
			if (facteurCiel)
				*facteurCiel = k;
		}

		float32 NkRrCleTempsReel(float32 cleTraceur) {
			return cleTraceur > 0.f ? cleTraceur * kNkArgileCleTempsReel : 0.18f;
		}

		void NkRrSoleilDescription(NkScArchviz &s, const float32 *sol) {
			const float32 az = sol[0] * 0.017453292f, el = sol[1] * 0.017453292f;
			s.soleilDir[0] = math::NkCos(el) * math::NkSin(az);
			s.soleilDir[1] = math::NkSin(el);
			s.soleilDir[2] = math::NkCos(el) * math::NkCos(az);
			s.soleilE = sol[2] * 1e-3f;
			// (03/12/2026, archviz-photos-27) le soleil donne est celui d'un jour CLAIR : le type de ciel de l'ambiance
			// (s.cielType, lu par NkScArchvizCharger) l'attenue (IES ; NkScCielTypeSoleil). Ciel clair : rien ne change.
			if (s.cielType != kNkScCielClair)
				s.soleilE *= NkScCielTypeSoleil(s.cielType, s.soleilDir[1]);
			for (int32 q = 0; q < 3; ++q)
				s.soleilCouleur[q] = sol[3 + q];
		}

		float32 NkRrCielPhysique(NkScArchviz &s, float32 turbidite) {
			NkSkyParams sp;
			sp.model = NkSkyModel::NK_SkyModel_Hosek;
			sp.sunDirection = {-s.soleilDir[0], -s.soleilDir[1], -s.soleilDir[2]};
			sp.turbidity = turbidite;
			sp.sunIntensity = 1.f;
			// (08/12/2026, cour-temps-reel-25) LE SOL DE LA DESCRIPTION (s.cielSol, « ciel.sol_matiere » de l'ambiance) : le
			// meme albedo que le cube du temps reel ; absent, le defaut de NkSkyParams (0,10 0,08 0,06), au bit.
			sp.ground = {s.cielSol[0], s.cielSol[1], s.cielSol[2]};
			// (cour-temps-reel-24, 08/12) instrument NK_EAU23_INSTRUMENT (lecture seule) : l'albedo de sol (sp.ground) que
			// recoit Hosek pour la table du traceur et le facteur du temps reel ; a comparer a la ligne [eau24] IBL.
			if (env::GetEnvVar("NK_EAU23_INSTRUMENT"))
				NkPrintfOutput("[eau24] CIEL PHYSIQUE (table du traceur) : sol (sp.ground, albedo de Hosek) %.5f %.5f %.5f, "
							   "trouble %.3f\n",
							   (double)sp.ground.x, (double)sp.ground.y, (double)sp.ground.z, (double)sp.turbidity);
			NkVector<float32> t;
			NkHosekCielTable(sp, 1.f, kNkRrCielW, kNkRrCielH, t);
			// l'eclairement horizontal, du degrade d'avant et du ciel physique
			float64 eAvant = 0.0, eHosek = 0.0;
			for (int32 j = 0; j < kNkRrCielH / 2; ++j) {
				const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)kNkRrCielH;
				const float32 w = math::NkCos(th) * math::NkSin(th);
				const float32 k = math::NkSqrt(math::NkCos(th));
				float32 g[3];
				for (int32 q = 0; q < 3; ++q)
					g[q] = (s.cielHorizon[q] * (1.f - k) + s.cielZenith[q] * k) * s.cielIntensite;
				eAvant += (float64)(w * (0.2126f * g[0] + 0.7152f * g[1] + 0.0722f * g[2])) * (float64)kNkRrCielW;
				for (int32 i = 0; i < kNkRrCielW; ++i) {
					const float32 *p = t.Data() + ((usize)j * (usize)kNkRrCielW + (usize)i) * 3u;
					eHosek += (float64)(w * (0.2126f * p[0] + 0.7152f * p[1] + 0.0722f * p[2]));
				}
			}
			float32 f = eHosek > 1e-12 ? (float32)(eAvant / eHosek) : 1.f;
			// (18/11/2026, temps-reel-realiste-5) LE CIEL PHYSIQUE (decision de Rodolf du 18/11) : l'eclairement horizontal
			// d'un CIEL CLAIR, E_kh = 0,8 + 15,5 (sin h)^0,5 klux (IES Lighting Handbook, disponibilite de la lumiere du
			// jour), dans les unites du soleil (klux, s.soleilE), et non plus celui du degrade de la description (un decor,
			// ~8 fois trop faible face au soleil). Les deux moteurs passent ici : la table du traceur, et le facteur du temps
			// reel (NkRrFacteurCielTraceur : ciel vu, IBL, sondes). NK_CIEL_ANCIEN=1 : l'ancienne normalisation (contre-epreuve).
			static const bool cielAncien = env::GetEnvVar("NK_CIEL_ANCIEN") != nullptr;
			const float32 sinH = s.soleilDir[1] > 0.0349f ? s.soleilDir[1] : 0.0349f; // 2 deg au moins
			// (03/12/2026, archviz-photos-27) LE TYPE DE CIEL (NkScCielType*, « ciel.type » de l'ambiance) : le ciel couvert
			// n'a plus de soleil direct (soleilE 0) mais reste un ciel de JOUR, normalise lui aussi
			const bool typeJour = s.cielType != kNkScCielClair && s.soleilDir[1] > 0.f;
			if (!cielAncien && (s.soleilE > 0.f || typeJour) && eHosek > 1e-12) {
				const float64 dOmega = (3.14159265358979 / (float64)kNkRrCielH) * (6.28318530717959 / (float64)kNkRrCielW);
				if (s.cielType == kNkScCielClair) {
					const float64 eKh = 0.8 + 15.5 * (float64)math::NkSqrt(sinH);
					f = (float32)(eKh / (eHosek * dOmega));
					NkPrintfOutput("[ciel-physique] sin(hauteur) %.4f : E_kh %.3f klux (ciel clair, IES) ; degrade d'avant %.3f klux "
								   "(x%.2f) ; soleil %.2f klux ; facteur %.5f (avant %.5f)\n",
								   (double)sinH, eKh, eAvant * dOmega, eKh / (eAvant * dOmega + 1e-12), (double)s.soleilE, (double)f,
								   eAvant / eHosek);
				} else {
					// LE CIEL VOILE OU COUVERT : (1) la luminance de Hosek melangee a celle du ciel couvert normalise de la CIE
					// (L = Lz (1 + 2 cos theta) / 3, gris neutre), chacune ramenee au meme eclairement horizontal, a la part
					// du type (NkScCielTypeCouvertPart) ; (2) la couche de nuages du temps reel (NkSkyNuages, la meme
					// fonction) a la couverture du type, posee a l'echelle du degrade de la description (eclairement pi x 0,6
					// : les nuages s'eclairent sur la luminance locale, bornee entre 0,25 et 1,5) ; (3) l'ensemble ramene a
					// l'eclairement horizontal du type (IES : NkScCielTypeEkh). Le facteur rendu (lu par le temps reel, qui
					// dessine son propre Hosek et ses nuages) est celui qui donne au Hosek seul ce meme eclairement.
					const float64 eKh = (float64)NkScCielTypeEkh(s.cielType, sinH);
					const float32 w = NkScCielTypeCouvertPart(s.cielType);
					float64 eCouv = 0.0;
					for (int32 j = 0; j < kNkRrCielH / 2; ++j) {
						const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)kNkRrCielH;
						const float32 ct = math::NkCos(th);
						eCouv += (float64)(ct * math::NkSin(th) * (1.f + 2.f * ct) / 3.f) * (float64)kNkRrCielW;
					}
					const float32 kH = (float32)((1.0 - (float64)w) / eHosek), kC = (float32)((float64)w / eCouv);
					NkSkyParams nu;
					nu.clouds = true;
					nu.cloudCoverage = NkScCielTypeCouverture(s.cielType);
					const float32 echDegrade = (float32)(3.14159265358979 * 0.6 / dOmega);
					float64 eMel = 0.0;
					for (int32 j = 0; j < kNkRrCielH; ++j) {
						const float32 th = 3.14159265f * ((float32)j + 0.5f) / (float32)kNkRrCielH;
						const float32 st = math::NkSin(th), ct = math::NkCos(th);
						const float32 lc = (1.f + 2.f * (ct > 0.f ? ct : 0.f)) / 3.f;
						for (int32 i = 0; i < kNkRrCielW; ++i) {
							const float32 ph = 6.28318531f * ((float32)i + 0.5f) / (float32)kNkRrCielW;
							float32 *p = t.Data() + ((usize)j * (usize)kNkRrCielW + (usize)i) * 3u;
							NkVec3f c{(p[0] * kH + lc * kC) * echDegrade, (p[1] * kH + lc * kC) * echDegrade,
									  (p[2] * kH + lc * kC) * echDegrade};
							c = NkSkyNuages(c, st * math::NkCos(ph), ct, st * math::NkSin(ph), nu);
							p[0] = c.x;
							p[1] = c.y;
							p[2] = c.z;
							if (j < kNkRrCielH / 2)
								eMel += (float64)(ct * st * (0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z));
						}
					}
					const float32 fm = eMel > 1e-12 ? (float32)(eKh / (eMel * dOmega)) : 0.f;
					for (usize i = 0; i < t.Size(); ++i)
						t[i] *= fm;
					f = (float32)(eKh / (eHosek * dOmega));
					NkPrintfOutput("[ciel-physique] CIEL %s : sin(hauteur) %.4f : E_kh %.3f klux (IES) ; part du ciel couvert CIE %.2f ; "
								   "nuages %.2f ; soleil %.2f klux ; facteur du Hosek seul %.5f\n",
								   NkScCielTypeNom(s.cielType), (double)sinH, eKh, (double)w, (double)nu.cloudCoverage,
								   (double)s.soleilE, (double)f);
					s.cielTable = t;
					s.cielW = kNkRrCielW;
					s.cielH = kNkRrCielH;
					s.cielIntensite = 1.f;
					return f;
				}
			}
			for (usize i = 0; i < t.Size(); ++i)
				t[i] *= f;
			s.cielTable = t;
			s.cielW = kNkRrCielW;
			s.cielH = kNkRrCielH;
			s.cielIntensite = 1.f;
			return f;
		}

		float32 NkRrFacteurCielTraceur(const float32 *zenith, const float32 *horizon, float32 intensite, const float32 *sol6,
									   float32 turbidite, float32 forceSoleil, int32 cielType, const float32 *cielSol) {
			if (!zenith || !horizon || !sol6 || forceSoleil <= 0.f)
				return 1.f;
			// (08/12/2026, cour-temps-reel-25) le sol du ciel de la description (nul : le defaut de NkScArchviz) entre dans
			// la cle et dans la description reconstruite : le facteur est celui du ciel que le cube dessine.
			NkScArchviz sd;
			const float32 *gs = cielSol ? cielSol : sd.cielSol;
			// (03/12/2026, archviz-photos-27) le TYPE DE CIEL entre dans la cle (un ciel voile ne rend pas le facteur du clair)
			// et dans la description reconstruite ; 0 (clair, la valeur par defaut) : le calcul d'avant, au bit.
			// (19/11/2026, temps-reel-realiste-9) LA MEMOIRE DU DERNIER CALCUL : une fonction pure (le ciel de la description,
			// pas le soleil qui tourne) refaite a CHAQUE pose du soleil -- une table de Hosek 256 x 128 et son integrale, deux
			// fois par image pendant un tour (serie z9 : la pose du soleil 14 a 68 ms). Memes entrees au bit : le meme
			// facteur. NK_CIEL_FACTEUR_SANS_MEMOIRE=1 : le calcul a chaque appel (contre-epreuve).
			static const bool sSansMemoire = env::GetEnvVar("NK_CIEL_FACTEUR_SANS_MEMOIRE") != nullptr;
			// (cour-temps-reel-25) la cle a 16 valeurs d'avant, sans le sol : remplacee par celle a 19 (sol en fin).
			// const float32 cle[16] = {zenith[0], horizon[0], zenith[1], horizon[1], zenith[2], horizon[2], intensite,	sol6[0],
			//						 sol6[1],	sol6[2],	sol6[3],	sol6[4],	sol6[5],	turbidite,	forceSoleil, (float32)cielType};
			const float32 cle[19] = {zenith[0], horizon[0], zenith[1], horizon[1], zenith[2],		  horizon[2], intensite,
									 sol6[0],	sol6[1],	sol6[2],	sol6[3],	sol6[4],		  sol6[5],	  turbidite,
									 forceSoleil, (float32)cielType, gs[0], gs[1], gs[2]};
			static thread_local float32 sCle[19] = {0.f};
			static thread_local float32 sFacteur = 1.f;
			static thread_local bool sConnu = false;
			if (!sSansMemoire && sConnu && memory::NkMemCompare(cle, sCle, sizeof(cle)) == 0)
				return sFacteur;
			NkScArchviz s;
			for (int32 q = 0; q < 3; ++q) {
				s.cielZenith[q] = zenith[q];
				s.cielHorizon[q] = horizon[q];
			}
			s.cielIntensite = intensite;
			s.cielType = cielType;
			for (int32 q = 0; q < 3; ++q)
				s.cielSol[q] = gs[q];
			NkRrSoleilDescription(s, sol6);
			const float32 f = NkRrCielPhysique(s, turbidite) / forceSoleil;
			memory::NkMemCopy(sCle, cle, sizeof(cle));
			sFacteur = f;
			sConnu = true;
			return f;
		}

		void NkRrPoserAmbianceTraceur(const NkRrEffetAmbiance &fx, NkScArchviz &s, NkTcReglages &r) {
			if (fx.descSoleil) {
				// le soleil de l'ambiance, puis son CIEL : la luminosite vue de l'ambiance (le couchant 0,5) et le ciel
				// physique a sa turbidite autour de ce soleil (au couchant : chaud pres de l'horizon) -- sans lui, un
				// degrade fixe garde la lumiere du jour quand le soleil tombe a 6 000 lux (banc sans fenetre du 13/11 :
				// le couchant sortait PLUS BLEU que le jour, R/B 0,82)
				NkRrSoleilDescription(s, fx.descSol);
				s.cielIntensite *= fx.cielAffiche;
				(void)NkRrCielPhysique(s, fx.turbidite);
			}
			r.sansSoleil = fx.sansSoleil;
			r.sansCiel = fx.sansCiel;
			r.expoAuto = fx.expoAuto;
			r.cleExpo = fx.cle;
			r.fin.contraste = fx.contraste;
			r.fin.saturation = fx.saturation;
			r.fin.chaleur = fx.chaleur;
			if (fx.sppMinTraceur > r.spp)
				r.spp = fx.sppMinTraceur;
		}

		void NkRrAjusterSceneSondes(NkScArchviz &s, bool soleilBlanc, bool sansSoleil, bool sansCiel) {
			if (soleilBlanc) // (12/11) argile, jour neutre : le soleil blanc
				s.soleilCouleur[0] = s.soleilCouleur[1] = s.soleilCouleur[2] = 1.f;
			// (13/11) la NUIT (ambiance prereglee : sans soleil, sans ciel) : les sondes ne cuisent ni l'un ni l'autre
			// (le banc des ambiances : le sejour de nuit du temps reel restait eclaire comme le jour)
			if (sansSoleil)
				s.soleilE = 0.f;
			if (sansCiel)
				s.cielIntensite = 0.f;
		}

		// (21/12/2026, rendu-tr-socle-23) la montee en trois temps : NkLumiereVive.h ecrit par tranches, puis lie
		bool NkRrOuvrirSondes(NkRenderer *r, const NkSdVolume &v, NkRrSondesGPU &gpu) {
			NkIDevice *dev = r ? r->GetDevice() : nullptr;
			if (!dev || !r->GetRender3D())
				return false;
			if (!gpu.tex.IsValid() || gpu.W != v.W || gpu.H != v.H || gpu.D != v.D) {
				if (gpu.tex.IsValid())
					dev->DestroyTexture(gpu.tex);
				NkTextureDesc td = NkTextureDesc::Tex3D((uint32)v.W, (uint32)v.H, (uint32)v.D, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				td.debugName = "SondesIrradiance";
				gpu.tex = dev->CreateTexture(td);
				gpu.W = v.W;
				gpu.H = v.H;
				gpu.D = v.D;
			}
			if (!gpu.samp.IsValid())
				gpu.samp = dev->CreateSampler(NkSamplerDesc::Clamp());
			return gpu.tex.IsValid() && gpu.samp.IsValid();
		}
		bool NkRrMonterSondes(NkRenderer *r, const NkSdGrille &g, const NkSdVolume &v, float32 mode, NkRrSondesGPU &gpu) {
			if (!NkRrOuvrirSondes(r, v, gpu))
				return false;
			// (19/11/2026, trr9) le volume (~32 Mo) SANS attendre la carte : chaque publication de la recuisson progressive
			// l'ecrit ; WriteTexture attendait toutes les images en vol (critere S). Les images soumises apres le voient.
			if (!r->GetDevice()->WriteTextureRegionAsync(gpu.tex, v.texels.Data(), 0, 0, 0, (uint32)v.W, (uint32)v.H, (uint32)v.D, 0, 0, 0))
				return false;
			NkRrLierSondes(r, g, v, mode, gpu);
			return true;
		}
		void NkRrLierSondes(NkRenderer *r, const NkSdGrille &g, const NkSdVolume &v, float32 mode, const NkRrSondesGPU &gpu) {
			r->GetRender3D()->SetSondes(
				gpu.tex, gpu.samp, math::NkVec4f{g.origine[0], g.origine[1], g.origine[2], g.pas},
				math::NkVec4f{g.origine[0] + g.pas * (float32)(g.nx - 1), g.origine[1] + g.pas * (float32)(g.ny - 1),
							  g.origine[2] + g.pas * (float32)(g.nz - 1), mode},
				// (09/12/2026) les tranches de la carte de lumiere (NkClCuire), puis les sondes de reflet (NkSrCuire) ; 0 sans elles
				(float32)(v.D - 2 * g.ny - 2 * v.reflets), (float32)v.reflets);
		}

	} // namespace renderer
} // namespace nkentseu
