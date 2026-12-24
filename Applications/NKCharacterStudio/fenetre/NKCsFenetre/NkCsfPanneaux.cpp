// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/fenetre/NKCsFenetre/NkCsfPanneaux.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La vue 3D et les reglages de la fenetre du studio (voir NkCsfPanneaux.h).
// -----------------------------------------------------------------------------
#include "NKCsFenetre/NkCsfPanneaux.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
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
			V3 Moins(const V3 &a, const V3 &b) { return V3{a.x - b.x, a.y - b.y, a.z - b.z}; }
			float32 Point(const V3 &a, const V3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
			V3 Croix(const V3 &a, const V3 &b) { return V3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
			V3 Norme(const V3 &a) {
				const float32 l = math::NkSqrt(Point(a, a));
				return l > 1e-12f ? V3{a.x / l, a.y / l, a.z / l} : V3{0.f, 1.f, 0.f};
			}
			V3 Mul(const V3 &a, float32 s) { return V3{a.x * s, a.y * s, a.z * s}; }
			V3 Plus(const V3 &a, const V3 &b) { return V3{a.x + b.x, a.y + b.y, a.z + b.z}; }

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
				if (Egal(c, "identite")) return "Identité";
				if (Egal(c, "corps")) return "Corps";
				if (Egal(c, "crane")) return "Crâne et tête";
				if (Egal(c, "front")) return "Front";
				if (Egal(c, "pommettes")) return "Pommettes";
				if (Egal(c, "yeux")) return "Yeux";
				if (Egal(c, "nez")) return "Nez";
				if (Egal(c, "bouche")) return "Bouche";
				if (Egal(c, "machoire")) return "Mâchoire";
				if (Egal(c, "menton")) return "Menton";
				if (Egal(c, "oreilles")) return "Oreilles";
				if (Egal(c, "graisses")) return "Graisses du visage";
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
				mCible = math::NkVec3f(cx, NK_GuiKey_M.bmax.y - 0.13f, cz);
				mDist = 0.5f * 0.32f / t;
				mLacet = 0.25f;
				mTangage = 0.02f;
			} else {
				mCible = math::NkVec3f(cx, NK_GuiKey_M.bmin.y + 0.5f * h, cz);
				mDist = 0.5f * h * 1.12f / t;
				mLacet = mode == 2 ? 0.5f * kPi : 0.35f;
				mTangage = 0.05f;
			}
			mCadre = true;
		}

		void NkCsfVue3D::Preparer(const NkRect &a) noexcept {
			const NkCsfMaillage &M = mP->maillage;
			const float32 cle[6] = {mLacet, mTangage, mDist, mCible.x + mCible.y * 7.f + mCible.z * 13.f, a.w, a.h};
			bool memeCam = mVersion == mP->version;
			for (uint32 i = 0u; i < 6u && memeCam; ++i)
				memeCam = cle[i] == mCle[i];
			if (memeCam)
				return;
			mVersion = mP->version;
			for (uint32 i = 0u; i < 6u; ++i)
				mCle[i] = cle[i];
			// la camera orbitale
			const V3 cib{mCible.x, mCible.y, mCible.z};
			const float32 cp = math::NkCos(mTangage), sp = math::NkSin(mTangage);
			const V3 oeil = Plus(cib, V3{mDist * cp * math::NkSin(mLacet), mDist * sp, mDist * cp * math::NkCos(mLacet)});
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
				if (Egal(mP->defs.params[i].id, "africaine")) wa = mP->valeurs[i];
				else if (Egal(mP->defs.params[i].id, "asiatique")) ws = mP->valeurs[i];
				else if (Egal(mP->defs.params[i].id, "caucasienne")) wc = mP->valeurs[i];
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
			// les faces vues de face, triees de l'arriere vers l'avant (seaux sur 16 bits, deux passes de 8)
			mTmp.Clear();
			mCles.Clear();
			float32 zmin = 1e30f, zmax = 0.f;
			for (usize t = 0u; t + 2u < M.tri.Size(); t += 3u) {
				const uint32 ia = M.tri[t], ib = M.tri[t + 1u], ic = M.tri[t + 2u];
				const NkVec2 &A = mPts[ia], &NK_GuiKey_B = mPts[ib], &NK_GuiKey_C = mPts[ic];
				const float32 aire = (NK_GuiKey_B.x - NK_GuiKey_A.x) * (NK_GuiKey_C.y - NK_GuiKey_A.y) - (NK_GuiKey_B.y - NK_GuiKey_A.y) * (NK_GuiKey_C.x - NK_GuiKey_A.x);
				if (aire >= 0.f) // face de dos (l'ecran a son y vers le bas : le sens direct des OBJ donne une aire negative)
					continue;
				const float32 z = (mProf[ia] + mProf[ib] + mProf[ic]) * (1.f / 3.f);
				zmin = z < zmin ? z : zmin;
				zmax = z > zmax ? z : zmax;
				mTmp.PushBack((uint32)t);
			}
			const uint32 nt = (uint32)mTmp.Size();
			mCles.Resize(nt);
			const float32 et = zmax - zmin > 1e-6f ? zmax - zmin : 1e-6f;
			for (uint32 k = 0u; k < nt; ++k) {
				const uint32 t = mTmp[k];
				const float32 z = (mProf[NK_GuiKey_M.tri[t]] + mProf[NK_GuiKey_M.tri[t + 1u]] + mProf[NK_GuiKey_M.tri[t + 2u]]) * (1.f / 3.f);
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
			mIdx.Resize(nt * 3u);
			for (uint32 k = 0u; k < nt; ++k) {
				const uint32 t = mTmp[ordre[k]];
				mIdx[3u * k] = NK_GuiKey_M.tri[t];
				mIdx[3u * k + 1u] = NK_GuiKey_M.tri[t + 1u];
				mIdx[3u * k + 2u] = NK_GuiKey_M.tri[t + 2u];
			}
			trianglesPeints = nt;
		}

		void NkCsfVue3D::OnUI(editorkit::NkEditorFrameContext &ec) {
			nkgui::NkGuiContext &ctx = ec.Ui();
			float32 h = ctx.AvailHeight();
			// (24/12) la region d'un panneau ancre qui defile mesure 1 000 000 px de haut (NkEditorShell.cpp, le zoom par
			// zone) : la vue prend la hauteur QUI SE VOIT, coupee par le rectangle de decoupe. La premiere version prenait
			// AvailHeight seul : un cadre d'un million de pixels, le personnage hors de l'ecran (banc_fenetre1, avant.png).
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
				mCible = math::NkVec3f(mCible.x - ctx.input.mouseDelta.x * k * cl, mCible.y + ctx.input.mouseDelta.y * k,
									   mCible.z + ctx.input.mouseDelta.x * k * sl);
			}
			Preparer(a);
			dl.PushClipRect(a, true);
			// le sol : une ombre douce sous les pieds (une ellipse projetee)
			{
				const V3 cib{mCible.x, mCible.y, mCible.z};
				const float32 cp = math::NkCos(mTangage), sp = math::NkSin(mTangage);
				const V3 oeil = Plus(cib, V3{mDist * cp * math::NkSin(mLacet), mDist * sp, mDist * cp * math::NkCos(mLacet)});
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
			NkSnprintf(info, sizeof(info), "Taille %.2f m   Masse estimée %.0f kg", (float64)mP->maillage.size,
					   (float64)(mP->maillage.volume * 980.f));
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 64.f}, info);
			NkSnprintf(info, sizeof(info), "%u sommets, %u faces vues, reconstruit en %.1f ms",
					   (uint32)mP->maillage.p.Size(), trianglesPeints, (float64)mP->dureeMs);
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 44.f}, info);
			nkgui::TextAt(ctx, NkVec2{a.x + 12.f, a.y + a.h - 24.f},
						  "Glisser : tourner   Molette : rapprocher   Bouton du milieu : déplacer");
			dl.PopClipRect();
		}

		// =============================================================================================================
		NkCsfReglages::NkCsfReglages(NkCsfPersonnage *p) noexcept
			: editorkit::NkEditorPanel("Réglages", editorkit::NkEditorDockSide::NK_RIGHT), mP(p) {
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
			// 55 % de sa largeur (40 px au moins) ; la poignee est a la valeur. Un point hors de la piste n'accroche rien,
			// et un glisser qui en sort dans l'image du clic perd le clic (mesure du 24/12, essais 5 et 6).
			const float32 piste = r.w * 0.55f > 40.f ? r.w * 0.55f : 40.f;
			if (part < 0.f) {
				const float32 v = mP->valeurs[(usize)i];
				part = prm.mx > prm.mn ? (v - prm.mn) / (prm.mx - prm.mn) : 0.f;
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
			// le nom du fichier seul (le chemin entier elargissait le panneau et faisait naitre une barre de defilement)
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
				for (uint32 c = 0u; c < 32u; ++c)
					mOuvert[c] = c < 2u;
				mInit = true;
			}
			for (uint32 c = 0u; c < nc; ++c) {
				NkSnprintf(ligne, sizeof(ligne), "%s  %s", mOuvert[c] ? "[-]" : "[+]", NomCategorie(cats[c]));
				if (nkgui::Selectable(ctx, ligne, mOuvert[c]))
					mOuvert[c] = !mOuvert[c];
				if (!mOuvert[c])
					continue;
				for (usize i = 0u; i < n; ++i) {
					const geometry::NkGeoParameter &prm = mP->defs.params[i];
					if (!Egal(prm.category, cats[c]))
						continue;
					char nom[64];
					NomLisible(prm.id, nom, sizeof(nom));
					float32 v = mP->valeurs[i];
					if (nkgui::SliderFloat(ctx, nom, v, prm.mn, prm.mx)) {
						if (v != mP->valeurs[i]) {
							mP->valeurs[i] = v;
							sale = true;
							NkPrintfOutput("[fenetre] curseur %s = %.6f\n", prm.id, (float64)v);
						}
					}
					// (24/12, nkavatar-createur-2) le rectangle de la ligne du curseur est `layout.prevItem` : nkgui::SliderFloat
					// ne pose PAS `lastItemRect` (seul ButtonBehavior le fait, NkGuiContext.cpp), qui gardait donc celui
					// de l'en-tete de categorie au-dessus ; le banc visait l'en-tete et le curseur ne bougeait pas
					// (banc_fenetre2 : @c_graisse -> y = 153, l'en-tete « Identite », au lieu de y = 357). Ligne d'avant :
					// mRects[i] = ctx.lastItemRect;
					mRects[i] = ctx.layout.prevItem;
					mVisible[i] = 1u;
				}
			}
		}

	} // namespace studio
} // namespace nkentseu
