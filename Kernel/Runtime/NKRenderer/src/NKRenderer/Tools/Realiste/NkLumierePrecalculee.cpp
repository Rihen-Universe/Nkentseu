// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumierePrecalculee.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (19/12/2026, rendu-tr-socle-14) LA LUMIERE PRECALCULEE CONFIGURABLE, PAR SCENE : la lecture et l'ecriture du bloc, la
// qualite resolue en reglages de cuisson, et son banc. Voir NkLumierePrecalculee.h.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkLumierePrecalculee.h"
#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr usize kMot = 512;

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool Blanc(char c) {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}

			// un separateur entre deux mots : les blancs, et la ponctuation du JSON (hors guillemets)
			bool Separe(char c) {
				return Blanc(c) || c == ',' || c == '{' || c == ':';
			}

			// LE MOT SUIVANT. Saute les separateurs et les commentaires (`#` jusqu'a la fin de la ligne). Un mot entre guillemets
			// est pris entier ; « } » est un mot a lui seul (la fin du bloc JSON) ; un mot sans guillemets s'arrete a un blanc, a
			// une virgule, a une accolade ou a un guillemet, et perd son deux-points final (`cle:`). Rend nul a la fin du texte.
			const char *Mot(const char *c, char *mot, usize cap) {
				mot[0] = 0;
				for (;;) {
					while (*c && Separe(*c))
						++c;
					if (*c != '#')
						break;
					while (*c && *c != '\n')
						++c;
				}
				if (!*c)
					return nullptr;
				usize n = 0;
				if (*c == '"') {
					++c;
					while (*c && *c != '"') {
						if (n + 1u < cap)
							mot[n++] = *c;
						++c;
					}
					if (*c == '"')
						++c;
				} else if (*c == '}') {
					mot[n++] = '}';
					++c;
				} else {
					while (*c && !Blanc(*c) && *c != ',' && *c != '{' && *c != '}' && *c != '"') {
						if (n + 1u < cap)
							mot[n++] = *c;
						++c;
					}
					if (n > 0u && mot[n - 1u] == ':')
						--n;
				}
				mot[n] = 0;
				return c;
			}

			// un reel decimal strict (signe, entiers, fraction) ; faux sinon
			bool Reel(const char *m, float32 &out) {
				float64 s = 1.0, v = 0.0;
				if (*m == '-' || *m == '+')
					s = *m++ == '-' ? -1.0 : 1.0;
				bool chiffre = false;
				while (*m >= '0' && *m <= '9') {
					v = v * 10.0 + (float64)(*m++ - '0');
					chiffre = true;
				}
				if (*m == '.') {
					++m;
					float64 f = 0.1;
					while (*m >= '0' && *m <= '9') {
						v += f * (float64)(*m++ - '0');
						f *= 0.1;
						chiffre = true;
					}
				}
				if (!chiffre || *m)
					return false;
				out = (float32)(s * v);
				return true;
			}

			bool Entier(const char *m, int32 &out) {
				float32 r = 0.f;
				if (!Reel(m, r))
					return false;
				out = (int32)(r < 0.f ? r - 0.5f : r + 0.5f);
				return true;
			}

			// oui / non, vrai / faux, true / false, 1 / 0
			bool Booleen(const char *m, bool &out) {
				if (Egal(m, "oui") || Egal(m, "vrai") || Egal(m, "true") || Egal(m, "1")) {
					out = true;
					return true;
				}
				if (Egal(m, "non") || Egal(m, "faux") || Egal(m, "false") || Egal(m, "0")) {
					out = false;
					return true;
				}
				return false;
			}

			bool Qualite(const char *m, int32 &out) {
				if (Egal(m, "brouillon") || Egal(m, "0"))
					out = kNkLpBrouillon;
				else if (Egal(m, "normale") || Egal(m, "1"))
					out = kNkLpNormale;
				else if (Egal(m, "haute") || Egal(m, "2"))
					out = kNkLpHaute;
				else
					return false;
				return true;
			}

			// le mot qui ouvre le bloc ; la contre-epreuve (NK_LUMIERE_PRECALCULEE_MUTATION=1) en attend un autre : plus aucun bloc lu
			const char *MotDuBloc() {
				const char *m = env::GetEnvVar("NK_LUMIERE_PRECALCULEE_MUTATION");
				return (m && m[0] == '1') ? "lumiere_precalculee_mutee" : "lumiere_precalculee";
			}
		} // namespace

		bool NkRrLireLumierePrecalculee(const char *texte, NkRrLumierePrecalculee &b) {
			if (!texte)
				return b.present;
			const char *ouvre = MotDuBloc();
			char mot[kMot], val[kMot];
			const char *c = texte;
			while ((c = Mot(c, mot, kMot)) != nullptr) {
				if (!Egal(mot, ouvre))
					continue;
				b.present = true;
				++b.blocs;
				// les paires `cle valeur` jusqu'a `fin`, « } » ou la fin du texte
				while ((c = Mot(c, mot, kMot)) != nullptr) {
					if (Egal(mot, "fin") || Egal(mot, "}"))
						break;
					const char *suite = Mot(c, val, kMot);
					if (!suite || Egal(val, "fin") || Egal(val, "}")) { // une cle sans valeur : comptee, et le bloc s'arrete la
						++b.inconnus;
						c = suite;
						break;
					}
					c = suite;
					// une valeur fausse ne touche pas au champ (elle est comptee, le defaut ou la valeur d'avant reste)
					bool ok = true;
					float32 r = 0.f;
					int32 k = 0;
					if (Egal(mot, "actif"))
						ok = Booleen(val, b.actif);
					else if (Egal(mot, "qualite"))
						ok = Qualite(val, b.qualite);
					else if (Egal(mot, "refaire"))
						ok = Booleen(val, b.refaire);
					else if (Egal(mot, "texel")) {
						ok = Reel(val, r) && r >= 0.f;
						b.texel = ok ? r : b.texel;
					} else if (Egal(mot, "rayons")) {
						ok = Entier(val, k) && k >= 0;
						b.rayons = ok ? k : b.rayons;
					} else if (Egal(mot, "rebonds")) {
						ok = Entier(val, k) && k >= 0 && k <= 64;
						b.rebonds = ok ? k : b.rebonds;
					} else if (Egal(mot, "pas_sondes")) {
						ok = Reel(val, r) && r >= 0.f;
						b.pasSondes = ok ? r : b.pasSondes;
					} else if (Egal(mot, "reflets")) {
						ok = Entier(val, k) && k >= -1 && k <= kSrMax;
						b.reflets = ok ? k : b.reflets;
					} else if (Egal(mot, "fichier"))
						(void)NkSnprintf(b.fichier, sizeof(b.fichier), "%s", val);
					else
						ok = false;
					if (!ok)
						++b.inconnus;
				}
				if (!c)
					break;
			}
			return b.present;
		}

		bool NkRrLireLumierePrecalculeeFichier(const char *cheminScene, NkRrLumierePrecalculee &b) {
			if (!cheminScene || !cheminScene[0])
				return false;
			const NkString t = NkFile::ReadAllText(cheminScene);
			if (t.Empty())
				return false;
			return NkRrLireLumierePrecalculee(t.CStr(), b);
		}

		usize NkRrEcrireLumierePrecalculee(const NkRrLumierePrecalculee &b, bool json, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return 0u;
			char sur[768];
			int32 n = 0;
			sur[0] = 0;
			// les surcharges, seulement si elles sont posees (une valeur a zero est celle de la qualite)
			auto ajoute = [&](const char *cle, const char *val) {
				if (n < 0 || (usize)n >= sizeof(sur))
					return;
				const int32 k = json ? NkSnprintf(sur + n, sizeof(sur) - (usize)n, ", \"%s\": \"%s\"", cle, val)
									 : NkSnprintf(sur + n, sizeof(sur) - (usize)n, "\t%s %s\n", cle, val);
				n = k < 0 ? -1 : n + k;
			};
			char v[64];
			if (b.texel > 0.f) {
				(void)NkSnprintf(v, sizeof(v), "%.4f", (double)b.texel);
				ajoute("texel", v);
			}
			if (b.rayons > 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.rayons);
				ajoute("rayons", v);
			}
			if (b.rebonds > 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.rebonds);
				ajoute("rebonds", v);
			}
			if (b.pasSondes > 0.f) {
				(void)NkSnprintf(v, sizeof(v), "%.4f", (double)b.pasSondes);
				ajoute("pas_sondes", v);
			}
			if (b.reflets >= 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.reflets);
				ajoute("reflets", v);
			}
			if (b.fichier[0])
				ajoute("fichier", b.fichier);
			if (n < 0 || (usize)n >= sizeof(sur))
				return 0u;
			const int32 k = json ? NkSnprintf(dst, cap, "\"lumiere_precalculee\": {\"actif\": %s, \"qualite\": \"%s\", \"refaire\": %s%s}",
											  b.actif ? "true" : "false", NkRrNomQualite(b.qualite), b.refaire ? "true" : "false", sur)
								 : NkSnprintf(dst, cap, "lumiere_precalculee\n\tactif %s\n\tqualite %s\n\trefaire %s\n%sfin\n",
											  b.actif ? "oui" : "non", NkRrNomQualite(b.qualite), b.refaire ? "oui" : "non", sur);
			return (k < 0 || (usize)k >= cap) ? 0u : (usize)k;
		}

		const char *NkRrNomQualite(int32 qualite) {
			switch (qualite) {
				case kNkLpBrouillon:
					return "brouillon";
				case kNkLpNormale:
					return "normale";
				case kNkLpHaute:
					return "haute";
				default:
					return "?";
			}
		}

		void NkRrReglagesDeLaQualite(const NkRrLumierePrecalculee &b, NkRrReglagesPrecalcul &r) {
			r = NkRrReglagesPrecalcul{};
			switch (b.qualite) {
				case kNkLpBrouillon: // un apercu en quelques secondes : grosse maille, peu de rayons, peu de reflets
					r.pasSondes = 1.f;
					r.rebonds = 3;
					r.texel = 0.08f;
					r.rayons = 64;
					r.lisse = 5.f; // le lissage par defaut, sans le garde des murs : la cuisson d'avant (NkClReglages)
					r.murs = false;
					r.reflets = 4;
					r.refletsRayons = 16;
					break;
				case kNkLpHaute: // les reglages du hall et de la piece d'essai (lot 12 et 13), mot pour mot
					r.pasSondes = 0.5f;
					r.rebonds = 12;
					r.texel = 0.03f;
					r.rayons = 512;
					r.tranchesMax = 96;
					r.lisse = 12.f;
					r.lisseParDistance = 0.3f;
					r.murs = true; // `carte_lumiere_lisse` le pose : un lissage plus large qu'un mur s'arrete aux murs
					r.aretes = true; // (21/12/2026, rendu-tr-socle-15) les joints sans festons (NkClReglages::aretes)
					r.reflets = 16;
					r.refletsRayons = 64;
					r.refletsEnergie = true;
					break;
				default: // normale
					r.pasSondes = 0.5f;
					r.rebonds = 6;
					r.texel = 0.05f;
					r.rayons = 192;
					r.lisse = 8.f;
					r.murs = true;
					r.aretes = true; // (21/12/2026) comme la haute
					r.reflets = 8;
					r.refletsRayons = 32;
					r.refletsEnergie = true;
					break;
			}
			if (b.texel > 0.f)
				r.texel = b.texel;
			if (b.rayons > 0)
				r.rayons = b.rayons;
			if (b.rebonds > 0)
				r.rebonds = b.rebonds;
			if (b.pasSondes > 0.f)
				r.pasSondes = b.pasSondes;
			if (b.reflets >= 0)
				r.reflets = b.reflets;
		}

		void NkRrPoserPrecalcul(const NkRrReglagesPrecalcul &p, NkClReglages &carte, NkSrReglages &reflets) {
			carte.texel = p.texel;
			carte.rayons = p.rayons;
			carte.tranchesMax = p.tranchesMax;
			carte.lisse = p.lisse;
			carte.lisseParDistance = p.lisseParDistance;
			carte.murs = p.murs;
			carte.aretes = p.aretes;
			if (p.reflets > 0) {
				reflets.nombre = p.reflets;
				reflets.rayons = p.refletsRayons;
				reflets.energie = p.refletsEnergie;
			}
		}

		void NkRrCheminCartePrecalculee(const NkRrLumierePrecalculee &b, const char *cheminScene, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return;
			dst[0] = 0;
			if (b.fichier[0]) {
				(void)NkSnprintf(dst, cap, "%s", b.fichier);
				return;
			}
			if (!cheminScene || !cheminScene[0])
				return;
			// l'extension de la scene (apres le dernier point du dernier element du chemin) devient .nkcl
			usize n = 0u, point = 0u;
			bool aPoint = false;
			for (; cheminScene[n]; ++n) {
				if (cheminScene[n] == '/' || cheminScene[n] == '\\')
					aPoint = false;
				else if (cheminScene[n] == '.') {
					point = n;
					aPoint = true;
				}
			}
			const usize base = aPoint ? point : n;
			(void)NkSnprintf(dst, cap, "%.*s.nkcl", (int)base, cheminScene);
		}

		// ── LE BANC ──────────────────────────────────────────────────────────────────────────────────────────────────
		int32 NkRrBancLumierePrecalculee() {
			int32 echecs = 0;
			auto verdict = [&](bool ok, const char *quoi) {
				NkPrintfSortie("[lumiere-precalculee-banc] %-78s : %s\n", quoi, ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};
			const char *mute = env::GetEnvVar("NK_LUMIERE_PRECALCULEE_MUTATION");
			if (mute && mute[0] == '1')
				NkPrintfSortie("[lumiere-precalculee-banc] CONTRE-EPREUVE : la lecture du bloc est cassee, le banc doit etre ROUGE\n");

			// 1) une scene SANS bloc (celle de la piece d'essai) : rien n'est lu, le bloc reste au defaut, inactif
			const char *sansBloc = "# une scene d'avant\nscene piece\npartie sol forme maillage fichier sol.obj origine 0 0 0\n";
			{
				NkRrLumierePrecalculee b;
				const bool lu = NkRrLireLumierePrecalculee(sansBloc, b);
				verdict(!lu && !b.present && !b.actif && b.blocs == 0 && b.inconnus == 0, "sans bloc : rien de lu, inactif (le temps reel pur)");
			}
			// 2) un bloc ETEINT : lu, mais inactif
			{
				const char *t = "scene piece\nlumiere_precalculee\n\tactif non\n\tqualite haute\nfin\npartie a forme maillage fichier a.obj\n";
				NkRrLumierePrecalculee b;
				const bool lu = NkRrLireLumierePrecalculee(t, b);
				verdict(lu && b.present && !b.actif && b.qualite == kNkLpHaute && b.inconnus == 0, "bloc eteint (actif non) : lu, inactif");
			}
			// 3) un bloc ACTIF, qualite haute, texte multiligne avec commentaires : les reglages du hall, mot pour mot
			{
				const char *t = "scene hall\nlumiere_precalculee   # la lumiere du hall\n\tactif oui\n\tqualite haute # comme les listes\n"
								"\trefaire non\nfin\npartie a forme maillage fichier a.obj\n";
				NkRrLumierePrecalculee b;
				(void)NkRrLireLumierePrecalculee(t, b);
				NkRrReglagesPrecalcul r;
				NkRrReglagesDeLaQualite(b, r);
				const bool hall = r.pasSondes == 0.5f && r.texel == 0.03f && r.rayons == 512 && r.tranchesMax == 96 && r.lisse == 12.f &&
								  r.lisseParDistance == 0.3f && r.murs && r.aretes && r.reflets == 16 && r.refletsRayons == 64 && r.refletsEnergie &&
								  r.rebonds == 12;
				verdict(b.present && b.actif && !b.refaire && b.inconnus == 0 && hall,
						"actif, qualite haute : sondes 0.5, carte 0.03 512 96, lisse 12 0.3, aretes, reflets 16 64 1, rebonds 12");
				NkClReglages cl;
				NkSrReglages sr;
				const NkClReglages clAvant;
				NkRrPoserPrecalcul(r, cl, sr);
				verdict(cl.texel == 0.03f && cl.rayons == 512 && cl.murs && cl.aretes && sr.nombre == 16 && sr.rayons == 64 && sr.energie &&
							cl.pic == clAvant.pic && cl.seuil == clAvant.seuil && cl.lampes == clAvant.lampes,
						"poses dans la carte et les reflets ; les autres reglages ne bougent pas");
			}
			// 4) la forme JSON du .nkscene de Noge, une ligne, refaire et surcharges ; un chemin garde ses deux-points
			{
				const char *t = "{\"nom\": \"circuit\", \"lumiere_precalculee\": {\"actif\": true, \"qualite\": \"brouillon\", \"refaire\": true, "
								"\"texel\": 0.06, \"rayons\": 96, \"rebonds\": 5, \"pas_sondes\": 0.75, \"reflets\": 0, "
								"\"fichier\": \"E:/x/circuit.nkcl\"}, \"entites\": []}";
				NkRrLumierePrecalculee b;
				(void)NkRrLireLumierePrecalculee(t, b);
				NkRrReglagesPrecalcul r;
				NkRrReglagesDeLaQualite(b, r);
				verdict(b.present && b.actif && b.refaire && b.qualite == kNkLpBrouillon && b.inconnus == 0 && Egal(b.fichier, "E:/x/circuit.nkcl"),
						"JSON (Noge) : actif, brouillon, refaire, fichier E:/x/... lus");
				verdict(r.texel == 0.06f && r.rayons == 96 && r.rebonds == 5 && r.pasSondes == 0.75f && r.reflets == 0 && r.lisse == 5.f && !r.murs && !r.aretes,
						"JSON : les surcharges l'emportent sur la qualite (reflets 0 : aucun)");
			}
			// 5) une ligne de texte ; mots inconnus et valeurs fausses comptes, jamais une erreur ; le bloc s'arrete a `fin`
			{
				const char *t = "lumiere_precalculee actif oui qualite superbe couleur rouge rayons -3 fin actif non\n";
				NkRrLumierePrecalculee b;
				(void)NkRrLireLumierePrecalculee(t, b);
				verdict(b.present && b.actif && b.qualite == kNkLpNormale && b.rayons == 0 && b.inconnus == 3 && b.blocs == 1,
						"une ligne : 3 mots faux comptes sans effet, rien lu apres `fin`");
			}
			// 6) l'aller-retour : ecrire puis relire redonne le meme bloc, dans les deux formes
			{
				NkRrLumierePrecalculee a;
				a.actif = true;
				a.qualite = kNkLpHaute;
				a.refaire = true;
				a.texel = 0.025f;
				a.rayons = 1024;
				a.reflets = 12;
				(void)NkSnprintf(a.fichier, sizeof(a.fichier), "%s", "D:/scenes/hall.nkcl");
				bool ok = true;
				for (int32 json = 0; json < 2; ++json) {
					char txt[2048];
					const usize n = NkRrEcrireLumierePrecalculee(a, json != 0, txt, sizeof(txt));
					char enveloppe[2300];
					(void)NkSnprintf(enveloppe, sizeof(enveloppe), json ? "{%s}" : "scene s\n%s", txt);
					NkRrLumierePrecalculee b;
					(void)NkRrLireLumierePrecalculee(enveloppe, b);
					ok = ok && n > 0u && b.present && b.actif == a.actif && b.qualite == a.qualite && b.refaire == a.refaire &&
						 b.texel == a.texel && b.rayons == a.rayons && b.rebonds == a.rebonds && b.pasSondes == a.pasSondes &&
						 b.reflets == a.reflets && Egal(b.fichier, a.fichier) && b.inconnus == 0;
				}
				verdict(ok, "aller-retour ecriture -> lecture (texte et JSON) : le meme bloc");
			}
			// 7) le fichier de la carte : celui du bloc, sinon la scene en .nkcl (un point dans un dossier ne compte pas)
			{
				NkRrLumierePrecalculee b;
				char c1[600], c2[600], c3[600];
				NkRrCheminCartePrecalculee(b, "E:/a.b/scenes/piece_a4.nkscene", c1, sizeof(c1));
				NkRrCheminCartePrecalculee(b, "E:/a.b/scenes/sans_extension", c2, sizeof(c2));
				(void)NkSnprintf(b.fichier, sizeof(b.fichier), "%s", "F:/c.nkcl");
				NkRrCheminCartePrecalculee(b, "E:/a.b/scenes/piece_a4.nkscene", c3, sizeof(c3));
				verdict(Egal(c1, "E:/a.b/scenes/piece_a4.nkcl") && Egal(c2, "E:/a.b/scenes/sans_extension.nkcl") && Egal(c3, "F:/c.nkcl"),
						"fichier de la carte : a cote de la scene, ou celui du bloc");
			}
			NkPrintfSortie("[lumiere-precalculee-banc] BANC DE LA LUMIERE PRECALCULEE PAR SCENE (sans fenetre, sans cuisson) : %s (%d echec(s))\n",
						   echecs == 0 ? "VERT" : "ROUGE", (int)echecs);
			return echecs;
		}

	} // namespace renderer
} // namespace nkentseu
