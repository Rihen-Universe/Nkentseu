// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkPrecomputedLight.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (19/12/2026) LA LUMIERE PRECALCULEE CONFIGURABLE, PAR SCENE : la lecture et l'ecriture du bloc, la
// qualite resolue en reglages de cuisson, et son banc. Voir NkPrecomputedLight.h.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/Realiste/NkPrecomputedLight.h"
#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			constexpr usize kWord = 512;

			bool Equal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool White(char c) {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}

			// un separateur entre deux mots : les blancs, et la ponctuation du JSON (hors guillemets)
			bool Separe(char c) {
				return White(c) || c == ',' || c == '{' || c == ':';
			}

			// LE MOT SUIVANT. Saute les separateurs et les commentaires (`#` jusqu'a la fin de la ligne). Un mot entre
			// guillemets est pris entier ; « } » est un mot a lui seul (la fin du bloc JSON) ; un mot sans guillemets
			// s'arrete a un blanc, a une virgule, a une accolade ou a un guillemet, et perd son deux-points final
			// (`cle:`). Rend nul a la fin du texte.
			const char *Word(const char *c, char *word, usize cap) {
				word[0] = 0;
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
							word[n++] = *c;
						++c;
					}
					if (*c == '"')
						++c;
				} else if (*c == '}') {
					word[n++] = '}';
					++c;
				} else {
					while (*c && !White(*c) && *c != ',' && *c != '{' && *c != '}' && *c != '"') {
						if (n + 1u < cap)
							word[n++] = *c;
						++c;
					}
					if (n > 0u && word[n - 1u] == ':')
						--n;
				}
				word[n] = 0;
				return c;
			}

			// un reel decimal strict (signe, entiers, fraction) ; faux sinon
			bool Real(const char *m, float32 &out) {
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
				if (!Real(m, r))
					return false;
				out = (int32)(r < 0.f ? r - 0.5f : r + 0.5f);
				return true;
			}

			// oui / non, vrai / faux, true / false, 1 / 0
			bool Booleen(const char *m, bool &out) {
				if (Equal(m, "oui") || Equal(m, "vrai") || Equal(m, "true") || Equal(m, "1")) {
					out = true;
					return true;
				}
				if (Equal(m, "non") || Equal(m, "faux") || Equal(m, "false") || Equal(m, "0")) {
					out = false;
					return true;
				}
				return false;
			}

			bool Qualite(const char *m, int32 &out) {
				if (Equal(m, "brouillon") || Equal(m, "0"))
					out = kNkLpBrouillon;
				else if (Equal(m, "normale") || Equal(m, "1"))
					out = kNkLpNormal;
				else if (Equal(m, "haute") || Equal(m, "2"))
					out = kNkLpTop;
				else
					return false;
				return true;
			}

			// le mot qui ouvre le bloc ; la contre-epreuve (NK_LUMIERE_PRECALCULEE_MUTATION=1) en attend un autre :
			// plus aucun bloc lu
			const char *BlockWord() {
				const char *m = env::GetEnvVar("NK_LUMIERE_PRECALCULEE_MUTATION");
				return (m && m[0] == '1') ? "lumiere_precalculee_mutee" : "lumiere_precalculee";
			}
		} // namespace

		bool NkRrReadPrecomputedLight(const char *text, NkRrBakedLight &b) {
			if (!text)
				return b.present;
			const char *ouvre = BlockWord();
			char word[kWord], val[kWord];
			const char *c = text;
			while ((c = Word(c, word, kWord)) != nullptr) {
				if (!Equal(word, ouvre))
					continue;
				b.present = true;
				++b.blocks;
				// les paires `cle valeur` jusqu'a `fin`, « } » ou la fin du texte
				while ((c = Word(c, word, kWord)) != nullptr) {
					if (Equal(word, "fin") || Equal(word, "}"))
						break;
					const char *suffix = Word(c, val, kWord);
					if (!suffix || Equal(val, "fin") ||
						Equal(val, "}")) { // une cle sans valeur : comptee, et le bloc s'arrete la
						++b.inconnus;
						c = suffix;
						break;
					}
					c = suffix;
					// une valeur fausse ne touche pas au champ (elle est comptee, le defaut ou la valeur d'avant reste)
					bool ok = true;
					float32 r = 0.f;
					int32 k = 0;
					if (Equal(word, "actif"))
						ok = Booleen(val, b.active);
					else if (Equal(word, "qualite"))
						ok = Qualite(val, b.qualite);
					else if (Equal(word, "refaire"))
						ok = Booleen(val, b.refaire);
					else if (Equal(word, "texel")) {
						ok = Real(val, r) && r >= 0.f;
						b.texel = ok ? r : b.texel;
					} else if (Equal(word, "rayons")) {
						ok = Entier(val, k) && k >= 0;
						b.rays = ok ? k : b.rays;
					} else if (Equal(word, "rebonds")) {
						ok = Entier(val, k) && k >= 0 && k <= 64;
						b.rebonds = ok ? k : b.rebonds;
					} else if (Equal(word, "pas_sondes")) {
						ok = Real(val, r) && r >= 0.f;
						b.pasSondes = ok ? r : b.pasSondes;
					} else if (Equal(word, "reflets")) {
						ok = Entier(val, k) && k >= -1 && k <= kSrMax;
						b.reflets = ok ? k : b.reflets;
					} else if (Equal(word, "fichier"))
						(void)NkSnprintf(b.file, sizeof(b.file), "%s", val);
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

		bool NkRrReadPrecomputedLightFile(const char *scenePath, NkRrBakedLight &b) {
			if (!scenePath || !scenePath[0])
				return false;
			const NkString t = NkFile::ReadAllText(scenePath);
			if (t.Empty())
				return false;
			return NkRrReadPrecomputedLight(t.CStr(), b);
		}

		usize NkRrWritePrecomputedLight(const NkRrBakedLight &b, bool json, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return 0u;
			char over[768];
			int32 n = 0;
			over[0] = 0;
			// les surcharges, seulement si elles sont posees (une valeur a zero est celle de la qualite)
			auto added = [&](const char *key, const char *val) {
				if (n < 0 || (usize)n >= sizeof(over))
					return;
				const int32 k = json ? NkSnprintf(over + n, sizeof(over) - (usize)n, ", \"%s\": \"%s\"", key, val)
									 : NkSnprintf(over + n, sizeof(over) - (usize)n, "\t%s %s\n", key, val);
				n = k < 0 ? -1 : n + k;
			};
			char v[64];
			if (b.texel > 0.f) {
				(void)NkSnprintf(v, sizeof(v), "%.4f", (double)b.texel);
				added("texel", v);
			}
			if (b.rays > 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.rays);
				added("rayons", v);
			}
			if (b.rebonds > 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.rebonds);
				added("rebonds", v);
			}
			if (b.pasSondes > 0.f) {
				(void)NkSnprintf(v, sizeof(v), "%.4f", (double)b.pasSondes);
				added("pas_sondes", v);
			}
			if (b.reflets >= 0) {
				(void)NkSnprintf(v, sizeof(v), "%d", (int)b.reflets);
				added("reflets", v);
			}
			if (b.file[0])
				added("fichier", b.file);
			if (n < 0 || (usize)n >= sizeof(over))
				return 0u;
			const int32 k =
				json
					? NkSnprintf(
						  dst, cap, "\"lumiere_precalculee\": {\"actif\": %s, \"qualite\": \"%s\", \"refaire\": %s%s}",
						  b.active ? "true" : "false", NkRrQualityName(b.qualite), b.refaire ? "true" : "false", over)
					: NkSnprintf(dst, cap, "lumiere_precalculee\n\tactif %s\n\tqualite %s\n\trefaire %s\n%sfin\n",
								 b.active ? "oui" : "non", NkRrQualityName(b.qualite), b.refaire ? "oui" : "non", over);
			return (k < 0 || (usize)k >= cap) ? 0u : (usize)k;
		}

		const char *NkRrQualityName(int32 qualite) {
			switch (qualite) {
				case kNkLpBrouillon:
					return "brouillon";
				case kNkLpNormal:
					return "normale";
				case kNkLpTop:
					return "haute";
				default:
					return "?";
			}
		}

		void NkRrQualitySettings(const NkRrBakedLight &b, NkRrPrecomputeSettings &r) {
			r = NkRrPrecomputeSettings{};
			switch (b.qualite) {
				case kNkLpBrouillon: // un apercu en quelques secondes : grosse maille, peu de rayons, peu de reflets
					r.pasSondes = 1.f;
					r.rebonds = 3;
					r.texel = 0.08f;
					r.rays = 64;
					r.lisse = 5.f; // le lissage par defaut, sans le garde des murs : la cuisson d'avant (NkClSettings)
					r.murs = false;
					r.reflets = 4;
					r.reflectionRays = 16;
					break;
				case kNkLpTop: // les reglages du hall et de la piece d'essai (lot 12 et 13), mot pour mot
					r.pasSondes = 0.5f;
					r.rebonds = 12;
					r.texel = 0.03f;
					r.rays = 512;
					r.tranchesMax = 96;
					r.lisse = 12.f;
					r.lisseParDistance = 0.3f;
					r.murs = true; // `carte_lumiere_lisse` le pose : un lissage plus large qu'un mur s'arrete aux murs
					r.aretes = true; // (21/12/2026) les joints sans festons (NkClSettings::aretes)
					r.reflets = 16;
					r.reflectionRays = 64;
					r.refletsEnergie = true;
					break;
				default: // normale
					r.pasSondes = 0.5f;
					r.rebonds = 6;
					r.texel = 0.05f;
					r.rays = 192;
					r.lisse = 8.f;
					r.murs = true;
					r.aretes = true; // (21/12/2026) comme la haute
					r.reflets = 8;
					r.reflectionRays = 32;
					r.refletsEnergie = true;
					break;
			}
			if (b.texel > 0.f)
				r.texel = b.texel;
			if (b.rays > 0)
				r.rays = b.rays;
			if (b.rebonds > 0)
				r.rebonds = b.rebonds;
			if (b.pasSondes > 0.f)
				r.pasSondes = b.pasSondes;
			if (b.reflets >= 0)
				r.reflets = b.reflets;
		}

		void NkRrSetPrecompute(const NkRrPrecomputeSettings &p, NkClSettings &map, NkSrSettings &reflets) {
			map.texel = p.texel;
			map.rays = p.rays;
			map.tranchesMax = p.tranchesMax;
			map.lisse = p.lisse;
			map.lisseParDistance = p.lisseParDistance;
			map.murs = p.murs;
			map.aretes = p.aretes;
			if (p.reflets > 0) {
				reflets.number = p.reflets;
				reflets.rays = p.reflectionRays;
				reflets.energie = p.refletsEnergie;
			}
		}

		void NkRrPrecomputedMapPath(const NkRrBakedLight &b, const char *scenePath, char *dst, usize cap) {
			if (!dst || cap == 0u)
				return;
			dst[0] = 0;
			if (b.file[0]) {
				(void)NkSnprintf(dst, cap, "%s", b.file);
				return;
			}
			if (!scenePath || !scenePath[0])
				return;
			// l'extension de la scene (apres le dernier point du dernier element du chemin) devient .nkcl
			usize n = 0u, point = 0u;
			bool aPoint = false;
			for (; scenePath[n]; ++n) {
				if (scenePath[n] == '/' || scenePath[n] == '\\')
					aPoint = false;
				else if (scenePath[n] == '.') {
					point = n;
					aPoint = true;
				}
			}
			const usize base = aPoint ? point : n;
			(void)NkSnprintf(dst, cap, "%.*s.nkcl", (int)base, scenePath);
		}

		// ── LE BANC ──────────────────────────────────────────────────────────────────────────────────────────────────
		int32 NkRrBancLumierePrecalculee() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what) {
				NkPrintfOutput("[lumiere-precalculee-banc] %-78s : %s\n", what, ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			const char *mute = env::GetEnvVar("NK_LUMIERE_PRECALCULEE_MUTATION");
			if (mute && mute[0] == '1')
				NkPrintfOutput("[lumiere-precalculee-banc] CONTRE-EPREUVE : la lecture du bloc est cassee, le banc "
							   "doit etre ROUGE\n");

			// 1) une scene SANS bloc (celle de la piece d'essai) : rien n'est lu, le bloc reste au defaut, inactif
			const char *withoutBlock =
				"# une scene d'avant\nscene piece\npartie sol forme maillage fichier sol.obj origine 0 0 0\n";
			{
				NkRrBakedLight b;
				const bool lu = NkRrReadPrecomputedLight(withoutBlock, b);
				verdict(!lu && !b.present && !b.active && b.blocks == 0 && b.inconnus == 0,
						"sans bloc : rien de lu, inactif (le temps reel pur)");
			}
			// 2) un bloc ETEINT : lu, mais inactif
			{
				const char *t = "scene piece\nlumiere_precalculee\n\tactif non\n\tqualite haute\nfin\npartie a forme "
								"maillage fichier a.obj\n";
				NkRrBakedLight b;
				const bool lu = NkRrReadPrecomputedLight(t, b);
				verdict(lu && b.present && !b.active && b.qualite == kNkLpTop && b.inconnus == 0,
						"bloc eteint (actif non) : lu, inactif");
			}
			// 3) un bloc ACTIF, qualite haute, texte multiligne avec commentaires : les reglages du hall, mot pour mot
			{
				const char *t = "scene hall\nlumiere_precalculee   # la lumiere du hall\n\tactif oui\n\tqualite haute "
								"# comme les listes\n"
								"\trefaire non\nfin\npartie a forme maillage fichier a.obj\n";
				NkRrBakedLight b;
				(void)NkRrReadPrecomputedLight(t, b);
				NkRrPrecomputeSettings r;
				NkRrQualitySettings(b, r);
				const bool hall = r.pasSondes == 0.5f && r.texel == 0.03f && r.rays == 512 && r.tranchesMax == 96 &&
								  r.lisse == 12.f && r.lisseParDistance == 0.3f && r.murs && r.aretes &&
								  r.reflets == 16 && r.reflectionRays == 64 && r.refletsEnergie && r.rebonds == 12;
				verdict(b.present && b.active && !b.refaire && b.inconnus == 0 && hall,
						"actif, qualite haute : sondes 0.5, carte 0.03 512 96, lisse 12 0.3, aretes, reflets 16 64 1, "
						"rebonds 12");
				NkClSettings cl;
				NkSrSettings sr;
				const NkClSettings clBefore;
				NkRrSetPrecompute(r, cl, sr);
				verdict(cl.texel == 0.03f && cl.rays == 512 && cl.murs && cl.aretes && sr.number == 16 &&
							sr.rays == 64 && sr.energie && cl.pic == clBefore.pic &&
							cl.threshold == clBefore.threshold && cl.lampes == clBefore.lampes,
						"poses dans la carte et les reflets ; les autres reglages ne bougent pas");
			}
			// 4) la forme JSON du .nkscene de Noge, une ligne, refaire et surcharges ; un chemin garde ses deux-points
			{
				const char *t =
					"{\"nom\": \"circuit\", \"lumiere_precalculee\": {\"actif\": true, \"qualite\": \"brouillon\", "
					"\"refaire\": true, "
					"\"texel\": 0.06, \"rayons\": 96, \"rebonds\": 5, \"pas_sondes\": 0.75, \"reflets\": 0, "
					"\"fichier\": \"E:/x/circuit.nkcl\"}, \"entites\": []}";
				NkRrBakedLight b;
				(void)NkRrReadPrecomputedLight(t, b);
				NkRrPrecomputeSettings r;
				NkRrQualitySettings(b, r);
				verdict(b.present && b.active && b.refaire && b.qualite == kNkLpBrouillon && b.inconnus == 0 &&
							Equal(b.file, "E:/x/circuit.nkcl"),
						"JSON (Noge) : actif, brouillon, refaire, fichier E:/x/... lus");
				verdict(r.texel == 0.06f && r.rays == 96 && r.rebonds == 5 && r.pasSondes == 0.75f && r.reflets == 0 &&
							r.lisse == 5.f && !r.murs && !r.aretes,
						"JSON : les surcharges l'emportent sur la qualite (reflets 0 : aucun)");
			}
			// 5) une ligne de texte ; mots inconnus et valeurs fausses comptes, jamais une erreur ; le bloc s'arrete a
			// `fin`
			{
				const char *t = "lumiere_precalculee actif oui qualite superbe couleur rouge rayons -3 fin actif non\n";
				NkRrBakedLight b;
				(void)NkRrReadPrecomputedLight(t, b);
				verdict(b.present && b.active && b.qualite == kNkLpNormal && b.rays == 0 && b.inconnus == 3 &&
							b.blocks == 1,
						"une ligne : 3 mots faux comptes sans effet, rien lu apres `fin`");
			}
			// 6) l'aller-retour : ecrire puis relire redonne le meme bloc, dans les deux formes
			{
				NkRrBakedLight a;
				a.active = true;
				a.qualite = kNkLpTop;
				a.refaire = true;
				a.texel = 0.025f;
				a.rays = 1024;
				a.reflets = 12;
				(void)NkSnprintf(a.file, sizeof(a.file), "%s", "D:/scenes/hall.nkcl");
				bool ok = true;
				for (int32 json = 0; json < 2; ++json) {
					char txt[2048];
					const usize n = NkRrWritePrecomputedLight(a, json != 0, txt, sizeof(txt));
					char enveloppe[2300];
					(void)NkSnprintf(enveloppe, sizeof(enveloppe), json ? "{%s}" : "scene s\n%s", txt);
					NkRrBakedLight b;
					(void)NkRrReadPrecomputedLight(enveloppe, b);
					ok = ok && n > 0u && b.present && b.active == a.active && b.qualite == a.qualite &&
						 b.refaire == a.refaire && b.texel == a.texel && b.rays == a.rays && b.rebonds == a.rebonds &&
						 b.pasSondes == a.pasSondes && b.reflets == a.reflets && Equal(b.file, a.file) &&
						 b.inconnus == 0;
				}
				verdict(ok, "aller-retour ecriture -> lecture (texte et JSON) : le meme bloc");
			}
			// 7) le fichier de la carte : celui du bloc, sinon la scene en .nkcl (un point dans un dossier ne compte
			// pas)
			{
				NkRrBakedLight b;
				char c1[600], c2[600], c3[600];
				NkRrPrecomputedMapPath(b, "E:/a.b/scenes/piece_a4.nkscene", c1, sizeof(c1));
				NkRrPrecomputedMapPath(b, "E:/a.b/scenes/sans_extension", c2, sizeof(c2));
				(void)NkSnprintf(b.file, sizeof(b.file), "%s", "F:/c.nkcl");
				NkRrPrecomputedMapPath(b, "E:/a.b/scenes/piece_a4.nkscene", c3, sizeof(c3));
				verdict(Equal(c1, "E:/a.b/scenes/piece_a4.nkcl") && Equal(c2, "E:/a.b/scenes/sans_extension.nkcl") &&
							Equal(c3, "F:/c.nkcl"),
						"fichier de la carte : a cote de la scene, ou celui du bloc");
			}
			NkPrintfOutput("[lumiere-precalculee-banc] BANC DE LA LUMIERE PRECALCULEE PAR SCENE (sans fenetre, sans "
						   "cuisson) : %s (%d echec(s))\n",
						   failures == 0 ? "VERT" : "ROUGE", (int)failures);
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
