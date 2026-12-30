/**
 * @file main.cpp
 * @brief NkCaptureSprite (08/12/2026) : un personnage 3D (.glb) devient une FEUILLE de
 * @details sprites pour un jeu 2,5D, en deux cartes que les lampes du jeu eclairent :
 *            <nom>_non_eclaire.png : la couleur, SANS aucun eclairage, fond transparent ;
 *            <nom>_normale.png     : R droite, G HAUT, B vers l'oeil (octet = (n + 1) x 127,5, comme Unkeny) ;
 *            <nom>.txt             : la case, les clips, le pivot aux pieds, la main a chaque image.
 *          Outil generique : aucun nom de jeu ni de personnage. Sans fenetre, sans carte graphique : un tramage
 *          logiciel (NkCsRaster.h) sur le maillage que lit NkGLTFLoader (peau, formes du visage, clips du .glb).
 *
 *          Usage : NkCaptureSprite <fichier.glb> --sortie <dossier> --nom <nom> [options]
 *            --case <w> <h>          taille d'une case (defaut 384 512)    --colonnes <n> (defaut 10)
 *            --ppm <px par metre>    (defaut 240)    --angle <yaw degres> (0 = de face)   --pente <pitch degres>
 *            --clip <nom> <anim|-1> <images> <cadence>   (repetable ; -1 = pose fixe ou os tourne)
 *            --os <noeud> <x|y|z> <degres>   fait osciller un os (si le .glb n'a pas de clip)
 *            --poids <forme>=<valeur>,...    les poids du visage (noms des formes du .glb, ou leur indice)
 *            --main <noeud>          l'os dont on note la position (defaut : main_d)
 *            --selftest              le banc : sphere temoin, barre a deux os, six criteres
 *          Les VETEMENTS sont des maillages du .glb : une couleur peinte sur la peau ne cache rien dans la carte de
 *          normales, l'outil n'en propose donc pas.
 *          Variable : NK_CS_MUTATION = g_inverse | lumiere | sans_bord | os_fige (contre-epreuves du banc).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NkCsRaster.h"

using namespace nkentseu;
using namespace nkentseu::capturesprite;
using namespace nkentseu::renderer;

namespace {
	int32 gMutation = NK_CS_MUT_AUCUNE;

	void Dire(const char *s) {
		NkPrintln("{}", NkString(s));
	}

	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	float32 Nombre(const char *s) {
		float64 v = 0, f = 0.1;
		bool neg = false, apres = false;
		if (*s == '-') {
			neg = true;
			++s;
		}
		for (; *s; ++s) {
			if (*s == '.' || *s == ',') {
				apres = true;
			} else if (*s >= '0' && *s <= '9') {
				if (!apres)
					v = v * 10 + (*s - '0');
				else {
					v += (*s - '0') * f;
					f *= 0.1;
				}
			}
		}
		return (float32)(neg ? -v : v);
	}

	struct Clip {
			NkString nom;
			int32 anim = -1;
			int32 images = 1;
			float32 cadence = 12.f;
			int32 premiere = 0;
	};

	struct Reglages {
			NkString glb, sortie, nom;
			int32 w = 384, h = 512, colonnes = 10;
			float32 ppm = 240.f, yaw = 0.f, pitch = 0.f;
			NkVector<Clip> clips;
			NkString os, axe;
			float32 osDegres = 0.f;
			NkString poids;
			NkString main = NkString("main_d");
	};

	// ── Quaternion minimal pour faire tourner un os ─────────────────────────
	void QuatAxe(const char *axe, float32 degres, float32 q[4]) {
		const float32 a = degres * 0.5f * 0.017453292519943295f;
		const float32 s = math::NkSin(a);
		q[0] = q[1] = q[2] = 0.f;
		if (axe[0] == 'x')
			q[0] = s;
		else if (axe[0] == 'z')
			q[2] = s;
		else
			q[1] = s;
		q[3] = math::NkCos(a);
	}

	void QuatMul(const float32 a[4], const float32 b[4], float32 o[4]) {
		o[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
		o[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
		o[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
		o[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
	}

	// Convention d'index de NkMat4f : m[colonne][ligne] (la translation est en m[3][0..2]). Verifiee par le banc.
	float32 M(const NkMat4f &m, int r, int c) {
		return m[c][r];
	}

	// Un noeud ecrit en `matrix` n'est PAS anime par NkGLTFLoader (EvaluateGLTFPose et EvaluateGLTFWorldJoints
	// reprennent la matrice du fichier et ignorent le canal) : le defaut des os qui ne bougeaient pas.
	// On decompose donc chaque matrice en T, R, S (os_fige : on ne le fait pas, contre-epreuve du banc S6).
	bool gOsFige = false;

	void DecomposerNoeuds(NkGLTFMeshData &d) {
		if (gOsFige)
			return;
		for (uint32 i = 0; i < (uint32)d.nodes.Size(); ++i) {
			NkGLTFNode &n = d.nodes[i];
			if (!n.hasMatrix)
				continue;
			const NkMat4f &a = n.matrix;
			float32 s[3];
			for (int c = 0; c < 3; ++c) {
				s[c] = math::NkSqrt(M(a, 0, c) * M(a, 0, c) + M(a, 1, c) * M(a, 1, c) + M(a, 2, c) * M(a, 2, c));
				if (s[c] < 1.0e-12f)
					s[c] = 1.f;
			}
			const float32 r00 = M(a, 0, 0) / s[0], r10 = M(a, 1, 0) / s[0], r20 = M(a, 2, 0) / s[0];
			const float32 r01 = M(a, 0, 1) / s[1], r11 = M(a, 1, 1) / s[1], r21 = M(a, 2, 1) / s[1];
			const float32 r02 = M(a, 0, 2) / s[2], r12 = M(a, 1, 2) / s[2], r22 = M(a, 2, 2) / s[2];
			float32 q[4];
			const float32 tr = r00 + r11 + r22;
			if (tr > 0.f) {
				const float32 k = math::NkSqrt(tr + 1.f) * 2.f;
				q[3] = 0.25f * k;
				q[0] = (r21 - r12) / k;
				q[1] = (r02 - r20) / k;
				q[2] = (r10 - r01) / k;
			} else if (r00 > r11 && r00 > r22) {
				const float32 k = math::NkSqrt(1.f + r00 - r11 - r22) * 2.f;
				q[3] = (r21 - r12) / k;
				q[0] = 0.25f * k;
				q[1] = (r01 + r10) / k;
				q[2] = (r02 + r20) / k;
			} else if (r11 > r22) {
				const float32 k = math::NkSqrt(1.f + r11 - r00 - r22) * 2.f;
				q[3] = (r02 - r20) / k;
				q[0] = (r01 + r10) / k;
				q[1] = 0.25f * k;
				q[2] = (r12 + r21) / k;
			} else {
				const float32 k = math::NkSqrt(1.f + r22 - r00 - r11) * 2.f;
				q[3] = (r10 - r01) / k;
				q[0] = (r02 + r20) / k;
				q[1] = (r12 + r21) / k;
				q[2] = 0.25f * k;
			}
			n.translation = {M(a, 0, 3), M(a, 1, 3), M(a, 2, 3)};
			n.rotation = {q[0], q[1], q[2], q[3]};
			n.scale = {s[0], s[1], s[2]};
			n.hasMatrix = false;
		}
	}

	struct Modele {
			NkGLTFMeshData d;
			NkCsScene s;
			int32 osAnim = -1;
	};

	bool ChargerModele(const Reglages &R, Modele &m) {
		if (!LoadGLTF(NkString(R.glb), m.d) || !m.d.IsValid()) {
			Dire("[ECHEC] .glb illisible");
			return false;
		}
		DecomposerNoeuds(m.d);
		NkCsScene &s = m.s;
		const uint32 nV = (uint32)m.d.vertices.Size();
		for (uint32 i = 0; i < (uint32)m.d.images.Size(); ++i) {
			NkCsTex t;
			if (m.d.images[i].valid) {
				t.px = m.d.images[i].decoded.Pixels();
				t.w = m.d.images[i].decoded.Width();
				t.h = m.d.images[i].decoded.Height();
				t.canaux = m.d.images[i].decoded.Channels();
			}
			s.tex.PushBack(t);
		}
		for (uint32 i = 0; i < (uint32)m.d.materials.Size(); ++i) {
			const NkGLTFMaterial &g = m.d.materials[i];
			NkCsMat c;
			c.image = g.baseColorImage;
			for (int q = 0; q < 4; ++q)
				c.fac[q] = g.baseColorFactor[q];
			c.coupe = g.alphaMode == 1 ? g.alphaCutoff : (g.alphaMode == 2 ? 0.5f : 0.f);
			s.mats.PushBack(c);
		}
		NkCsMat vide;
		s.mats.PushBack(vide);
		s.v.Resize(nV);
		for (uint32 i = 0; i < nV; ++i) {
			s.v[i].uv[0] = m.d.vertices[i].uv.x;
			s.v[i].uv[1] = m.d.vertices[i].uv.y;
		}
		// triangles : l'enroulement est sans importance (double face)
		for (uint32 k = 0; k < (uint32)m.d.subMeshes.Size(); ++k) {
			const NkSubMesh &sm = m.d.subMeshes[k];
			int32 mi = k < m.d.subMeshMaterial.Size() ? m.d.subMeshMaterial[k] : -1;
			if (mi < 0)
				mi = (int32)s.mats.Size() - 1;
			for (uint32 j = 0; j + 2u < sm.indexCount; j += 3u) {
				for (uint32 q = 0; q < 3u; ++q)
					s.idx.PushBack(m.d.indices[sm.firstIndex + j + q] + sm.baseVertex);
				s.triMat.PushBack((uint32)mi);
			}
		}
		return true;
	}

	// Pose le visage : `forme=valeur,...` (nom ou indice) -> poids du maillage.
	void PoidsVisage(const Modele &m, const NkString &txt, NkVector<float32> &w) {
		w.Resize(m.d.morphTargets.Size());
		for (uint32 i = 0; i < (uint32)w.Size(); ++i)
			w[i] = i < m.d.morphDefaultWeights.Size() ? m.d.morphDefaultWeights[i] : 0.f;
		const char *p = txt.CStr();
		while (*p) {
			char nom[96];
			uint32 n = 0;
			while (*p && *p != '=' && *p != ',' && n < 95)
				nom[n++] = *p++;
			nom[n] = 0;
			float32 v = 1.f;
			if (*p == '=') {
				++p;
				char num[32];
				uint32 q = 0;
				while (*p && *p != ',' && q < 31)
					num[q++] = *p++;
				num[q] = 0;
				v = Nombre(num);
			}
			if (*p == ',')
				++p;
			int32 cible = -1;
			for (uint32 i = 0; i < (uint32)m.d.morphNames.Size(); ++i)
				if (Egal(m.d.morphNames[i].CStr(), nom))
					cible = (int32)i;
			if (cible < 0 && nom[0] >= '0' && nom[0] <= '9')
				cible = (int32)Nombre(nom);
			if (cible >= 0 && (uint32)cible < (uint32)w.Size())
				w[(uint32)cible] = v;
			else if (n > 0) {
				char l[200];
				NkSnprintf(l, sizeof(l), "[AVERTISSEMENT] forme inconnue : %s", nom);
				Dire(l);
			}
		}
	}

	// Les sommets (position, normale) a l'image `t` : formes, puis peau. Rend la main (monde) du noeud demande.
	bool PoserModele(Modele &m, const Reglages &R, const Clip &c, int32 k, const NkVector<float32> &poids,
					 float32 main[3]) {
		NkGLTFMeshData &d = m.d;
		const float32 t = c.cadence > 0.f ? (float32)k / c.cadence : 0.f;
		NkVector<NkMat4f> os, monde;
		NkVector<int32> parents;
		const uint32 nV = (uint32)d.vertices.Size();
		// os qui oscille (clip -1 seulement)
		// Un os qui oscille : une animation synthetique (un canal de rotation) ajoutee une fois au modele.
		int32 anim = c.anim;
		if (anim < 0 && R.os.Length() > 0) {
			if (m.osAnim < 0) {
				int32 noeudOs = -1;
				for (uint32 i = 0; i < (uint32)d.nodes.Size(); ++i)
					if (Egal(d.nodes[i].name.CStr(), R.os.CStr()))
						noeudOs = (int32)i;
				if (noeudOs < 0) {
					Dire("[ECHEC] os inconnu");
					return false;
				}
				NkGLTFAnimation an;
				an.name = NkString("os_synthetique");
				NkGLTFAnimChannel ch;
				ch.node = noeudOs;
				ch.path = NkGLTFPath::NK_GLTFPath_Rotation;
				ch.interp = NkGLTFInterp::NK_GLTFInterp_Linear;
				ch.fileInterp = NkGLTFInterp::NK_GLTFInterp_Linear;
				const NkVec4f q0 = d.nodes[(uint32)noeudOs].rotation;
				const float32 qo[4] = {q0.x, q0.y, q0.z, q0.w};
				const int32 n = c.images > 0 ? c.images : 1;
				for (int32 j = 0; j <= n; ++j) {
					float32 qa[4], qn[4];
					QuatAxe(R.axe.CStr(), R.osDegres * math::NkSin(6.283185307f * (float32)j / (float32)n), qa);
					QuatMul(qa, qo, qn);
					ch.times.PushBack((float32)j / (c.cadence > 0.f ? c.cadence : 1.f));
					ch.values.PushBack({qn[0], qn[1], qn[2], qn[3]});
				}
				an.duration = (float32)n / (c.cadence > 0.f ? c.cadence : 1.f);
				an.channels.PushBack(ch);
				d.animations.PushBack(an);
				m.osAnim = (int32)d.animations.Size() - 1;
			}
			anim = m.osAnim;
		}
		const bool peau = d.isSkinned;
		bool ok = !peau || EvaluateGLTFPose(d, anim, t, os);
		if (peau)
			EvaluateGLTFWorldJoints(d, anim, t, monde, parents);
		if (!ok)
			return false;
		// formes (avant la peau)
		NkVector<NkVertexSkinned> morphS;
		NkVector<NkVertex3D> morphF;
		bool morphe = false;
		if (d.hasMorphs && poids.Size() > 0) {
			morphe = peau ? ApplyGLTFMorphCPUSkinned(d, poids.Data(), (uint32)poids.Size(), morphS)
						  : ApplyGLTFMorphCPU(d, poids.Data(), (uint32)poids.Size(), morphF);
		}
		for (uint32 i = 0; i < nV; ++i) {
			const NkVertex3D &v0 = morphe ? (peau ? (const NkVertex3D &)morphS[i] : morphF[i])
										  : (peau ? (const NkVertex3D &)d.skinnedVertices[i] : d.vertices[i]);
			float32 p[3] = {v0.pos.x, v0.pos.y, v0.pos.z}, n[3] = {v0.normal.x, v0.normal.y, v0.normal.z};
			if (peau) {
				const NkVertexSkinned &sv = d.skinnedVertices[i];
				float32 op[3] = {0, 0, 0}, on[3] = {0, 0, 0};
				for (int q = 0; q < 4; ++q) {
					const float32 w = sv.boneWeight[q];
					if (w <= 0.f)
						continue;
					const uint32 j = (uint32)(sv.boneIdx[q] + 0.5f);
					if (j >= (uint32)os.Size())
						continue;
					const NkMat4f &J = os[j];
					for (int r = 0; r < 3; ++r) {
						op[r] += w * (M(J, r, 0) * p[0] + M(J, r, 1) * p[1] + M(J, r, 2) * p[2] + M(J, r, 3));
						on[r] += w * (M(J, r, 0) * n[0] + M(J, r, 1) * n[1] + M(J, r, 2) * n[2]);
					}
				}
				for (int r = 0; r < 3; ++r) {
					p[r] = op[r];
					n[r] = on[r];
				}
			}
			const float32 l = math::NkSqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
			for (int r = 0; r < 3; ++r) {
				m.s.v[i].p[r] = p[r];
				m.s.v[i].n[r] = l > 1.0e-12f ? n[r] / l : (r == 2 ? 1.f : 0.f);
			}
		}
		main[0] = main[1] = main[2] = 0.f;
		for (uint32 j = 0; j < (uint32)d.skinJoints.Size() && j < (uint32)monde.Size(); ++j) {
			const int32 nd = d.skinJoints[j];
			if (nd >= 0 && (uint32)nd < (uint32)d.nodes.Size() &&
				Egal(d.nodes[(uint32)nd].name.CStr(), R.main.CStr())) {
				main[0] = M(monde[j], 0, 3);
				main[1] = M(monde[j], 1, 3);
				main[2] = M(monde[j], 2, 3);
			}
		}
		return true;
	}

	bool EcrirePng(const NkVector<uint8> &px, int32 W, int32 H, const NkString &chemin) {
		NkImage png;
		if (!png.Create((uint32)W, (uint32)H, math::NkColor(0, 0, 0, 0), 4))
			return false;
		uint8 *o = png.Pixels();
		for (uint32 i = 0; i < (uint32)W * (uint32)H * 4u; ++i)
			o[i] = px[i];
		return png.Save(chemin.CStr());
	}

	// Copie la case k dans la feuille.
	void PoserCase(NkVector<uint8> &feuille, int32 FW, const uint8 *cas, const Reglages &R, int32 k) {
		const int32 col = k % R.colonnes, lig = k / R.colonnes;
		for (int32 y = 0; y < R.h; ++y)
			for (int32 x = 0; x < R.w; ++x)
				for (int32 q = 0; q < 4; ++q)
					feuille[(((uint32)(lig * R.h + y)) * (uint32)FW + (uint32)(col * R.w + x)) * 4u + (uint32)q] =
						cas[((uint32)y * (uint32)R.w + (uint32)x) * 4u + (uint32)q];
	}

	int Capturer(Modele &m, const Reglages &R) {
		int32 total = 0;
		for (uint32 i = 0; i < (uint32)R.clips.Size(); ++i)
			total += R.clips[i].images;
		const int32 lignes = (total + R.colonnes - 1) / R.colonnes;
		const int32 FW = R.colonnes * R.w, FH = lignes * R.h;
		NkVector<uint8> fc, fn;
		fc.Resize((uint32)FW * (uint32)FH * 4u);
		fn.Resize((uint32)FW * (uint32)FH * 4u);
		for (uint32 i = 0; i < (uint32)fc.Size(); ++i)
			fc[i] = fn[i] = 0;
		NkVector<uint8> cc, cn;
		cc.Resize((uint32)R.w * (uint32)R.h * 4u);
		cn.Resize((uint32)R.w * (uint32)R.h * 4u);
		NkCsCamera cam;
		cam.yaw = R.yaw;
		cam.pitch = R.pitch;
		cam.ppm = R.ppm;
		cam.w = R.w;
		cam.h = R.h;
		cam.mutation = gMutation;
		NkVector<float32> poids;
		if (R.poids.Length() > 0)
			PoidsVisage(m, R.poids, poids);
		float32 pvx, pvy;
		CsPivot(cam, pvx, pvy);
		NkString txt;
		char l[320];
		NkSnprintf(l, sizeof(l),
				   "feuille %d %d\ncase %d %d\ncolonnes %d\nimages %d\npixels_par_metre %.3f\nangle %.2f\npente "
				   "%.2f\npivot %.1f %.1f\n",
				   FW, FH, R.w, R.h, R.colonnes, total, (float64)R.ppm, (float64)R.yaw, (float64)R.pitch, (float64)pvx,
				   (float64)pvy);
		txt += NkString(l);
		for (uint32 i = 0; i < (uint32)R.clips.Size(); ++i) {
			NkSnprintf(l, sizeof(l), "clip %s %d %d %.2f\n", R.clips[i].nom.CStr(), R.clips[i].premiere,
					   R.clips[i].images, (float64)R.clips[i].cadence);
			txt += NkString(l);
		}
		int32 k = 0;
		for (uint32 ci = 0; ci < (uint32)R.clips.Size(); ++ci)
			for (int32 j = 0; j < R.clips[ci].images; ++j, ++k) {
				float32 main[3];
				if (!PoserModele(m, R, R.clips[ci], j, poids, main)) {
					Dire("[ECHEC] pose");
					return 1;
				}
				CsRendreCase(m.s, cam, cc.Data(), cn.Data());
				PoserCase(fc, FW, cc.Data(), R, k);
				PoserCase(fn, FW, cn.Data(), R, k);
				float32 mv[3];
				CsVue(cam, main, mv);
				NkSnprintf(l, sizeof(l), "main %d %.2f %.2f\n", k, (float64)(pvx + mv[0] * R.ppm),
						   (float64)(pvy - mv[1] * R.ppm));
				txt += NkString(l);
			}
		const NkString base = R.sortie + NkString("/") + R.nom;
		const bool a = EcrirePng(fc, FW, FH, base + NkString("_non_eclaire.png"));
		const bool b = EcrirePng(fn, FW, FH, base + NkString("_normale.png"));
		const bool c = NkFile::WriteAllText((base + NkString(".txt")).CStr(), txt.CStr());
		NkSnprintf(l, sizeof(l), "%s : %d images, feuille %d x %d", a && b && c ? "ecrit" : "[ECHEC] ecriture", total,
				   FW, FH);
		Dire(l);
		return a && b && c ? 0 : 1;
	}

	// ── LE BANC ─────────────────────────────────────────────────────────────
	// Sphere temoin de rayon 0,5 m a 200 px/m : disque de 100 px. 128 x 64 facettes.
	void FaireSphere(NkCsScene &s, float32 rayon, float32 hautCentre) {
		const int32 NU = 128, NV = 64;
		for (int32 j = 0; j <= NV; ++j)
			for (int32 i = 0; i <= NU; ++i) {
				const float32 th = 3.14159265f * (float32)j / (float32)NV, ph = 6.2831853f * (float32)i / (float32)NU;
				NkCsVert v;
				v.n[0] = math::NkSin(th) * math::NkCos(ph);
				v.n[1] = math::NkCos(th);
				v.n[2] = math::NkSin(th) * math::NkSin(ph);
				for (int q = 0; q < 3; ++q)
					v.p[q] = v.n[q] * rayon;
				v.p[1] += hautCentre;
				v.uv[0] = v.uv[1] = 0.f;
				s.v.PushBack(v);
			}
		for (int32 j = 0; j < NV; ++j)
			for (int32 i = 0; i < NU; ++i) {
				const uint32 a = (uint32)(j * (NU + 1) + i), b = a + 1u, c = a + (uint32)(NU + 1), d = c + 1u;
				s.idx.PushBack(a);
				s.idx.PushBack(c);
				s.idx.PushBack(b);
				s.triMat.PushBack(0);
				s.idx.PushBack(b);
				s.idx.PushBack(c);
				s.idx.PushBack(d);
				s.triMat.PushBack(0);
			}
		NkCsMat m;
		m.fac[0] = 0.8f;
		m.fac[1] = 0.5f;
		m.fac[2] = 0.3f;
		s.mats.PushBack(m);
	}

	bool MemesOctets(const NkVector<uint8> &a, const NkVector<uint8> &b) {
		if (a.Size() != b.Size())
			return false;
		for (uint32 i = 0; i < (uint32)a.Size(); ++i)
			if (a[i] != b[i])
				return false;
		return true;
	}

	int BancSelftest(const Reglages &R0) {
		int rouge = 0;
		char l[300];
		// (0) la convention de matrice que la peau suppose
		{
			const NkMat4f T = NkMat4f::Translate({1.f, 2.f, 3.f});
			const bool bon = M(T, 0, 3) == 1.f && M(T, 1, 3) == 2.f && M(T, 2, 3) == 3.f;
			Dire(bon ? "[VERT] M0 convention de matrice : translation en m[3][0..2]"
					 : "[ROUGE] M0 convention de matrice");
			rouge |= bon ? 0 : 1;
		}
		NkCsCamera cam;
		cam.w = 256;
		cam.h = 256;
		cam.ppm = 200.f;
		cam.mutation = gMutation;
		NkCsScene s;
		FaireSphere(s, 0.5f, 0.5f);
		const uint32 N = (uint32)cam.w * (uint32)cam.h * 4u;
		NkVector<uint8> c1, n1, c2, n2, c3, n3;
		c1.Resize(N);
		n1.Resize(N);
		c2.Resize(N);
		n2.Resize(N);
		c3.Resize(N);
		n3.Resize(N);
		cam.lumiere[0] = -1.f;
		cam.lumiere[1] = 0.f;
		cam.lumiere[2] = 0.5f;
		CsRendreCase(s, cam, c1.Data(), n1.Data());
		CsRendreCase(s, cam, c2.Data(), n2.Data()); // la meme : au bit
		cam.lumiere[0] = 1.f;
		CsRendreCase(s, cam, c3.Data(), n3.Data()); // la lumiere tourne
		// S1 : erreur de normale
		{
			float32 cx, cy;
			CsPivot(cam, cx, cy);
			const float32 R = 100.f, ccy = cy - 100.f;
			float64 pire = 0.0;
			uint32 compte = 0;
			for (int32 y = 0; y < cam.h; ++y)
				for (int32 x = 0; x < cam.w; ++x) {
					const float32 dx = ((float32)x + 0.5f - cx), dy = (ccy - ((float32)y + 0.5f));
					const float32 r = math::NkSqrt(dx * dx + dy * dy);
					if (r > R - 2.f)
						continue;
					const uint32 k = ((uint32)y * (uint32)cam.w + (uint32)x) * 4u;
					if (n1[k + 3] == 0) {
						pire = 180.0;
						continue;
					}
					const float32 ex = dx / R, ey = dy / R, ez = math::NkSqrt(1.f - ex * ex - ey * ey);
					float32 gx = (float32)n1[k] / 127.5f - 1.f, gy = (float32)n1[k + 1] / 127.5f - 1.f,
							gz = (float32)n1[k + 2] / 127.5f - 1.f;
					const float32 gl = math::NkSqrt(gx * gx + gy * gy + gz * gz);
					float32 d = (gx * ex + gy * ey + gz * ez) / (gl > 0.f ? gl : 1.f);
					d = d > 1.f ? 1.f : (d < -1.f ? -1.f : d);
					const float64 deg = (float64)math::NkAcos(d) * 57.29577951308232;
					if (deg > pire)
						pire = deg;
					++compte;
				}
			NkSnprintf(l, sizeof(l), "%s S1 normale de la sphere : pire ecart %.3f deg sur %u pixels (<= 3)",
					   pire <= 3.0 ? "[VERT]" : "[ROUGE]", pire, compte);
			Dire(l);
			rouge |= pire <= 3.0 ? 0 : 1;
		}
		// S2 : meme alpha, relu dans les PNG
		{
			NkString dos = R0.sortie.Length() > 0 ? R0.sortie : NkString(".");
			const bool a = EcrirePng(c1, cam.w, cam.h, dos + NkString("/banc_sphere_non_eclaire.png"));
			const bool b = EcrirePng(n1, cam.w, cam.h, dos + NkString("/banc_sphere_normale.png"));
			NkImage ic, in;
			bool ok = a && b && ic.Load((dos + NkString("/banc_sphere_non_eclaire.png")).CStr(), 4) &&
					  in.Load((dos + NkString("/banc_sphere_normale.png")).CStr(), 4);
			uint32 diff = 0, couvert = 0;
			if (ok)
				for (uint32 i = 0; i < (uint32)cam.w * (uint32)cam.h; ++i) {
					diff += ic.Pixels()[i * 4u + 3u] != in.Pixels()[i * 4u + 3u];
					couvert += ic.Pixels()[i * 4u + 3u] != 0;
				}
			NkSnprintf(l, sizeof(l),
					   "%s S2 alpha identique entre les deux cartes (PNG relus) : %u differents sur %u couverts",
					   ok && diff == 0 && couvert > 1000 ? "[VERT]" : "[ROUGE]", diff, couvert);
			Dire(l);
			rouge |= ok && diff == 0 && couvert > 1000 ? 0 : 1;
		}
		// S3 : couleur inchangee quand la lumiere tourne
		{
			const bool ok = MemesOctets(c1, c3);
			NkSnprintf(l, sizeof(l), "%s S3 couleur inchangee au bit quand la lumiere tourne",
					   ok ? "[VERT]" : "[ROUGE]");
			Dire(l);
			rouge |= ok ? 0 : 1;
		}
		// S4 : deux captures identiques au bit
		{
			const bool ok = MemesOctets(c1, c2) && MemesOctets(n1, n2);
			NkSnprintf(l, sizeof(l), "%s S4 deux captures identiques au bit (couleur et normales)",
					   ok ? "[VERT]" : "[ROUGE]");
			Dire(l);
			rouge |= ok ? 0 : 1;
		}
		// S5 : une sphere plus grande que la case : le bord de 2 px reste transparent, aucune case ne deborde
		{
			NkCsCamera big = cam;
			big.ppm = 600.f;
			NkCsScene s2;
			FaireSphere(s2, 0.5f, 0.2f);
			CsRendreCase(s2, big, c1.Data(), n1.Data());
			uint32 sale = 0, couvert = 0;
			for (int32 y = 0; y < big.h; ++y)
				for (int32 x = 0; x < big.w; ++x) {
					const uint32 k = ((uint32)y * (uint32)big.w + (uint32)x) * 4u;
					couvert += c1[k + 3] != 0;
					const bool bord = x < big.bord || y < big.bord || x >= big.w - big.bord || y >= big.h - big.bord;
					if (bord && (c1[k + 3] != 0 || n1[k + 3] != 0))
						++sale;
				}
			NkSnprintf(
				l, sizeof(l),
				"%s S5 aucune case ne deborde : %u pixels dans le bord de 2 px, %u couverts (la sphere sature la case)",
				sale == 0 && couvert > 20000 ? "[VERT]" : "[ROUGE]", sale, couvert);
			Dire(l);
			rouge |= sale == 0 && couvert > 20000 ? 0 : 1;
		}
		// S6 : un os qui tourne deplace le bout de la barre. Squelette de 2 os en memoire (le 2e ecrit en `matrix`,
		// comme le fichier d'avatar), barre skinnee sur l'os 2 ; rotation de 40 deg autour de z : le bout (0, 2, 0)
		// doit etre a (-sin 40, 1 + cos 40, 0), calcule a la main, a 1 px pres a 240 px/m.
		{
			Modele *mo = new Modele();
			NkGLTFNode n0, n1;
			n0.name = NkString("base");
			n0.children.PushBack(1);
			n1.name = NkString("os2");
			n1.hasMatrix = true;
			n1.matrix = NkMat4f::Translate({0.f, 1.f, 0.f});
			mo->d.nodes.PushBack(n0);
			mo->d.nodes.PushBack(n1);
			mo->d.isSkinned = true;
			mo->d.skinJoints.PushBack(0);
			mo->d.skinJoints.PushBack(1);
			mo->d.inverseBind.PushBack(NkMat4f::Identity());
			mo->d.inverseBind.PushBack(NkMat4f::Translate({0.f, -1.f, 0.f}));
			for (int q = 0; q < 2; ++q) {
				NkVertex3D v;
				v.pos = {0.f, q == 0 ? 0.f : 2.f, 0.f};
				v.normal = {0.f, 0.f, 1.f};
				mo->d.vertices.PushBack(v);
				NkVertexSkinned sv;
				sv.pos = v.pos;
				sv.normal = v.normal;
				for (int w = 0; w < 4; ++w) {
					sv.boneIdx[w] = 0.f;
					sv.boneWeight[w] = 0.f;
				}
				sv.boneIdx[0] = q == 0 ? 0.f : 1.f;
				sv.boneWeight[0] = 1.f;
				mo->d.skinnedVertices.PushBack(sv);
			}
			mo->s.v.Resize(2);
			DecomposerNoeuds(mo->d);
			Reglages R6;
			R6.os = NkString("os2");
			R6.axe = NkString("z");
			R6.osDegres = 40.f;
			Clip c6;
			c6.images = 4;
			c6.cadence = 4.f;
			NkVector<float32> sansPoids;
			float32 main6[3];
			const bool pose = PoserModele(*mo, R6, c6, 1, sansPoids, main6);
			const float32 ex = -math::NkSin(0.6981317f), ey = 1.f + math::NkCos(0.6981317f);
			const float32 dx = mo->s.v[1].p[0] - ex, dy = mo->s.v[1].p[1] - ey, dz = mo->s.v[1].p[2];
			const float32 ecart = math::NkSqrt(dx * dx + dy * dy + dz * dz) * 240.f;
			NkSnprintf(l, sizeof(l),
					   "%s S6 un os qui tourne de 40 deg : bout en (%.4f %.4f %.4f) m, attendu (%.4f %.4f 0), ecart "
					   "%.3f px (<= 1)",
					   pose && ecart <= 1.f ? "[VERT]" : "[ROUGE]", (float64)mo->s.v[1].p[0], (float64)mo->s.v[1].p[1],
					   (float64)mo->s.v[1].p[2], (float64)ex, (float64)ey, (float64)ecart);
			Dire(l);
			rouge |= pose && ecart <= 1.f ? 0 : 1;
			delete mo;
		}
		Dire(rouge == 0 ? "=== BANC VERT ===" : "=== BANC ROUGE ===");
		return rouge;
	}

	// --moyennes <png> : la luminance moyenne de la moitie gauche et de la moitie droite du CORPS (les pixels
	// qui different du coin haut gauche, pris pour le fond). Sert de critere aux essais d'eclairage.
	// Avec un second png (la meme photo sans le personnage), le corps est ce qui en differe.
	int Moyennes(const char *chemin, const char *fond) {
		NkImage im, fd;
		if (!im.Load(chemin, 4) ||
			(fond != nullptr && (!fd.Load(fond, 4) || fd.Width() != im.Width() || fd.Height() != im.Height()))) {
			Dire("[ECHEC] png illisible");
			return 1;
		}
		const uint32 w = im.Width(), h = im.Height();
		const uint8 *p = im.Pixels();
		float64 somme[2] = {0.0, 0.0};
		uint32 n[2] = {0, 0};
		for (uint32 y = 0; y < h; ++y)
			for (uint32 x = 0; x < w; ++x) {
				const uint8 *c = p + ((size_t)y * w + x) * 4u;
				const uint8 *r = fond != nullptr ? fd.Pixels() + ((size_t)y * w + x) * 4u : p;
				const int32 d = (c[0] > r[0] ? c[0] - r[0] : r[0] - c[0]) + (c[1] > r[1] ? c[1] - r[1] : r[1] - c[1]) +
								(c[2] > r[2] ? c[2] - r[2] : r[2] - c[2]);
				if (d <= 6)
					continue;
				const uint32 moitie = x < w / 2u ? 0u : 1u;
				somme[moitie] += ((float64)c[0] + c[1] + c[2]) / 3.0;
				++n[moitie];
			}
		char l[200];
		const float64 g = n[0] ? somme[0] / n[0] : 0.0, dr = n[1] ? somme[1] / n[1] : 0.0;
		NkSnprintf(l, sizeof(l), "gauche %.3f (%u px) droite %.3f (%u px) gauche-droite %.3f", g, n[0], dr, n[1],
				   g - dr);
		Dire(l);
		return 0;
	}

	int Usage() {
		Dire("usage : NkCaptureSprite <fichier.glb> --sortie <dossier> --nom <nom> [--case w h] [--colonnes n] [--ppm "
			 "p] [--angle a] [--pente a]");
		Dire(
			"        [--clip nom anim images cadence]... [--os noeud axe degres] [--poids forme=v,...] [--main noeud]");
		Dire("        NkCaptureSprite --selftest [--sortie <dossier>]");
		return 2;
	}
} // namespace

int main(int argc, char **argv) {
	Reglages R;
	bool banc = false;
	const char *mu = env::GetEnvVar("NK_CS_MUTATION");
	if (mu && Egal(mu, "g_inverse"))
		gMutation = NK_CS_MUT_G_INVERSE;
	else if (mu && Egal(mu, "lumiere"))
		gMutation = NK_CS_MUT_LUMIERE;
	else if (mu && Egal(mu, "sans_bord"))
		gMutation = NK_CS_MUT_SANS_BORD;
	else if (mu && Egal(mu, "os_fige"))
		gOsFige = true;
	R.sortie = NkString(".");
	for (int a = 1; a < argc; ++a) {
		const char *o = argv[a];
		const int reste = argc - a - 1;
		if (Egal(o, "--moyennes") && reste >= 1) {
			return Moyennes(argv[a + 1], reste >= 2 ? argv[a + 2] : nullptr);
		} else if (Egal(o, "--selftest")) {
			banc = true;
		} else if (Egal(o, "--sortie") && reste >= 1) {
			R.sortie = NkString(argv[++a]);
		} else if (Egal(o, "--nom") && reste >= 1) {
			R.nom = NkString(argv[++a]);
		} else if (Egal(o, "--case") && reste >= 2) {
			R.w = (int32)Nombre(argv[++a]);
			R.h = (int32)Nombre(argv[++a]);
		} else if (Egal(o, "--colonnes") && reste >= 1) {
			R.colonnes = (int32)Nombre(argv[++a]);
		} else if (Egal(o, "--ppm") && reste >= 1) {
			R.ppm = Nombre(argv[++a]);
		} else if (Egal(o, "--angle") && reste >= 1) {
			R.yaw = Nombre(argv[++a]);
		} else if (Egal(o, "--pente") && reste >= 1) {
			R.pitch = Nombre(argv[++a]);
		} else if (Egal(o, "--clip") && reste >= 4) {
			Clip c;
			c.nom = NkString(argv[++a]);
			c.anim = (int32)Nombre(argv[++a]);
			c.images = (int32)Nombre(argv[++a]);
			c.cadence = Nombre(argv[++a]);
			R.clips.PushBack(c);
		} else if (Egal(o, "--os") && reste >= 3) {
			R.os = NkString(argv[++a]);
			R.axe = NkString(argv[++a]);
			R.osDegres = Nombre(argv[++a]);
		} else if (Egal(o, "--poids") && reste >= 1) {
			R.poids = NkString(argv[++a]);
		} else if (Egal(o, "--main") && reste >= 1) {
			R.main = NkString(argv[++a]);
		} else if (o[0] != '-' && R.glb.Length() == 0) {
			R.glb = NkString(o);
		} else {
			return Usage();
		}
	}
	if (banc)
		return BancSelftest(R);
	if (R.glb.Length() == 0 || R.nom.Length() == 0 || R.w < 8 || R.h < 8 || R.colonnes < 1)
		return Usage();
	if (R.clips.Size() == 0) {
		Clip c;
		c.nom = NkString("pose");
		R.clips.PushBack(c);
	}
	int32 pos = 0;
	for (uint32 i = 0; i < (uint32)R.clips.Size(); ++i) {
		R.clips[i].premiere = pos;
		pos += R.clips[i].images;
	}
	Modele *m = new Modele();
	if (!ChargerModele(R, *m))
		return 1;
	const int r = Capturer(*m, R);
	delete m;
	return r;
}
