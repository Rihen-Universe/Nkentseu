// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsfPanneaux.cpp
 * @brief La vue 3D et les reglages de la fenetre du studio (voir NkCsfPanneaux.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsFenetre/NkCsfPanneaux.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace studio {

		using nkgui::NkColor;
		using nkgui::NkRect;
		using nkgui::NkVec2;

		namespace {

			constexpr float32 kPi = 3.14159265358979323846f;
			constexpr float32 kChampVertical = 30.f * kPi / 180.f; // un objectif de portrait

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			struct V3 {
					float32 x, y, z;
			};

			V3 Moins(const V3 &a, const V3 &b) {
				return V3{a.x - b.x, a.y - b.y, a.z - b.z};
			}

			float32 Point(const V3 &a, const V3 &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			V3 Croix(const V3 &a, const V3 &b) {
				return V3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
			}

			V3 Norme(const V3 &a) {
				const float32 l = math::NkSqrt(Point(a, a));
				return l > 1e-12f ? V3{a.x / l, a.y / l, a.z / l} : V3{0.f, 1.f, 0.f};
			}

			V3 Mul(const V3 &a, float32 s) {
				return V3{a.x * s, a.y * s, a.z * s};
			}

			V3 Plus(const V3 &a, const V3 &b) {
				return V3{a.x + b.x, a.y + b.y, a.z + b.z};
			}

			/// lineaire -> sRGB (approximation gamma 2,2, suffisante pour l'affichage) en octet
			uint8 Octet(float32 c) {
				c = c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
				return (uint8)(math::NkPow(c, 1.f / 2.2f) * 255.f + 0.5f);
			}

			/// Le nom lisible d'un identifiant : « nez_largeur » -> « Nez largeur ».
			void NomLisible(const char *id, char *out, usize cap) {
				usize i = 0u;
				for (; id[i] && i + 1u < cap; ++i) {
					char c = id[i] == '_' ? ' ' : id[i];
					if (i == 0u && c >= 'a' && c <= 'z')
						c = (char)(c - 'a' + 'A');
					out[i] = c;
				}
				out[i] = 0;
			}

			/// Le nom d'une categorie des .nkparams.
			const char *NomCategorie(const char *c) {
				if (Egal(c, "identite"))
					return "Identité";
				if (Egal(c, "corps"))
					return "Corps";
				if (Egal(c, "crane"))
					return "Crâne et tête";
				if (Egal(c, "front"))
					return "Front";
				if (Egal(c, "pommettes"))
					return "Pommettes";
				if (Egal(c, "yeux"))
					return "Yeux";
				if (Egal(c, "nez"))
					return "Nez";
				if (Egal(c, "bouche"))
					return "Bouche";
				if (Egal(c, "machoire"))
					return "Mâchoire";
				if (Egal(c, "menton"))
					return "Menton";
				if (Egal(c, "oreilles"))
					return "Oreilles";
				if (Egal(c, "graisses"))
					return "Graisses du visage";
				return c;
			}

		} // namespace

		// =============================================================================================================
		NkCsfVue3D::NkCsfVue3D(NkCsfPersonnage *p) noexcept : editorkit::NkEditorPanel("Vue 3D"), mP(p) {
		}

		void NkCsfVue3D::Cadrer(int32 mode) noexcept {
			if (!mP || mP->maillage.p.Size() == 0u)
				return;
			const NkCsfMaillage &M = mP->maillage;
			const float32 h = M.bmax.y - M.bmin.y;
			const float32 cx = 0.5f * (M.bmin.x + M.bmax.x), cz = 0.5f * (M.bmin.z + M.bmax.z);
			const float32 t = math::NkTan(0.5f * kChampVertical);
			if (mode == 1) {
				// le visage : 32 cm de haut, centre 13 cm sous le sommet
				mCible = math::NkVec3f(cx, M.bmax.y - 0.13f, cz);
				mDist = 0.5f * 0.32f / t;
				mLacet = 0.25f;
				mTangage = 0.02f;
			} else {
				mCible = math::NkVec3f(cx, M.bmin.y + 0.5f * h, cz);
				mDist = 0.5f * h * 1.12f / t;
				mLacet = mode == 2 ? 0.5f * kPi : 0.35f;
				mTangage = 0.05f;
			}
			mCadre = true;
		}

		void NkCsfVue3D::Preparer(const NkRect &a) noexcept {
			const NkCsfMaillage &M = mP->maillage;
			const float32 cle[6] = {mLacet, mTangage, mDist, mCible.x + mCible.y * 7.f + mCible.z * 13.f, a.w, a.h};
			// (24/12) les cheveux comptent aussi : une nouvelle pousse refait le dessin
			const uint32 vCheveux = cheveux ? cheveux->version : 0u;
			bool memeCam = mVersion == mP->version && mVersionCheveux == vCheveux;
			for (uint32 i = 0u; i < 6u && memeCam; ++i)
				memeCam = cle[i] == mCle[i];
			if (memeCam)
				return;
			mVersion = mP->version;
			mVersionCheveux = vCheveux;
			for (uint32 i = 0u; i < 6u; ++i)
				mCle[i] = cle[i];
			// la camera orbitale
			const V3 cib{mCible.x, mCible.y, mCible.z};
			const float32 cp = math::NkCos(mTangage), sp = math::NkSin(mTangage);
			const V3 oeil =
				Plus(cib, V3{mDist * cp * math::NkSin(mLacet), mDist * sp, mDist * cp * math::NkCos(mLacet)});
			const V3 f = Norme(Moins(cib, oeil));
			const V3 r = Norme(Croix(f, V3{0.f, 1.f, 0.f}));
			const V3 u = Croix(r, f);
			const float32 focale = 0.5f * a.h / math::NkTan(0.5f * kChampVertical);
			const float32 cx = a.x + 0.5f * a.w, cy = a.y + 0.5f * a.h;
			// les lumieres, liees a la camera : principale (haut droite devant), appoint (gauche), contre-jour
			const V3 L1 = Norme(Plus(Plus(Mul(f, -0.55f), Mul(u, 0.55f)), Mul(r, 0.6f)));
			const V3 L2 = Norme(Plus(Plus(Mul(f, -0.7f), Mul(u, 0.1f)), Mul(r, -0.7f)));
			// la peau : la teinte des ascendances du personnage (africaine, asiatique, caucasienne), lineaire
			float32 wa = 1.f / 3.f, ws = 1.f / 3.f, wc = 1.f / 3.f;
			for (usize i = 0u; i < mP->defs.params.Size(); ++i) {
				if (Egal(mP->defs.params[i].id, "africaine"))
					wa = mP->valeurs[i];
				else if (Egal(mP->defs.params[i].id, "asiatique"))
					ws = mP->valeurs[i];
				else if (Egal(mP->defs.params[i].id, "caucasienne"))
					wc = mP->valeurs[i];
			}
			const float32 sw = wa + ws + wc > 1e-6f ? wa + ws + wc : 1.f;
			const V3 peau{(0.16f * wa + 0.56f * ws + 0.62f * wc) / sw, (0.085f * wa + 0.38f * ws + 0.42f * wc) / sw,
						  (0.055f * wa + 0.27f * ws + 0.33f * wc) / sw};
			const uint32 nv = (uint32)M.p.Size();
			mPts.Resize(nv);
			mCols.Resize(nv);
			mProf.Resize(nv);
			for (uint32 i = 0u; i < nv; ++i) {
				const V3 p{M.p[i].x, M.p[i].y, M.p[i].z};
				const V3 d = Moins(p, oeil);
				float32 z = Point(d, f);
				z = z > 0.01f ? z : 0.01f;
				mProf[i] = z;
				mPts[i] = NkVec2{cx + Point(d, r) / z * focale, cy - Point(d, u) / z * focale};
				const V3 n{M.n[i].x, M.n[i].y, M.n[i].z};
				const V3 vue = Norme(Moins(oeil, p));
				const float32 d1 = Point(n, L1), d2 = Point(n, L2), nv0 = Point(n, vue);
				const float32 bord = 1.f - (nv0 > 0.f ? nv0 : 0.f);
				const float32 e = 0.22f + 0.85f * (d1 > 0.f ? d1 : 0.f) + 0.22f * (d2 > 0.f ? d2 : 0.f);
				const float32 rim = 0.30f * bord * bord * bord;
				// un soupcon de diffusion : les ombres de la peau tirent vers le rouge
				mCols[i] = NkColor{Octet(peau.x * e * 1.04f + rim * 0.9f), Octet(peau.y * e + rim * 0.85f),
								   Octet(peau.z * e * 0.97f + rim * 0.8f), 255};
			}
			// (24/12) LES MECHES : un ruban mince par segment (4 sommets apres ceux du corps), eclaire
			// comme un cheveu (Kajiya et Kay 1989 : diffus = sinus de l'angle tangente-lumiere, reflet = sinus de
			// l'angle tangente-demi-vecteur a une puissance), plus sombre a la racine (l'ombre des meches voisines).
			// Une meche sur `pas`, au plus kSegmentsVus segments chacune ; la largeur compense les meches non dessinees
			// (`couverture`).
			mProfRuban.Clear();
			uint32 nr = 0u;
			uint32 rubansMax = 0u; // (24/12) la place laissee par le corps dans les tampons de NKCanvas
			const NkCsMechesCalculees *mc = (cheveux && cheveux->style != 0u) ? &cheveux->meches : nullptr;
			if (mc && mc->NbMeches() > 0u) {
				const uint32 N = mc->NbMeches();
				// (24/12, 2e version, apres la capture crepue_visage de banc_cheveux1 : des fils raides et clairsemes,
				// le haut du crane nu) TROIS CHANGEMENTS. 1. Une boucle serree (pas <= 3 cm, 12 points par tour : la
				// chaine de NkCsMeches.h) se dessine UN POINT PAR TOUR : ces points ont tous la meme phase et suivent
				// la ligne moyenne decalee du rayon ; prendre 16 points sur 13 tours tombait a des phases au hasard (le
				// crenelage faisait des pointes). Le ruban prend alors la largeur de la boucle (2 rayons) : il montre
				// le volume de la meche enroulee. 2. Un budget de segments (kSegmentsBudget) plutot qu'un nombre de
				// meches : plus de meches quand elles ont peu de segments. 3. Le reflet suit la couleur (un cheveu noir
				// a un reflet sombre, pas gris) et le ruban est avance de 6 mm vers l'oeil dans le tri (une racine
				// posee sur un grand triangle du crane passait derriere lui). Premiere version : un ruban de 16
				// segments sur 2500 meches.
				const bool serree = cheveux->coiffure.rayonBoucle > 0.f && cheveux->coiffure.pasBoucle > 0.f &&
									cheveux->coiffure.pasBoucle <= 0.03f;
				const float32 largeurBoucle = serree ? 2.f * cheveux->coiffure.rayonBoucle : 0.f;
				uint32 segsMoy = 0u;
				for (uint32 i = 0u; i < N && i < 64u; ++i) {
					const uint32 np = mc->nbPoints[i];
					const uint32 sg = serree ? (np - 1u) / 12u : np - 1u;
					segsMoy += sg < kSegmentsVus ? (sg > 0u ? sg : 1u) : kSegmentsVus;
				}
				segsMoy = segsMoy / (N < 64u ? N : 64u);
				segsMoy = segsMoy > 0u ? segsMoy : 1u;
				// (24/12 vers 09 h 30) la capacite des tampons de NKCanvas (voir kSommetsVue dans l'en-tete) : le corps
				// d'abord, les rubans dans ce qui reste ; ni le budget ni le minimum de meches ne la depassent
				const uint32 ntri = (uint32)(M.tri.Size() / 3u);
				const uint32 parSommets = kSommetsVue > nv ? (kSommetsVue - nv) / 4u : 0u;
				const uint32 parIndices = kIndicesVue > 3u * ntri ? (kIndicesVue - 3u * ntri) / 6u : 0u;
				rubansMax = parSommets < parIndices ? parSommets : parIndices;
				const uint32 budget = kSegmentsBudget < rubansMax ? kSegmentsBudget : rubansMax;
				uint32 vues = budget / segsMoy;
				vues = vues < kMechesVues ? kMechesVues : vues; // au moins kMechesVues meches
				const uint32 vuesMax = rubansMax / segsMoy;
				vues = vues > vuesMax ? vuesMax : vues;
				vues = vues > 0u ? vues : 1u;
				const uint32 pas = (N + vues - 1u) / vues;
				const float32 couverture = (float32)pas;
				const V3 H = Norme(Plus(L1, Mul(f, -1.f))); // entre la lumiere et l'oeil (l'oeil regarde selon f)
				uint32 debut = 0u;
				for (uint32 i = 0u; i < N && nr < rubansMax; ++i) { // (24/12) arret ferme a la capacite (avant : i < N)
					const uint32 np = mc->nbPoints[i];
					const uint32 d0 = debut;
					debut += np;
					if (i % pas != 0u || np < 2u)
						continue;
					const float32 *att = &mc->attributs[4u * i];
					// les points dessines : un par tour pour une boucle serree (le dernier point ferme la meche), sinon
					// un echantillon regulier d'au plus kSegmentsVus segments
					const uint32 tours = serree ? (np - 1u) / 12u : 0u;
					uint32 segs = tours > 0u ? tours : (np - 1u);
					segs = segs < kSegmentsVus ? segs : kSegmentsVus;
					const uint32 toursParSeg = tours > 0u ? tours / segs : 0u; // >= 1 : segs <= tours
					uint32 kA = 0u;
					for (uint32 s = 1u; s <= segs && nr < rubansMax; ++s) { // (24/12) avant : s <= segs
						// une boucle serree : des points a un nombre entier de tours (meme phase) ; sinon un
						// echantillon regulier
						const uint32 kB = tours > 0u ? 12u * toursParSeg * s
													 : (uint32)(((uint64)s * (uint64)(np - 1u)) / (uint64)segs);
						const float32 *pa = &mc->points[3u * (d0 + kA)];
						const float32 *pb = &mc->points[3u * (d0 + kB)];
						kA = kB;
						const V3 A{pa[0], pa[1], pa[2]}, B{pb[0], pb[1], pb[2]};
						const V3 da = Moins(A, oeil), db = Moins(B, oeil);
						const float32 za = Point(da, f), zb = Point(db, f);
						if (za < 0.02f || zb < 0.02f)
							continue;
						const NkVec2 sa{cx + Point(da, r) / za * focale, cy - Point(da, u) / za * focale};
						const NkVec2 sb{cx + Point(db, r) / zb * focale, cy - Point(db, u) / zb * focale};
						const float32 ex = sb.x - sa.x, ey = sb.y - sa.y;
						const float32 el = math::NkSqrt(ex * ex + ey * ey);
						if (el < 1e-4f)
							continue;
						const float32 zm = 0.5f * (za + zb);
						const float32 avance = (float32)s / (float32)segs;
						const float32 ep = att[0] * (1.f - 0.7f * avance); // la pointe a 30 % de la racine
						// la demi-largeur : l'epaisseur (multipliee par les meches non dessinees), ou la boucle (2
						// rayons) pour une boucle serree ; bornee pour rester un trait
						float32 w = 0.5f * ep * focale / zm * couverture;
						const float32 wb = 0.5f * largeurBoucle * focale / zm;
						w = wb > w ? wb : w;
						w = w < 0.45f ? 0.45f : (w > 6.f ? 6.f : w);
						const float32 nx = -ey / el * w, ny = ex / el * w;
						const V3 T = Norme(Moins(B, A));
						const float32 tl = Point(T, L1), th = Point(T, H);
						const float32 diff = math::NkSqrt(1.f - tl * tl > 0.f ? 1.f - tl * tl : 0.f);
						const float32 reflet =
							math::NkPow(math::NkSqrt(1.f - th * th > 0.f ? 1.f - th * th : 0.f), 60.f);
						const float32 e = (0.30f + 0.70f * diff) * (0.45f + 0.55f * avance);
						// (24/12) le reflet suit la couleur du cheveu (premiere version : +0,20 gris, des fils blancs
						// sur un cheveu noir). Ligne d'avant : Octet(att[1] * e + 0.20f * reflet), ... 0.18f, 0.16f
						const float32 rf = 0.35f * reflet;
						const NkColor c{Octet(att[1] * (e + rf) + 0.015f * reflet),
										Octet(att[2] * (e + rf) + 0.013f * reflet),
										Octet(att[3] * (e + rf) + 0.011f * reflet), 255};
						mPts.PushBack(NkVec2{sa.x + nx, sa.y + ny});
						mPts.PushBack(NkVec2{sb.x + nx, sb.y + ny});
						mPts.PushBack(NkVec2{sb.x - nx, sb.y - ny});
						mPts.PushBack(NkVec2{sa.x - nx, sa.y - ny});
						for (uint32 q = 0u; q < 4u; ++q)
							mCols.PushBack(c);
						mProfRuban.PushBack(zm - 0.006f); // avance de 6 mm vers l'oeil dans le tri (voir plus haut)
						++nr;
					}
				}
			}
			segmentsPeints = nr;

			// les faces vues de face, triees de l'arriere vers l'avant (seaux sur 16 bits, deux passes de 8)
			mTmp.Clear();
			mCles.Clear();
			float32 zmin = 1e30f, zmax = 0.f;
			for (usize t = 0u; t + 2u < M.tri.Size(); t += 3u) {
				const uint32 ia = M.tri[t], ib = M.tri[t + 1u], ic = M.tri[t + 2u];
				const NkVec2 &A = mPts[ia], &B = mPts[ib], &C = mPts[ic];
				const float32 aire = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
				if (aire >=
					0.f) // face de dos (l'ecran a son y vers le bas : le sens direct des OBJ donne une aire negative)
					continue;
				const float32 z = (mProf[ia] + mProf[ib] + mProf[ic]) * (1.f / 3.f);
				zmin = z < zmin ? z : zmin;
				zmax = z > zmax ? z : zmax;
				mTmp.PushBack((uint32)t);
			}
			const uint32 ntCorps = (uint32)mTmp.Size();
			// (24/12) les rubans des meches entrent dans le MEME tri (une entree marquee kRuban)
			for (uint32 k = 0u; k < nr; ++k) {
				const float32 z = mProfRuban[k];
				zmin = z < zmin ? z : zmin;
				zmax = z > zmax ? z : zmax;
				mTmp.PushBack(kRuban | k);
			}
			const uint32 nt = (uint32)mTmp.Size();
			mCles.Resize(nt);
			const float32 et = zmax - zmin > 1e-6f ? zmax - zmin : 1e-6f;
			for (uint32 k = 0u; k < nt; ++k) {
				const uint32 t = mTmp[k];
				const float32 z = (t & kRuban) != 0u
									  ? mProfRuban[t & ~kRuban]
									  : (mProf[M.tri[t]] + mProf[M.tri[t + 1u]] + mProf[M.tri[t + 2u]]) * (1.f / 3.f);
				// la plus lointaine d'abord : grande profondeur -> petite cle
				mCles[k] = (uint16)((zmax - z) / et * 65535.f);
			}
			NkVector<uint32> ordre, ordre2;
			ordre.Resize(nt);
			ordre2.Resize(nt);
			for (uint32 k = 0u; k < nt; ++k)
				ordre[k] = k;
			mCompte.Resize(257u);
			for (uint32 passe = 0u; passe < 2u; ++passe) {
				for (uint32 b = 0u; b < 257u; ++b)
					mCompte[b] = 0u;
				const uint32 dec = passe * 8u;
				for (uint32 k = 0u; k < nt; ++k)
					++mCompte[((mCles[ordre[k]] >> dec) & 0xFFu) + 1u];
				for (uint32 b = 0u; b < 256u; ++b)
					mCompte[b + 1u] += mCompte[b];
				for (uint32 k = 0u; k < nt; ++k)
					ordre2[mCompte[(mCles[ordre[k]] >> dec) & 0xFFu]++] = ordre[k];
				for (uint32 k = 0u; k < nt; ++k)
					ordre[k] = ordre2[k];
			}
			// une face : ses 3 sommets ; un ruban : 2 triangles sur ses 4 sommets (rangés apres les nv sommets du
			// corps)
			mIdx.Resize(ntCorps * 3u + nr * 6u);
			uint32 o = 0u;
			for (uint32 k = 0u; k < nt; ++k) {
				const uint32 t = mTmp[ordre[k]];
				if ((t & kRuban) != 0u) {
					const uint32 b = nv + 4u * (t & ~kRuban);
					mIdx[o++] = b;
					mIdx[o++] = b + 1u;
					mIdx[o++] = b + 2u;
					mIdx[o++] = b;
					mIdx[o++] = b + 2u;
					mIdx[o++] = b + 3u;
				} else {
					mIdx[o++] = M.tri[t];
					mIdx[o++] = M.tri[t + 1u];
					mIdx[o++] = M.tri[t + 2u];
				}
			}
			trianglesPeints = ntCorps;
		}

		void NkCsfVue3D::OnUI(editorkit::NkEditorFrameContext &ec) {
			nkgui::NkGuiContext &ctx = ec.Ui();
			float32 h = ctx.AvailHeight();
			// (24/12) la region d'un panneau ancre qui defile mesure 1 000 000 px de haut (NkEditorShell.cpp, le zoom
			// par zone) : la vue prend la hauteur QUI SE VOIT, coupee par le rectangle de decoupe. La premiere version
			// prenait AvailHeight seul : un cadre d'un million de pixels, le personnage hors de l'ecran (banc_fenetre1,
			// avant.png).
			const NkRect decoupe = ctx.DL().CurrentClip();
			const float32 visible = (decoupe.y + decoupe.h) - ctx.layout.cursor.y - 4.f;
			if (visible > 1.f && visible < h)
				h = visible;
			h = h > 120.f ? h : 120.f;
			const NkRect a = ctx.NextItemRect(0.f, h);
			zone = a;
			auto &dl = ctx.DL();
			// le fond : un degrade de studio
			dl.AddRectFilledMultiColor(a, NkColor{58, 62, 70, 255}, NkColor{58, 62, 70, 255}, NkColor{22, 23, 27, 255},
									   NkColor{22, 23, 27, 255});
			if (!mP || !mP->pret || mP->maillage.p.Size() == 0u) {
				nkgui::TextAt(ctx, NkVec2{a.x + 16.f, a.y + 16.f}, "Aucun personnage : Fichier > Ouvrir un .nkchar");
				return;
			}
			if (!mCadre)
				Cadrer(0);
			// l'entree : glisser tourne, la molette rapproche, le milieu deplace le point vise
			bool survol = false, tenu = false;
			const nkgui::NkGuiId id = ctx.GetId("##csf_vue3d");
			ctx.ButtonBehavior(id, a, nkgui::NkGuiButtonFlags::NK_GuiButtonFlags_None, -1.f, -1.f, &survol, &tenu);
			if (tenu) {
				mLacet -= ctx.input.mouseDelta.x * 0.008f;
				mTangage += ctx.input.mouseDelta.y * 0.008f;
				mTangage = mTangage > 1.45f ? 1.45f : (mTangage < -1.45f ? -1.45f : mTangage);
			}
			if (survol && ctx.input.wheel != 0.f) {
				mDist *= math::NkPow(0.88f, ctx.input.wheel);
				mDist = mDist < 0.25f ? 0.25f : (mDist > 12.f ? 12.f : mDist);
			}
			if (survol && ctx.input.mouseDown[2]) {
				const float32 cl = math::NkCos(mLacet), sl = math::NkSin(mLacet);
				const float32 k = mDist * 0.0015f;
				mCible =
					math::NkVec3f(mCible.x - ctx.input.mouseDelta.x * k * cl, mCible.y + ctx.input.mouseDelta.y * k,
								  mCible.z + ctx.input.mouseDelta.x * k * sl);
			}
			Preparer(a);
			dl.PushClipRect(a, true);
			// le sol : une ombre douce sous les pieds (une ellipse projetee)
			{
				const V3 cib{mCible.x, mCible.y, mCible.z};
				const float32 cp = math::NkCos(mTangage), sp = math::NkSin(mTangage);
				const V3 oeil =
					Plus(cib, V3{mDist * cp * math::NkSin(mLacet), mDist * sp, mDist * cp * math::NkCos(mLacet)});
				const V3 f = Norme(Moins(cib, oeil));
				const V3 r = Norme(Croix(f, V3{0.f, 1.f, 0.f}));
				const V3 u = Croix(r, f);
				const float32 focale = 0.5f * a.h / math::NkTan(0.5f * kChampVertical);
				const float32 cx = a.x + 0.5f * a.w, cy = a.y + 0.5f * a.h;
				const NkCsfMaillage &M = mP->maillage;
				const float32 mx = 0.5f * (M.bmin.x + M.bmax.x), mz = 0.5f * (M.bmin.z + M.bmax.z);
				for (int32 anneau = 3; anneau >= 1; --anneau) {
					NkVec2 pts[40];
					bool ok = true;
					const float32 rr = 0.16f * (float32)anneau;
					for (int32 k = 0; k < 40; ++k) {
						const float32 ang = 2.f * kPi * (float32)k / 40.f;
						const V3 p{mx + rr * math::NkCos(ang), M.bmin.y, mz + rr * 0.8f * math::NkSin(ang)};
						const V3 d = Moins(p, oeil);
						const float32 z = Point(d, f);
						if (z < 0.02f) {
							ok = false;
							break;
						}
						pts[k] = NkVec2{cx + Point(d, r) / z * focale, cy - Point(d, u) / z * focale};
					}
					if (ok)
						dl.AddConvexPolyFilled(pts, 40, NkColor{8, 8, 10, (uint8)(40 + 25 * (3 - anneau))});
				}
			}
			dl.AddMesh(0u, mPts.Data(), nullptr, mCols.Data(), (int32)mPts.Size(), mIdx.Data(), (int32)mIdx.Size());
			// les cadrages et l'aide
			const char *noms[3] = {"Corps", "Visage", "Profil"};
			for (int32 i = 0; i < 3; ++i) {
				const NkRect b{a.x + 10.f + 78.f * (float32)i, a.y + 10.f, 72.f, 24.f};
				if (nkgui::Button(ctx, noms[i], b))
					Cadrer(i);
			}
			char info[160];
			// (24/12) la taille et la masse estimee (volume x 980 kg/m3), au-dessus de la ligne technique
			NkSnprintf(info, sizeof(info), "Taille %.2f m   Masse estimée %.0f kg", (float64)mP->maillage.taille,
					   (float64)(mP->maillage.volume * 980.f));
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 64.f}, info);
			// (24/12) les cheveux : meches calculees (le .nkmeches les garde toutes) et rubans dessines
			if (cheveux && cheveux->style != 0u) {
				NkSnprintf(info, sizeof(info), "Cheveux : %u mèches calculées en %.0f ms, %u segments dessinés",
						   cheveux->meches.NbMeches(), (float64)cheveux->dureeMs, segmentsPeints);
				nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 84.f}, info);
			}
			NkSnprintf(info, sizeof(info), "%u sommets, %u faces vues, reconstruit en %.1f ms",
					   (uint32)mP->maillage.p.Size(), trianglesPeints, (float64)mP->dureeMs);
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 44.f}, info);
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 24.f},
						  "Glisser : tourner   Molette : rapprocher   Bouton du milieu : déplacer");
			dl.PopClipRect();
		}

		// =============================================================================================================
		NkCsfReglages::NkCsfReglages(NkCsfPersonnage *p) noexcept
			: editorkit::NkEditorPanel("Réglages", editorkit::NkEditorDockSide::NK_EditorDockSide_Right), mP(p) {
		}

		bool NkCsfReglages::RectCurseur(const char *id, NkRect &r) const noexcept {
			if (!mP)
				return false;
			const int32 i = geometry::NkGeoParameterIndex(mP->defs, id);
			if (i < 0 || (usize)i >= mRects.Size() || !mVisible[(usize)i])
				return false;
			r = mRects[(usize)i];
			return true;
		}

		bool NkCsfReglages::PointCurseur(const char *id, float32 part, float32 &x, float32 &y) const noexcept {
			NkRect r;
			if (!RectCurseur(id, r))
				return false;
			const int32 i = geometry::NkGeoParameterIndex(mP->defs, id);
			const geometry::NkGeoParameter &prm = mP->defs.params[(usize)i];
			// LE CONTRAT DE nkgui::SliderFloat (NkGuiWidgets.cpp) : la piste part du bord gauche de la ligne et prend
			// 55 % de sa largeur (40 px au moins) ; la poignee est a la valeur. Un point hors de la piste n'accroche
			// rien, et un glisser qui en sort dans l'image du clic perd le clic (mesure du 24/12, essais 5 et 6).
			const float32 piste = r.w * 0.55f > 40.f ? r.w * 0.55f : 40.f;
			if (part < 0.f) {
				const float32 v = mP->valeurs[(usize)i];
				part = prm.maxValue > prm.minValue ? (v - prm.minValue) / (prm.maxValue - prm.minValue) : 0.f;
				part = part < 0.f ? 0.f : (part > 1.f ? 1.f : part);
			}
			x = r.x + part * piste;
			y = r.y + 0.5f * r.h;
			return true;
		}

		void NkCsfReglages::OnUI(editorkit::NkEditorFrameContext &ec) {
			nkgui::NkGuiContext &ctx = ec.Ui();
			if (!mP || !mP->pret) {
				nkgui::Text(ctx, "Aucun personnage ouvert.");
				return;
			}
			const usize n = mP->defs.params.Size();
			mRects.Resize(n, NkRect{0.f, 0.f, 0.f, 0.f});
			mVisible.Resize(n, (uint8)0u);
			for (usize i = 0u; i < n; ++i)
				mVisible[i] = 0u;
			char ligne[160];
			// le nom du fichier seul (le chemin entier elargissait le panneau et faisait naitre une barre de
			// defilement)
			const char *fichier = mP->chemin.CStr();
			if (fichier)
				for (const char *c = fichier; *c; ++c)
					if (*c == '/' || *c == '\\')
						fichier = c + 1;
			NkSnprintf(ligne, sizeof(ligne), "Personnage : %s", (fichier && fichier[0]) ? fichier : "(nouveau)");
			nkgui::Text(ctx, ligne);
			if (nkgui::Button(ctx, "Tout remettre au neutre")) {
				mP->Reinitialiser();
				sale = true;
			}
			nkgui::Separator(ctx);
			// les categories, dans l'ordre de premiere apparition ; les deux premieres ouvertes au depart
			const char *cats[32];
			uint32 nc = 0u;
			for (usize i = 0u; i < n; ++i) {
				bool vu = false;
				for (uint32 c = 0u; c < nc && !vu; ++c)
					vu = Egal(cats[c], mP->defs.params[i].category);
				if (!vu && nc < 32u)
					cats[nc++] = mP->defs.params[i].category;
			}
			if (!mInit) {
				// (24/12) avec les cheveux, l'identite et les cheveux ouverts au depart (le crane replie : sans quoi la
				// colonne deborde). Ligne d'avant : mOuvert[c] = c < 2u;
				for (uint32 c = 0u; c < 32u; ++c)
					mOuvert[c] = cheveux ? c < 1u : c < 2u;
				mInit = true;
			}
			for (uint32 c = 0u; c < nc; ++c) {
				NkSnprintf(ligne, sizeof(ligne), "%s  %s", mOuvert[c] ? "[-]" : "[+]", NomCategorie(cats[c]));
				if (nkgui::Selectable(ctx, ligne, mOuvert[c]))
					mOuvert[c] = !mOuvert[c];
				for (usize i = 0u; i < n && mOuvert[c]; ++i) {
					// (24/12) la boucle s'arrete si la categorie est repliee (avant : « if (!mOuvert[c]) continue; »
					// sur la categorie, qui aurait aussi saute la categorie des cheveux placee apres l'identite)
					const geometry::NkGeoParameter &prm = mP->defs.params[i];
					if (!Egal(prm.category, cats[c]))
						continue;
					char nom[64];
					NomLisible(prm.id, nom, sizeof(nom));
					float32 v = mP->valeurs[i];
					if (nkgui::SliderFloat(ctx, nom, v, prm.minValue, prm.maxValue)) {
						if (v != mP->valeurs[i]) {
							mP->valeurs[i] = v;
							sale = true;
							NkPrintfOutput("[fenetre] curseur %s = %.6f\n", prm.id, (float64)v);
						}
					}
					// (24/12) le rectangle de la ligne du curseur est `layout.prevItem` : nkgui::SliderFloat
					// ne pose PAS `lastItemRect` (seul ButtonBehavior le fait, NkGuiContext.cpp), qui gardait donc
					// celui de l'en-tete de categorie au-dessus ; le banc visait l'en-tete et le curseur ne bougeait
					// pas (banc_fenetre2 : @c_graisse -> y = 153, l'en-tete « Identite », au lieu de y = 357). Ligne
					// d'avant : mRects[i] = ctx.lastItemRect;
					mRects[i] = ctx.layout.prevItem;
					mVisible[i] = 1u;
				}
				// (24/12) les cheveux, juste apres l'identite
				if (c == 0u && cheveux)
					ReglagesCheveux(ctx);
			}
		}

		// ── les cheveux (24/12) ───────────────────────────────────────────────────────────────
		void NkCsfReglages::ReglagesCheveux(nkgui::NkGuiContext &ctx) noexcept {
			mCheveuxVisibles = false;
			if (nkgui::Selectable(ctx, mCheveuxOuvert ? "[-]  Cheveux" : "[+]  Cheveux", mCheveuxOuvert))
				mCheveuxOuvert = !mCheveuxOuvert;
			if (!mCheveuxOuvert)
				return;
			mCheveuxVisibles = true;
			for (uint32 s = 0u; s < NkCsfCheveux::kNbStyles; ++s) {
				char l[80];
				NkSnprintf(l, sizeof(l), "      %s", NkCsfCheveux::LibelleStyle(s));
				if (nkgui::Selectable(ctx, l, cheveux->style == s) && cheveux->style != s)
					styleDemande = s;
				mRectStyle[s] = ctx.layout.prevItem;
			}
			if (cheveux->style == 0u)
				return;

			struct Reglage {
					const char *nom;
					float32 *v;
					float32 mn, mx;
			};

			const Reglage regl[3] = {{"Longueur", &cheveux->coiffure.longueur, 0.02f, 0.60f},
									 {"Eumélanine", &cheveux->coiffure.eumelanine, 0.f, 8.f},
									 {"Phéomélanine", &cheveux->coiffure.pheomelanine, 0.f, 2.f}};
			for (uint32 k = 0u; k < 3u; ++k) {
				float32 v = *regl[k].v;
				if (nkgui::SliderFloat(ctx, regl[k].nom, v, regl[k].mn, regl[k].mx) && v != *regl[k].v) {
					*regl[k].v = v;
					cheveux->sale = true;
					NkPrintfOutput("[fenetre] cheveux %u = %.6f\n", k, (float64)v);
				}
				mRectCheveux[k] = ctx.layout.prevItem;
			}
		}

		bool NkCsfReglages::PointStyle(uint32 i, float32 &x, float32 &y) const noexcept {
			if (!mCheveuxVisibles || i >= NkCsfCheveux::kNbStyles || mRectStyle[i].w <= 0.f)
				return false;
			x = mRectStyle[i].x + 0.5f * mRectStyle[i].w;
			y = mRectStyle[i].y + 0.5f * mRectStyle[i].h;
			return true;
		}

		bool NkCsfReglages::PointCheveux(const char *id, float32 part, float32 &x, float32 &y) const noexcept {
			if (!mCheveuxVisibles || !cheveux || cheveux->style == 0u)
				return false;
			const char *ids[3] = {"longueur", "eumelanine", "pheomelanine"};
			const float32 mn[3] = {0.02f, 0.f, 0.f}, mx[3] = {0.60f, 8.f, 2.f};
			const float32 val[3] = {cheveux->coiffure.longueur, cheveux->coiffure.eumelanine,
									cheveux->coiffure.pheomelanine};
			for (uint32 k = 0u; k < 3u; ++k) {
				if (!Egal(id, ids[k]))
					continue;
				const NkRect &r = mRectCheveux[k];
				if (r.w <= 0.f)
					return false;
				// le meme contrat que PointCurseur : la piste prend 55 % de la ligne (40 px au moins)
				const float32 piste = r.w * 0.55f > 40.f ? r.w * 0.55f : 40.f;
				if (part < 0.f) {
					part = (val[k] - mn[k]) / (mx[k] - mn[k]);
					part = part < 0.f ? 0.f : (part > 1.f ? 1.f : part);
				}
				x = r.x + part * piste;
				y = r.y + 0.5f * r.h;
				return true;
			}
			return false;
		}

	} // namespace studio
} // namespace nkentseu
