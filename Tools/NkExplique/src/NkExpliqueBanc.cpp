/**
 * @file NkExpliqueBanc.cpp
 * @brief le banc de NkExplique (NkExplique --banc=<dossier>), sans GPU.
 * @details Un gabarit à DEUX formats (vertical 288x512, horizontal 512x288, 10 i/s) est écrit sur disque, relu, puis éprouvé :
 *            b1  les formats et les préfixes : chaque format garde SES lignes (clés de caméra, positions en %) ;
 *            b2  un nombre illisible fait refuser le gabarit, ligne nommée ;
 *            b3  les mots : le mot courant avance avec le temps, les morceaux sont coupés par « | » ;
 *            b4  la caméra passe par ses clés et ne saute pas entre deux images ;
 *            b5  un décalage va de 0 à d pendant son mouvement, puis il est GARDÉ ;
 *            b6  la projection : la cible tombe au centre, un point décalé à droite tombe où le calcul l'attend ;
 *            b7  la composition : le cadre du mot courant est peint (sa couleur autour du mot) ;
 *            b8  la liste de l'atelier : une vue par image, avec le décalage de l'instant ;
 *            b9  l'encodage : le .mp4 se relit avec le bon nombre d'images ;
 *            b10 le chemin du film : un nom relatif va dans le dossier de travail, un chemin absolu reste tel quel ;
 *            b11 sans sol, le fond uni du rendu 3D devient le dégradé du gabarit, l'objet reste tel quel ;
 *            b12 le trait d'une étiquette raccourcit quand son texte sortirait de l'image ;
 *            b13 les couleurs d'une carte de code (bloc de documentation, balises, mot-clé, fonction, constante).
 *          Chaque contre-épreuve (NK_EXPLIQUE_MUTATION, voir NkExpliqueMutation.h) doit faire rougir au moins un critère.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkExpliqueComposition.h"
#include "NkExpliqueGabarit.h"
#include "NkExpliqueTemps.h"

#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKMedia/Video/NkVideoReader.h"

namespace nkentseu {
	namespace explique {

		namespace {

			float32 Ecart(float32 a, float32 b) {
				return a > b ? a - b : b - a;
			}

			const char *const kGabarit =
				// clang-format off
				"# banc de NkExplique : deux formats, une scene, des mots, une etiquette, une pastille, une carte\n"
				"format vertical 288 512 10\n"
				"format horizontal 512 288 10\n"
				"sortie banc.mp4\n"
				"qualite 20\n"
				"fond 101214 202428\n"
				"vignette 0\n"
				"mots 20% 30 9A9A9A FFFFFF C8885A\n"
				"plan un 2 scene scene_banc.nkscene\n"
				"vertical: camera 0 0 1 6 0 0.5 0 focale 50\n"
				"vertical: camera 2 4 1 4 0 0.5 0 focale 50\n"
				"horizontal: camera 0 0 1 5 0 0.5 0 focale 35\n"
				"horizontal: camera 1 3 1 4 0 0.5 0 focale 35\n"
				"horizontal: camera 2 5 1 0 0 0.5 0 focale 35\n"
				"decaler haut_* 0.5 1.0 0 0.6 0\n"
				"dit 0 2 \"un deux | trois\"\n"
				"pastille 0 2 \"pastille\" 50% 85% couleur 7AC943\n"
				"plan deux 1 fondu 0.3\n"
				"etiquette 0 1 \"haut\" 0 0.9 0 suit haut_* vers 40 -30\n"
				"vertical: code 0 1 5% 50% 90% 40% \"// carte\" couleur 7AC943\n"
				"horizontal: code 0 1 5% 30% 40% 50% \"// carte\" couleur 7AC943\n"
				"| int32 a = 1;\n"
				"| return a;\n";
			// clang-format on

		} // namespace

		int32 Banc(const char *dossier) {
			(void)NkDirectory::CreateRecursive(dossier);
			int32 rouges = 0, verts = 0;
			auto critere = [&](const char *nom, bool ok, const NkString &detail) {
				NkPrintfOutput("[banc] %s %s : %s\n", ok ? "VERT " : "ROUGE", nom, detail.CStr());
				if (ok)
					++verts;
				else
					++rouges;
			};
			const NkString chemin = NkString::Format("%s/banc.nkexplique", dossier);
			NkFile::WriteAllText(chemin.CStr(), kGabarit);
			Gabarit gv, gh;
			NkString ev, eh;
			const bool lv = LireGabarit(chemin.CStr(), gv, ev, "vertical");
			const bool lh = LireGabarit(chemin.CStr(), gh, eh, "horizontal");
			if (!lv || !lh) {
				NkPrintfOutput("[banc] ECHEC : le gabarit du banc est refuse : %s %s\n", ev.CStr(), eh.CStr());
				return 1;
			}
			// b1 les formats et les préfixes
			{
				const bool ok = gv.l == 288 && gv.h == 512 && gh.l == 512 && gh.h == 288 && gv.groupes.Size() == 1 &&
								gv.groupes[0].cles.Size() == 2 && gh.groupes[0].cles.Size() == 3 &&
								Ecart(gv.plans[0].elements[1].x, 144.f) < 0.01f &&
								Ecart(gh.plans[0].elements[1].x, 256.f) < 0.01f && gv.plans[1].elements.Size() == 2 &&
								gh.plans[1].elements.Size() == 2 && gv.plans[1].elements[1].lignes.Size() == 2 &&
								gh.plans[1].elements[1].lignes.Size() == 2 &&
								Ecart(gh.plans[1].elements[1].l, 204.8f) < 0.01f;
				critere("b1 formats et prefixes", ok,
						NkString::Format(
							"vertical %dx%d %d cle(s), horizontal %dx%d %d cle(s), pastille x %.1f / %.1f, "
							"plan deux %d / %d element(s)",
							gv.l, gv.h, (int)gv.groupes[0].cles.Size(), gh.l, gh.h, (int)gh.groupes[0].cles.Size(),
							(double)gv.plans[0].elements[1].x, (double)gh.plans[0].elements[1].x,
							(int)gv.plans[1].elements.Size(), (int)gh.plans[1].elements.Size()));
			}
			// b2 un nombre illisible est refusé, ligne nommée
			{
				const NkString faute = NkString::Format("%s/banc_faute.nkexplique", dossier);
				NkFile::WriteAllText(faute.CStr(), "format 64 64 10\nplan a 1\ndit 0 1.2x \"mot\"\n");
				Gabarit gf;
				NkString ef;
				const bool refuse = !LireGabarit(faute.CStr(), gf, ef);
				const bool nomme = refuse && ef.CStr()[0] == 'l' && ef.CStr()[6] == '3';
				critere("b2 nombre strict", refuse && nomme, refuse ? ef : NkString("« 1.2x » accepte"));
			}
			// b3 les mots
			{
				Mots m;
				CouperMots(gv.plans[0].elements[0], m);
				const int32 a = MotCourant(m, 0.05f), b = MotCourant(m, 1.0f), c = MotCourant(m, 1.95f);
				const bool ok =
					m.mots.Size() == 3 && a == 0 && c == 2 && b >= 1 && m.morceau[2] == 1 && m.morceau[1] == 0;
				critere(
					"b3 mots", ok,
					NkString::Format("%d mot(s), courant a 0,05 s : %d, a 1 s : %d, a 1,95 s : %d (attendus 0, >=1, 2)",
									 (int)m.mots.Size(), a, b, c));
			}
			// b4 la caméra passe par ses clés, sans saut entre deux images
			{
				const Groupe &gr = gh.groupes[0];
				float32 oe[3], ci[3], fo = 0.f;
				CameraA(gr, 1.0f, oe, ci, fo);
				const bool parCle = Ecart(oe[0], 3.f) < 1e-4f && Ecart(oe[2], 4.f) < 1e-4f;
				float32 sautMax = 0.f, avant[3] = {0.f, 0.f, 0.f};
				for (int32 i = 0; i <= 200; ++i) {
					CameraA(gr, 2.f * (float32)i / 200.f, oe, ci, fo);
					if (i > 0) {
						const float32 d = Ecart(oe[0], avant[0]) + Ecart(oe[2], avant[2]);
						if (d > sautMax)
							sautMax = d;
					}
					avant[0] = oe[0];
					avant[2] = oe[2];
				}
				// 200 pas sur 2 s : une courbe douce bouge de quelques centimètres par pas, un saut de clé de mètres
				critere("b4 camera douce", parCle && sautMax < 0.15f,
						NkString::Format(
							"oeil a la cle 1 s : %.3f %.3f (attendu 3 4) ; plus grand pas : %.3f m (borne 0,15)",
							(double)oe[0], (double)oe[2], (double)sautMax));
			}
			// b5 le décalage va de 0 à d puis il est gardé
			{
				const Groupe &gr = gv.groupes[0];
				float32 d0[3], d1[3], d2[3], d3[3];
				DecalageA(gr, "haut_*", 0.4f, d0);
				DecalageA(gr, "haut_*", 0.75f, d1);
				DecalageA(gr, "haut_*", 1.5f, d2);
				DecalageA(gr, "haut_*", 2.9f, d3); // dans le plan « deux » : le décalage est toujours là
				const bool ok = Ecart(d0[1], 0.f) < 1e-5f && d1[1] > 0.1f && d1[1] < 0.5f &&
								Ecart(d2[1], 0.6f) < 1e-5f && Ecart(d3[1], 0.6f) < 1e-5f;
				critere("b5 decalage garde", ok,
						NkString::Format(
							"y a 0,4 s %.3f, 0,75 s %.3f, 1,5 s %.3f, 2,9 s %.3f (attendus 0, entre, 0,6, 0,6)",
							(double)d0[1], (double)d1[1], (double)d2[1], (double)d3[1]));
			}
			// b6 la projection
			{
				const float32 oe[3] = {0.f, 1.f, 5.f}, ci[3] = {0.f, 1.f, 0.f};
				const float32 p[3] = {1.f, 1.f, 0.f}; // un mètre à droite de la cible (la caméra regarde vers -Z)
				float32 x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f;
				const bool a = Projeter(oe, ci, 50.f, 288, 512, ci, x0, y0);
				const bool b = Projeter(oe, ci, 50.f, 288, 512, p, x1, y1);
				// attendu : x = l/2 (1 + (1/5) / (tan(a/2) x aspect)), tan(a/2) = 18/50, aspect = 288/512
				const float32 attendu = 144.f * (1.f + 0.2f / (0.36f * 0.5625f));
				critere("b6 projection",
						a && b && Ecart(x0, 144.f) < 0.01f && Ecart(y0, 256.f) < 0.01f && Ecart(x1, attendu) < 0.05f &&
							Ecart(y1, 256.f) < 0.01f,
						NkString::Format("cible -> %.2f %.2f (attendu 144 256), point a droite -> %.2f (attendu %.2f)",
										 (double)x0, (double)y0, (double)x1, (double)attendu));
			}
			// b7 la composition : le cadre du mot courant
			{
				Compositeur c;
				NkString e;
				Image im;
				im.Creer(gv.l, gv.h);
				int32 cadre = 0;
				bool ok = c.Ouvrir(gv, e);
				for (int32 i = 0; ok && i <= 12; ++i) // l'image 12 : 1,2 s dans le plan « un » (le 2e ou 3e mot)
					ok = c.Composer(i, nullptr, im);
				if (ok) {
					const int32 y0 = (int32)(gv.motsY - 40.f), y1 = (int32)(gv.motsY + 20.f);
					for (int32 y = y0 < 0 ? 0 : y0; y < y1 && y < im.h; ++y)
						for (int32 x = 0; x < im.l; ++x) {
							const uint8 *p = im.P(x, y);
							if (Ecart((float32)p[0], 200.f) < 30.f && Ecart((float32)p[1], 136.f) < 30.f &&
								Ecart((float32)p[2], 90.f) < 30.f)
								++cadre;
						}
					EcrirePng(im, NkString::Format("%s/banc_image12.png", dossier).CStr());
				}
				critere("b7 cadre du mot", ok && cadre > 40,
						NkString::Format("%d pixel(s) de la couleur du cadre autour de la ligne des mots (borne 40)",
										 cadre));
			}
			// b8 la liste de l'atelier
			{
				const NkString travail = NkString::Format("%s/travail_v", dossier);
				NkString e;
				const bool ecrite = EcrireListeAtelier(gv, travail.CStr(), e);
				const NkString liste = NkFile::ReadAllText(NkString::Format("%s/atelier.txt", travail.CStr()).CStr());
				int32 cameras = 0;
				bool decaleVu = false;
				for (const char *s = liste.CStr(); *s; ++s) {
					if ((s == liste.CStr() || s[-1] == '\n') && s[0] == 'c' && s[1] == 'a' && s[2] == 'm')
						++cameras;
					// l'image 20 (2 s, plan « deux ») porte le décalage gardé de 0,6 m
					if (s[0] == 'f' && s[1] == '0' && s[2] == '0' && s[3] == '0' && s[4] == '2' && s[5] == '0' &&
						s[6] == ' ') {
						const char *q = s;
						while (*q && *q != '\n') {
							if (q[0] == '0' && q[1] == '.' && q[2] == '6' && q[3] == '0' && q[4] == '0')
								decaleVu = true;
							++q;
						}
					}
				}
				const int32 attendues = ImagesTotales(gv);
				critere("b8 liste de l'atelier", ecrite && cameras == attendues && decaleVu,
						NkString::Format("%d vue(s) « camera » pour %d image(s) ; decalage 0,600 a l'image 20 : %s",
										 cameras, attendues, decaleVu ? "oui" : "non"));
			}
			// b9 l'encodage
			{
				OptionsMontage o;
				o.sans3D = true;
				o.planche = NkString::Format("%s/banc_planche.png", dossier);
				const int32 code = Monter(gh, dossier, o);
				int32 n = 0;
				media::NkVideoReader r;
				const NkString film = CheminFilm(gh, dossier);
				if (code == 0 && r.Open(film.CStr())) {
					media::NkVideoFrame f;
					while (r.ReadFrame(f))
						++n;
				}
				const int32 attendues = ImagesTotales(gh);
				critere("b9 encodage", code == 0 && n == attendues,
						NkString::Format("code %d, %d image(s) relue(s) dans %s (attendues %d)", code, n, film.CStr(),
										 attendues));
			}
			// b10 le film d'un nom relatif va dans le dossier de travail, jamais à côté du gabarit (le dépôt)
			{
				const NkString travail = NkString::Format("%s/travail_b10", dossier);
				const NkString attendu = NkString::Format("%s/%s", travail.CStr(), gh.sortie.CStr());
				const NkString film = CheminFilm(gh, travail.CStr());
				Gabarit ga;
				ga.sortie = NkString("E:/ailleurs/film.mp4");
				ga.sortieRelative = false;
				const NkString absolu = CheminFilm(ga, travail.CStr());
				critere("b10 chemin du film", gh.sortieRelative && film == attendu && absolu == ga.sortie,
						NkString::Format("relatif -> %s (attendu %s) ; absolu -> %s", film.CStr(), attendu.CStr(),
										 absolu.CStr()));
			}
			// b11 sans sol, le fond uni du rendu 3D devient le dégradé ; l'objet reste tel quel
			{
				Gabarit gs = gv;
				gs.atelierSolActif = false;
				Image rendu;
				rendu.Creer(gs.l, gs.h);
				for (int32 y = 0; y < gs.h; ++y)
					for (int32 x = 0; x < gs.l; ++x) {
						uint8 *p = rendu.P(x, y);
						const bool objet = x >= 94 && x < 194 && y >= 300 && y < 400;
						p[0] = objet ? 200 : 60;
						p[1] = objet ? 100 : 10;
						p[2] = objet ? 50 : 10;
					}
				const NkString chemin = NkString::Format("%s/banc_rendu_uni.png", dossier);
				bool ok = EcrirePng(rendu, chemin.CStr());
				Compositeur c1, c2;
				NkString e;
				Image avec, sans;
				avec.Creer(gs.l, gs.h);
				sans.Creer(gs.l, gs.h);
				ok = ok && c1.Ouvrir(gs, e) && c2.Ouvrir(gs, e) && c1.Composer(0, chemin.CStr(), avec) &&
					 c2.Composer(0, nullptr, sans);
				int32 fond = 0, fondJuste = 0;
				for (int32 y = 260; ok && y < 470; y += 7)
					for (int32 x = 4; x < gs.l; x += 7) {
						if (x >= 90 && x < 198 && y >= 296 && y < 404)
							continue;
						++fond;
						const uint8 *a = avec.P(x, y), *b = sans.P(x, y);
						if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2])
							++fondJuste;
					}
				const uint8 *o = ok ? avec.P(144, 350) : nullptr;
				const bool objetGarde = o && o[0] > 150 && o[1] > 60 && o[1] < 140;
				critere("b11 fond sans sol", ok && fond > 0 && fondJuste == fond && objetGarde,
						NkString::Format("%d / %d point(s) du fond = le degrade ; objet garde : %s", fondJuste, fond,
										 objetGarde ? "oui" : "non"));
			}
			// b12 le trait d'une étiquette raccourcit quand son texte sortirait de l'image
			{
				// texte de 165 px à droite d'un point en x = 850, trait écrit de 70 : 850 + 70 + 12 + 165 = 1097 > 1056
				const float32 b1 = BoutDuTrait(850.f, 70.f, 1.f, 1080, 165.f); // attendu 1080 - 24 - 12 - 165 = 879
				const float32 b2 = BoutDuTrait(500.f, 70.f, 1.f, 1080, 165.f); // la place suffit : 570
				const float32 b3 =
					BoutDuTrait(120.f, -90.f, 1.f, 1920, 200.f); // à gauche : 24 + 12 + 200 = 236 > 104 -> 104
				const float32 b4 = BoutDuTrait(300.f, -90.f, 1.f, 1920, 200.f); // 300 - 90 = 210 < 236 -> 236
				critere("b12 trait raccourci",
						Ecart(b1, 879.f) < 0.01f && Ecart(b2, 570.f) < 0.01f && Ecart(b3, 104.f) < 0.01f &&
							Ecart(b4, 236.f) < 0.01f,
						NkString::Format("bouts %.1f %.1f %.1f %.1f (attendus 879 570 104 236)", (double)b1, (double)b2,
										 (double)b3, (double)b4));
			}
			// b13 (24/12, v2) les couleurs d'une carte de code : un bloc de documentation est gris avec ses balises à
			// part ; dans le code, le mot-clé, la fonction et la constante en capitales ont chacun la leur
			{
				const char *doc = " * @brief Convertit un angle de degrés en radians (float64)";
				const char *sig = "float64 NkRadiansFromDegrees(float64 degrees) noexcept {";
				const char *ret = "    return degrees * DEG_TO_RAD;";
				const int32 g1 = GenreDuCode(doc, 3);  // « @brief » : balise (6)
				const int32 g2 = GenreDuCode(doc, 12); // « Convertit » : commentaire (5)
				const int32 g3 = GenreDuCode(sig, 0);  // « float64 » : mot-clé (1)
				const int32 g4 = GenreDuCode(sig, 8);  // « NkRadiansFromDegrees » : fonction (2)
				const int32 g5 = GenreDuCode(sig, 46); // « noexcept » : mot-clé (1)
				const int32 g6 = GenreDuCode(ret, 21); // « DEG_TO_RAD » : constante (7)
				const int32 g7 = GenreDuCode(ret, 12); // « degrees » : texte (0)
				critere("b13 couleurs du code",
						g1 == 6 && g2 == 5 && g3 == 1 && g4 == 2 && g5 == 1 && g6 == 7 && g7 == 0,
						NkString::Format("genres %d %d %d %d %d %d %d (attendus 6 5 1 2 1 7 0)", g1, g2, g3, g4, g5, g6,
										 g7));
			}
			NkPrintfOutput("[banc] BILAN : %d vert(s), %d rouge(s)\n", verts, rouges);
			return rouges == 0 ? 0 : 1;
		}

	} // namespace explique
} // namespace nkentseu
