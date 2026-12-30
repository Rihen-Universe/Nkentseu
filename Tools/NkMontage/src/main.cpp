/**
 * @file main.cpp
 * @brief NkMontage, le banc de montage de Nkentseu.
 * @details POURQUOI (10/12/2026) : Rodolf demande un montage vertical pour les réseaux, « avec nos outils ». Nkentseu
 * sait lire un film (NkVideoReader) et encoder du H.264 (NkH264Encoder) ; il manquait le geste du monteur : prendre un
 *          morceau d'un film, le cadrer, poser un voile ou un carton de texte, couper, enchaîner. Cet outil le fait
 * d'après une description en texte, une ligne par ordre : le montage se relit, se corrige et se rejoue à l'identique,
 * et un autre montage (une autre langue, un autre format) n'est qu'un autre fichier.
 *
 *          LE FORMAT (.nkmontage) : une ligne par ordre, « # » commence un commentaire, les guillemets gardent les
 * espaces. sortie   <chemin.mp4>                       le film produit (H.264 dans un .mp4) format   <largeur>
 * <hauteur> <ips>          défaut 1080 1920 30 (multiples de 16 conseillés) qualite  <qp 0..51> défaut 20 ; petit =
 * meilleure image, plus gros fichier fond     <RRGGBB>                           la couleur sous chaque plan (défaut
 * 000000) police   inter | <chemin.ttf>               défaut inter (embarquée, licence OFL) plan     <durée en s> ouvre
 * un plan ; les ordres suivants lui appartiennent video    <chemin> [debut=s] [vitesse=v] [source=x,y,l,h]
 * [cible=x,y,l,h] un morceau de film : lu depuis « debut » (s), à « vitesse » (0 = image figée), le rectangle « source
 * » du film posé (mis à l'échelle, bilinéaire) dans le rectangle « cible » de l'image. voile    x,y,l,h <RRGGBBAA>
 * [entree=s] [sortie=s] [fondu=s] un rectangle de couleur translucide (assombrir ce qui n'est pas le sujet). carton
 * "texte|seconde ligne" [x=] [y=] [taille=px] [graisse=px] [texte=RRGGBB] [boite=RRGGBBAA] [marge=px] [rayon=px]
 * [entree=s] [sortie=s] [fondu=s] un texte centré sur (x, y), dans une boîte arrondie ; « | » coupe la ligne ; «
 * graisse » épaissit le trait (en px) ; « fondu » fait entrer et sortir le carton en douceur (jamais à l'entrée du plan
 *                     si entree=0 : le carton y est plein dès la première image).
 *            Les ordres d'un plan se peignent dans l'ordre où ils sont écrits.
 *
 *          USAGE :  NkMontage <fichier.nkmontage>      monte et encode
 *                   NkMontage --banc=<dossier>          le banc (0 = vert) ; contre-épreuve : NK_MONTAGE_MUTATION=
 *                                                       debut-ignore | cadre-decale | voile-muet | carton-muet |
 *                                                       une-image-de-moins | rect-virgule-decimale | nombre-laxiste
 *                                                       (chacune doit rendre le banc ROUGE)
 *          Les nombres sont lus STRICTEMENT (un mot illisible fait refuser la description, ligne nommée) ; les
 * rectangles sont quatre entiers séparés par des virgules ; une durée accepte le point ou la virgule décimale. Sans
 * libc ni std:: : NkSortie pour la console, NkFile pour les fichiers, NKMath pour la racine.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKFont/Core/NkFontParser.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKMath/NkFunctions.h"
#include "NKMedia/Codecs/Video/H264/NkH264Encoder.h"
#include "NKMedia/Video/NkVideoReader.h"
#include "NKPlatform/NkEnv.h"

using namespace nkentseu;

namespace {

	// ---------------------------------------------------------------- petits outils
	template <typename T> T Mini(T a, T b) {
		return a < b ? a : b;
	}

	template <typename T> T Maxi(T a, T b) {
		return a > b ? a : b;
	}

	int32 Arrondi(float32 v) {
		return (int32)(v >= 0.0f ? v + 0.5f : v - 0.5f);
	}

	bool Equal(const char *a, const char *b) {
		if (!a || !b)
			return false;
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	// La contre-épreuve : chaque mutation casse UNE loi du montage, dans le chemin de production (pas dans le banc).
	bool Mute(const char *name) {
		const char *m = env::GetEnvVar("NK_MONTAGE_MUTATION");
		return m && Equal(m, name);
	}

	// Nombre décimal (le point ou la virgule) : une description écrite à la main en français garde sa virgule.
	float32 Count(const char *s) {
		float32 signe = 1.0f, v = 0.0f;
		if (*s == '-') {
			signe = -1.0f;
			++s;
		} else if (*s == '+')
			++s;
		while (*s >= '0' && *s <= '9')
			v = v * 10.0f + (float32)(*s++ - '0');
		if (*s == '.' || *s == ',') {
			++s;
			float32 k = 0.1f;
			while (*s >= '0' && *s <= '9') {
				v += k * (float32)(*s++ - '0');
				k *= 0.1f;
			}
		}
		return signe * v;
	}

	// (11:45) Un nombre STRICT : tout le mot doit être lu. Trouvé au premier vrai montage : « taille=52graisse=2 » (une
	// espace perdue à l'édition) était lu 52, et la graisse disparaissait EN SILENCE (le carton sortait maigre). La
	// description est désormais refusée, ligne nommée. Mutation « nombre-laxiste » : l'ancien comportement.
	bool ReadNumber(const char *s, float32 &v) {
		const char *d = s;
		if (*d == '-' || *d == '+')
			++d;
		bool chiffre = false;
		while (*d >= '0' && *d <= '9') {
			++d;
			chiffre = true;
		}
		if (*d == '.' || *d == ',') {
			++d;
			while (*d >= '0' && *d <= '9') {
				++d;
				chiffre = true;
			}
		}
		if (!chiffre || (*d != 0 && !Mute("nombre-laxiste")))
			return false;
		v = Count(s);
		return true;
	}

	// Un entier strict ; rend le pointeur après lui, nullptr s'il n'y a pas de chiffre.
	const char *ReadInteger(const char *s, int32 &v) {
		int32 signe = 1;
		if (*s == '-') {
			signe = -1;
			++s;
		} else if (*s == '+')
			++s;
		if (!(*s >= '0' && *s <= '9'))
			return nullptr;
		int32 n = 0;
		while (*s >= '0' && *s <= '9')
			n = n * 10 + (*s++ - '0');
		v = signe * n;
		return s;
	}

	struct Color {
			uint8 r = 0, g = 0, b = 0, a = 255;
	};

	struct Rect {
			int32 x = 0, y = 0, l = 0, h = 0;
	};

	int32 Hex1(char c) {
		if (c >= '0' && c <= '9')
			return c - '0';
		if (c >= 'a' && c <= 'f')
			return c - 'a' + 10;
		if (c >= 'A' && c <= 'F')
			return c - 'A' + 10;
		return -1;
	}

	// RRGGBB ou RRGGBBAA (un « # » devant est toléré).
	bool ReadColor(const char *s, Color &c) {
		if (*s == '#')
			++s;
		int32 n = 0;
		while (s[n])
			++n;
		if (n != 6 && n != 8)
			return false;
		uint8 o[4] = {0, 0, 0, 255};
		for (int32 i = 0; i < n / 2; ++i) {
			const int32 h = Hex1(s[2 * i]), l = Hex1(s[2 * i + 1]);
			if (h < 0 || l < 0)
				return false;
			o[i] = (uint8)(h * 16 + l);
		}
		c.r = o[0];
		c.g = o[1];
		c.b = o[2];
		c.a = o[3];
		return true;
	}

	// x,y,l,h : quatre ENTIERS. (11:45) L'ancienne lecture passait chaque morceau à Nombre(), qui prend la virgule
	// pour une virgule DÉCIMALE : « 540,0,540,960 » donnait x=540, y=1 (0,54 arrondi), l=541 ; chaque cadre était
	// décalé d'un pixel et rééchantillonné à 1081/1080. Le banc ne le voyait pas (critères pris au milieu des zones) :
	// le critère b0 lit désormais les rectangles exacts. L'ancienne lecture reste, comme mutation «
	// rect-virgule-decimale ».
	bool ReadRect(const char *s, Rect &r) {
		int32 v[4] = {0, 0, 0, 0};
		if (!Mute("rect-virgule-decimale")) {
			for (int32 i = 0; i < 4; ++i) {
				s = ReadInteger(s, v[i]);
				if (!s)
					return false;
				if (i < 3) {
					if (*s != ',')
						return false;
					++s;
				}
			}
			if (*s != 0)
				return false;
			r.x = v[0];
			r.y = v[1];
			r.l = v[2];
			r.h = v[3];
			return r.l > 0 && r.h > 0;
		}
		for (int32 i = 0; i < 4; ++i) {
			v[i] = Arrondi(Count(s));
			while (*s && *s != ',')
				++s;
			if (i < 3) {
				if (*s != ',')
					return false;
				++s;
			}
		}
		r.x = v[0];
		r.y = v[1];
		r.l = v[2];
		r.h = v[3];
		return r.l > 0 && r.h > 0;
	}

	// ---------------------------------------------------------------- la description
	enum class Kind { NK_Kind_Video, NK_Kind_Veil, NK_Kind_Card };

	struct Element {
			Kind genre = Kind::NK_Kind_Video;
			int32 line = 0; // la ligne de la description, pour nommer une faute
			// video
			NkString path;
			float32 start = 0.0f, vitesse = 1.0f;
			bool aSource = false, hasTarget = false;
			Rect source, target;
			// voile
			Rect zone;
			Color color;
			// carton
			NkString text;
			int32 cx = -1, cy = -1, size = 72, weight = 0, marge = 24, radius = 20;
			Color teinte{255, 255, 255, 255}, boite{0, 0, 0, 0};
			// commun aux voiles et aux cartons : la fenêtre de temps dans le plan
			float32 input = 0.0f, output = -1.0f, fade = 0.0f;
			// le carton déjà peint (RGBA, non prémultiplié), calculé une fois
			NkVector<uint8> sprite;
			int32 sl = 0, sh = 0;
	};

	struct Plan {
			float32 duree = 0.0f;
			int32 line = 0;
			NkVector<Element> elements;
	};

	struct Edit {
			NkString output;
			int32 l = 1080, h = 1920, ips = 30, qp = 20;
			Color background;
			NkString police = "inter";
			NkVector<Plan> shots;
	};

	// Découpe une ligne en mots ; « "..." » garde les espaces ; « # » hors guillemets finit la ligne.
	void Split(const char *l, NkVector<NkString> &mots) {
		char mot[2048];
		while (*l) {
			while (*l == ' ' || *l == '\t')
				++l;
			if (!*l || *l == '#')
				return;
			int32 n = 0;
			if (*l == '"') {
				++l;
				while (*l && *l != '"' && n < 2047)
					mot[n++] = *l++;
				if (*l == '"')
					++l;
			} else {
				while (*l && *l != ' ' && *l != '\t' && n < 2047) {
					// une option « cle="valeur avec espaces" »
					if (*l == '"') {
						++l;
						while (*l && *l != '"' && n < 2047)
							mot[n++] = *l++;
						if (*l == '"')
							++l;
						continue;
					}
					mot[n++] = *l++;
				}
			}
			mot[n] = 0;
			mots.PushBack(NkString(mot));
		}
	}

	// « cle=valeur » : rend la valeur si le mot commence par « cle= ».
	const char *Option(const NkString &mot, const char *key) {
		const char *m = mot.CStr();
		while (*key && *m == *key) {
			++m;
			++key;
		}
		return (*key == 0 && *m == '=') ? m + 1 : nullptr;
	}

	// 1 : option de temps lue ; 0 : ce n'en est pas une ; -1 : c'en est une, au nombre illisible.
	int32 TimeOptions(const NkString &mot, Element &e) {
		const char *v;
		float32 *target = nullptr;
		if ((v = Option(mot, "entree")))
			target = &e.input;
		else if ((v = Option(mot, "sortie")))
			target = &e.output;
		else if ((v = Option(mot, "fondu")))
			target = &e.fade;
		else
			return 0;
		return ReadNumber(v, *target) ? 1 : -1;
	}

	bool Read(const char *path, Edit &m, NkString &err) {
		const NkString all = NkFile::ReadAllText(path);
		if (all.Length() == 0) {
			err = NkString::Format("description vide ou illisible : %s", path);
			return false;
		}
		const char *p = all.CStr();
		int32 numero = 0;
		char line[4096];
		while (*p) {
			int32 n = 0;
			while (*p && *p != '\n') {
				if (*p != '\r' && n < 4095)
					line[n++] = *p;
				++p;
			}
			if (*p)
				++p;
			line[n] = 0;
			++numero;
			NkVector<NkString> mots;
			Split(line, mots);
			if (mots.Size() == 0)
				continue;
			const char *o = mots[0].CStr();
			const usize nm = mots.Size();
			auto faute = [&](const char *quoi) {
				err = NkString::Format("ligne %d : %s", numero, quoi);
				return false;
			};
			// (11:45) Tout nombre de la description passe par ReadNumber (strict) : illisible = faute nommée.
			auto entier = [&](const char *s, int32 &v) {
				float32 f = 0.0f;
				if (!ReadNumber(s, f))
					return false;
				v = Arrondi(f);
				return true;
			};
			auto illisible = [&](const NkString &mot) {
				return faute(NkString::Format("nombre illisible : %s", mot.CStr()).CStr());
			};
			if (Equal(o, "sortie")) {
				if (nm < 2)
					return faute("sortie sans chemin");
				m.output = mots[1];
			} else if (Equal(o, "format")) {
				if (nm < 4)
					return faute("format <largeur> <hauteur> <ips>");
				if (!entier(mots[1].CStr(), m.l) || !entier(mots[2].CStr(), m.h) || !entier(mots[3].CStr(), m.ips))
					return faute("format <largeur> <hauteur> <ips> : nombre illisible");
				if (m.l < 16 || m.h < 16 || m.ips < 1)
					return faute("format hors bornes");
			} else if (Equal(o, "qualite")) {
				if (nm < 2)
					return faute("qualite <qp>");
				if (!entier(mots[1].CStr(), m.qp))
					return illisible(mots[1]);
				m.qp = Maxi(0, Mini(51, m.qp));
			} else if (Equal(o, "fond")) {
				if (nm < 2 || !ReadColor(mots[1].CStr(), m.background))
					return faute("fond RRGGBB");
			} else if (Equal(o, "police")) {
				if (nm < 2)
					return faute("police inter | chemin.ttf");
				m.police = mots[1];
			} else if (Equal(o, "plan")) {
				Plan pl;
				pl.line = numero;
				if (nm >= 2 && !ReadNumber(mots[1].CStr(), pl.duree))
					return illisible(mots[1]);
				if (pl.duree <= 0.0f)
					return faute("plan <durée en s> (positive)");
				m.shots.PushBack(pl);
			} else if (Equal(o, "video") || Equal(o, "voile") || Equal(o, "carton")) {
				if (m.shots.Size() == 0)
					return faute("un ordre d'image avant le premier plan");
				if (nm < 2)
					return faute("ordre incomplet");
				Element e;
				e.line = numero;
				usize i = 2;
				if (Equal(o, "video")) {
					e.genre = Kind::NK_Kind_Video;
					e.path = mots[1];
					for (; i < nm; ++i) {
						const char *v;
						if ((v = Option(mots[i], "debut"))) {
							if (!ReadNumber(v, e.start))
								return illisible(mots[i]);
						} else if ((v = Option(mots[i], "vitesse"))) {
							if (!ReadNumber(v, e.vitesse))
								return illisible(mots[i]);
						} else if ((v = Option(mots[i], "source"))) {
							if (!ReadRect(v, e.source))
								return faute("source=x,y,l,h");
							e.aSource = true;
						} else if ((v = Option(mots[i], "cible"))) {
							if (!ReadRect(v, e.target))
								return faute("cible=x,y,l,h");
							e.hasTarget = true;
						} else
							return faute("option de video inconnue");
					}
				} else if (Equal(o, "voile")) {
					e.genre = Kind::NK_Kind_Veil;
					if (nm < 3 || !ReadRect(mots[1].CStr(), e.zone) || !ReadColor(mots[2].CStr(), e.color))
						return faute("voile x,y,l,h RRGGBBAA");
					for (i = 3; i < nm; ++i) {
						const int32 t = TimeOptions(mots[i], e);
						if (t < 0)
							return illisible(mots[i]);
						if (t == 0)
							return faute("option de voile inconnue");
					}
				} else {
					e.genre = Kind::NK_Kind_Card;
					e.text = mots[1];
					for (; i < nm; ++i) {
						const char *v;
						const int32 t = TimeOptions(mots[i], e);
						if (t < 0)
							return illisible(mots[i]);
						if (t > 0)
							continue;
						int32 *field = nullptr;
						if ((v = Option(mots[i], "x")))
							field = &e.cx;
						else if ((v = Option(mots[i], "y")))
							field = &e.cy;
						else if ((v = Option(mots[i], "taille")))
							field = &e.size;
						else if ((v = Option(mots[i], "graisse")))
							field = &e.weight;
						else if ((v = Option(mots[i], "marge")))
							field = &e.marge;
						else if ((v = Option(mots[i], "rayon")))
							field = &e.radius;
						if (field) {
							if (!entier(v, *field))
								return illisible(mots[i]);
						} else if ((v = Option(mots[i], "texte"))) {
							if (!ReadColor(v, e.teinte))
								return faute("texte=RRGGBB[AA]");
						} else if ((v = Option(mots[i], "boite"))) {
							if (!ReadColor(v, e.boite))
								return faute("boite=RRGGBBAA");
						} else
							return faute("option de carton inconnue");
					}
					if (e.size < 6 || e.weight < 0 || e.weight > 12)
						return faute("taille ou graisse hors bornes");
				}
				m.shots[m.shots.Size() - 1].elements.PushBack(e);
			} else {
				return faute("ordre inconnu");
			}
		}
		if (m.output.Length() == 0) {
			err = "aucune sortie";
			return false;
		}
		if (m.shots.Size() == 0) {
			err = "aucun plan";
			return false;
		}
		return true;
	}

	// ---------------------------------------------------------------- la police et les cartons
	struct Police {
			nkfont::NkFontFaceInfo info{};
			NkVector<nk_uint8> file;
			nkft_uint8 *embedded = nullptr;
			bool ok = false;

			~Police() {
				if (embedded)
					NkFontEmbedded::FreeDecompressedData(embedded);
			}
	};

	bool LoadFont(Police &p, const char *name) {
		if (Equal(name, "inter")) {
			const NkEmbeddedFontData *d = NkFontEmbedded::GetData(NkEmbeddedFontId::NK_EmbeddedFontId_Inter);
			if (!d)
				return false;
			nkft_uint32 size = 0;
			p.embedded = NkFontEmbedded::DecompressData(*d, &size);
			if (!p.embedded || size == 0)
				return false;
			p.ok = nkfont::NkInitFontFace(&p.info, p.embedded, (nkft_size)size);
		} else {
			p.file = NkFile::ReadAllBytes(name);
			if (p.file.Size() == 0)
				return false;
			p.ok = nkfont::NkInitFontFace(&p.info, &p.file[0], (nkft_size)p.file.Size());
		}
		return p.ok;
	}

	uint32 Utf8(const char *&s, const char *end) {
		const uint8 c = (uint8)*s++;
		if (c < 0x80)
			return c;
		const int32 n = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
		uint32 cp = c & (0x3Fu >> n);
		for (int32 i = 0; i < n && s < end; ++i)
			cp = (cp << 6) | ((uint8)*s++ & 0x3Fu);
		return cp;
	}

	// Avance d'une ligne en px (approche et crénage compris).
	float32 LineWidth(const Police &p, float32 ech, const char *deb, const char *end) {
		float32 x = 0.0f;
		NkGlyphId before = 0;
		const char *s = deb;
		while (s < end) {
			const NkGlyphId g = nkfont::NkFindGlyphIndex(&p.info, Utf8(s, end));
			if (before)
				x += (float32)nkfont::NkGetGlyphKernAdvance(&p.info, before, g) * ech;
			nkft_int32 aw = 0, lsb = 0;
			nkfont::NkGetGlyphHMetrics(&p.info, g, &aw, &lsb);
			x += (float32)aw * ech;
			before = g;
		}
		return x;
	}

	// Peint une ligne dans la couverture (cl x ch), ligne de base à « base », départ à x0 (fraction gardée : le
	// glyphe est rastérisé avec son décalage sous le pixel, l'espacement reste celui de la police).
	void PaintLine(const Police &p, float32 ech, const char *deb, const char *end, uint8 *cov, int32 cl, int32 ch,
				   float32 x0, int32 base) {
		float32 x = x0;
		NkGlyphId before = 0;
		NkVector<uint8> glyph;
		const char *s = deb;
		while (s < end) {
			const NkGlyphId g = nkfont::NkFindGlyphIndex(&p.info, Utf8(s, end));
			if (before)
				x += (float32)nkfont::NkGetGlyphKernAdvance(&p.info, before, g) * ech;
			const int32 xi = (int32)x;
			const float32 fx = x - (float32)xi;
			nkft_int32 bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
			nkfont::NkGetGlyphBitmapBox(&p.info, g, ech, ech, fx, 0.0f, &bx0, &by0, &bx1, &by1);
			const int32 gl = bx1 - bx0, gh = by1 - by0;
			if (gl > 0 && gh > 0) {
				glyph.Resize((usize)(gl * gh));
				for (usize i = 0; i < glyph.Size(); ++i)
					glyph[i] = 0;
				nkfont::NkMakeGlyphBitmap(&p.info, &glyph[0], gl, gh, gl, ech, ech, fx, 0.0f, g);
				for (int32 yy = 0; yy < gh; ++yy) {
					const int32 py = base + by0 + yy;
					if (py < 0 || py >= ch)
						continue;
					for (int32 xx = 0; xx < gl; ++xx) {
						const int32 px = xi + bx0 + xx;
						if (px < 0 || px >= cl)
							continue;
						uint8 &d = cov[py * cl + px];
						d = Maxi(d, glyph[(usize)(yy * gl + xx)]);
					}
				}
			}
			nkft_int32 aw = 0, lsb = 0;
			nkfont::NkGetGlyphHMetrics(&p.info, g, &aw, &lsb);
			x += (float32)aw * ech;
			before = g;
		}
	}

	// Couverture d'un rectangle arrondi (l x h, rayon r) au pixel (px, py), bord adouci sur un pixel.
	float32 RoundedCoverage(int32 px, int32 py, int32 l, int32 h, float32 r) {
		const float32 x = (float32)px + 0.5f, y = (float32)py + 0.5f;
		const float32 cx = x < r ? r : (x > (float32)l - r ? (float32)l - r : x);
		const float32 cy = y < r ? r : (y > (float32)h - r ? (float32)h - r : y);
		const float32 dx = x - cx, dy = y - cy;
		if (dx == 0.0f && dy == 0.0f)
			return 1.0f;
		const float32 c = r - math::NkSqrt(dx * dx + dy * dy) + 0.5f;
		return c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
	}

	// Le carton peint une fois pour toutes : texte (couverture épaissie de « graisse » px) sur sa boîte arrondie.
	bool PrepareCard(const Police &p, Element &e) {
		const float32 ech = nkfont::NkScaleForPixelHeight(&p.info, (float32)e.size);
		nkft_int32 asc = 0, desc = 0, gap = 0;
		nkfont::NkGetFontVMetrics(&p.info, &asc, &desc, &gap);
		const float32 lineHeight = (float32)(asc - desc + gap) * ech;
		// les lignes, coupées par « | »
		const char *t = e.text.CStr();
		const char *starts[16];
		const char *fins[16];
		int32 nl = 0;
		const char *d = t;
		for (const char *s = t;; ++s) {
			if (*s == '|' || *s == 0) {
				if (nl < 16) {
					starts[nl] = d;
					fins[nl] = s;
					++nl;
				}
				if (*s == 0)
					break;
				d = s + 1;
			}
		}
		float32 larg[16];
		float32 lmax = 0.0f;
		for (int32 i = 0; i < nl; ++i) {
			larg[i] = LineWidth(p, ech, starts[i], fins[i]);
			lmax = Maxi(lmax, larg[i]);
		}
		const int32 g = e.weight;
		const int32 cl = (int32)lmax + 2 * g + 4;
		const int32 ch = Arrondi(lineHeight * (float32)(nl - 1) + (float32)(asc - desc) * ech) + 2 * g + 4;
		NkVector<uint8> cov;
		cov.Resize((usize)(cl * ch));
		for (usize i = 0; i < cov.Size(); ++i)
			cov[i] = 0;
		for (int32 i = 0; i < nl; ++i)
			PaintLine(p, ech, starts[i], fins[i], &cov[0], cl, ch, (float32)(g + 2) + (lmax - larg[i]) * 0.5f,
					  g + 2 + Arrondi((float32)asc * ech + lineHeight * (float32)i));
		// La graisse : un maximum sur un disque de rayon g (le trait s'épaissit de g px de chaque côté).
		if (g > 0) {
			NkVector<uint8> bold;
			bold.Resize(cov.Size());
			for (int32 y = 0; y < ch; ++y)
				for (int32 x = 0; x < cl; ++x) {
					uint8 m = 0;
					for (int32 dy = -g; dy <= g; ++dy)
						for (int32 dx = -g; dx <= g; ++dx) {
							if (dx * dx + dy * dy > g * g + g)
								continue;
							const int32 xx = x + dx, yy = y + dy;
							if (xx < 0 || yy < 0 || xx >= cl || yy >= ch)
								continue;
							m = Maxi(m, cov[(usize)(yy * cl + xx)]);
						}
					bold[(usize)(y * cl + x)] = m;
				}
			cov = bold;
		}
		e.sl = cl + 2 * e.marge;
		e.sh = ch + 2 * e.marge;
		e.sprite.Resize((usize)(e.sl * e.sh * 4));
		const float32 ab = (float32)e.boite.a / 255.0f, at = (float32)e.teinte.a / 255.0f;
		for (int32 y = 0; y < e.sh; ++y)
			for (int32 x = 0; x < e.sl; ++x) {
				const float32 b = ab * RoundedCoverage(x, y, e.sl, e.sh, (float32)e.radius);
				const int32 tx = x - e.marge, ty = y - e.marge;
				const float32 c = (tx >= 0 && ty >= 0 && tx < cl && ty < ch)
									  ? at * (float32)cov[(usize)(ty * cl + tx)] / 255.0f
									  : 0.0f;
				const float32 a = c + b * (1.0f - c);
				uint8 *o = &e.sprite[(usize)((y * e.sl + x) * 4)];
				if (a <= 0.0f) {
					o[0] = o[1] = o[2] = o[3] = 0;
					continue;
				}
				o[0] = (uint8)Arrondi(((float32)e.teinte.r * c + (float32)e.boite.r * b * (1.0f - c)) / a);
				o[1] = (uint8)Arrondi(((float32)e.teinte.g * c + (float32)e.boite.g * b * (1.0f - c)) / a);
				o[2] = (uint8)Arrondi(((float32)e.teinte.b * c + (float32)e.boite.b * b * (1.0f - c)) / a);
				o[3] = (uint8)Arrondi(a * 255.0f);
			}
		return nl > 0;
	}

	// ---------------------------------------------------------------- la peinture d'une image
	// Le poids d'un voile ou d'un carton à l'instant t du plan : 0 hors de sa fenêtre, rampe de « fondu » à
	// l'entrée (seulement si entree > 0 : un carton d'accroche est plein dès la première image) et à la sortie.
	float32 Presence(const Element &e, float32 t) {
		if (t < e.input)
			return 0.0f;
		if (e.output >= 0.0f && t >= e.output)
			return 0.0f;
		float32 f = 1.0f;
		if (e.fade > 0.0f) {
			if (e.input > 0.0f)
				f = Mini(f, (t - e.input) / e.fade);
			if (e.output >= 0.0f)
				f = Mini(f, (e.output - t) / e.fade);
		}
		return f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
	}

	void Fill(uint8 *img, int32 L, int32 H, Color c) {
		for (int32 i = 0; i < L * H; ++i) {
			img[i * 3 + 0] = c.r;
			img[i * 3 + 1] = c.g;
			img[i * 3 + 2] = c.b;
		}
	}

	// Pose le rectangle « s » de l'image f dans le rectangle « c » de img (bilinéaire, bornée à s).
	void PaintVideo(uint8 *img, int32 L, int32 H, const media::NkVideoFrame &f, Rect s, Rect c) {
		if (f.width <= 0 || f.height <= 0 || f.rgba.Size() < (usize)(f.width * f.height * 4))
			return;
		if (Mute("cadre-decale"))
			c.x += 16;
		const float32 kx = (float32)s.l / (float32)c.l, ky = (float32)s.h / (float32)c.h;
		const int32 x0 = Maxi(0, c.x), x1 = Mini(L, c.x + c.l), y0 = Maxi(0, c.y), y1 = Mini(H, c.y + c.h);
		const float32 sx0 = (float32)Maxi(0, s.x), sx1 = (float32)Mini(f.width - 1, s.x + s.l - 1);
		const float32 sy0 = (float32)Maxi(0, s.y), sy1 = (float32)Mini(f.height - 1, s.y + s.h - 1);
		const uint8 *src = &f.rgba[0];
		for (int32 y = y0; y < y1; ++y) {
			float32 v = (float32)s.y + ((float32)(y - c.y) + 0.5f) * ky - 0.5f;
			v = v < sy0 ? sy0 : (v > sy1 ? sy1 : v);
			const int32 va = (int32)v;
			const int32 vb = Mini(va + 1, (int32)sy1);
			const float32 fy = v - (float32)va;
			for (int32 x = x0; x < x1; ++x) {
				float32 u = (float32)s.x + ((float32)(x - c.x) + 0.5f) * kx - 0.5f;
				u = u < sx0 ? sx0 : (u > sx1 ? sx1 : u);
				const int32 ua = (int32)u;
				const int32 ub = Mini(ua + 1, (int32)sx1);
				const float32 fx = u - (float32)ua;
				const uint8 *p00 = src + (va * f.width + ua) * 4;
				const uint8 *p01 = src + (va * f.width + ub) * 4;
				const uint8 *p10 = src + (vb * f.width + ua) * 4;
				const uint8 *p11 = src + (vb * f.width + ub) * 4;
				uint8 *o = img + (y * L + x) * 3;
				for (int32 k = 0; k < 3; ++k) {
					const float32 a = (float32)p00[k] + ((float32)p01[k] - (float32)p00[k]) * fx;
					const float32 b = (float32)p10[k] + ((float32)p11[k] - (float32)p10[k]) * fx;
					o[k] = (uint8)Arrondi(a + (b - a) * fy);
				}
			}
		}
	}

	void PaintVeil(uint8 *img, int32 L, int32 H, const Element &e, float32 weight) {
		const float32 a = weight * (float32)e.color.a / 255.0f;
		if (a <= 0.0f)
			return;
		const Rect &z = e.zone;
		const float32 c[3] = {(float32)e.color.r, (float32)e.color.g, (float32)e.color.b};
		for (int32 y = Maxi(0, z.y); y < Mini(H, z.y + z.h); ++y)
			for (int32 x = Maxi(0, z.x); x < Mini(L, z.x + z.l); ++x) {
				uint8 *o = img + (y * L + x) * 3;
				for (int32 k = 0; k < 3; ++k)
					o[k] = (uint8)Arrondi((float32)o[k] * (1.0f - a) + c[k] * a);
			}
	}

	void PaintCard(uint8 *img, int32 L, int32 H, const Element &e, float32 weight) {
		if (weight <= 0.0f || e.sl <= 0)
			return;
		const int32 cx = e.cx >= 0 ? e.cx : L / 2, cy = e.cy >= 0 ? e.cy : H / 2;
		const int32 ox = cx - e.sl / 2, oy = cy - e.sh / 2;
		for (int32 y = 0; y < e.sh; ++y) {
			const int32 py = oy + y;
			if (py < 0 || py >= H)
				continue;
			for (int32 x = 0; x < e.sl; ++x) {
				const int32 px = ox + x;
				if (px < 0 || px >= L)
					continue;
				const uint8 *s = &e.sprite[(usize)((y * e.sl + x) * 4)];
				const float32 a = weight * (float32)s[3] / 255.0f;
				if (a <= 0.0f)
					continue;
				uint8 *o = img + (py * L + px) * 3;
				for (int32 k = 0; k < 3; ++k)
					o[k] = (uint8)Arrondi((float32)o[k] * (1.0f - a) + (float32)s[k] * a);
			}
		}
	}

	// Un film ouvert pour un ordre « video » : lu en avançant, jamais relu depuis le début.
	struct Reader {
			media::NkVideoReader reader;
			media::NkVideoFrame image;
			float32 ips = 30.0f;
			int32 depart = 0, current = -1;
			bool finished = false;
	};

	// ---------------------------------------------------------------- le montage
	int32 Monter(Edit &m) {
		Police police;
		if (!LoadFont(police, m.police.CStr())) {
			NkPrintfOutput("[NkMontage] ECHEC : police illisible (%s)\n", m.police.CStr());
			return 2;
		}
		for (usize pi = 0; pi < m.shots.Size(); ++pi)
			for (usize ei = 0; ei < m.shots[pi].elements.Size(); ++ei) {
				Element &e = m.shots[pi].elements[ei];
				if (e.genre == Kind::NK_Kind_Card && !PrepareCard(police, e)) {
					NkPrintfOutput("[NkMontage] ECHEC : carton vide (ligne %d)\n", e.line);
					return 1;
				}
				// La place exacte de chaque carton : le monteur vérifie les zones sûres d'un canal (le haut, le bas et
				// le bord droit d'un réel sont couverts par l'interface) sur ces chiffres, pas à l'œil.
				if (e.genre == Kind::NK_Kind_Card) {
					const int32 cx = e.cx >= 0 ? e.cx : m.l / 2, cy = e.cy >= 0 ? e.cy : m.h / 2;
					const int32 x0 = cx - e.sl / 2, y0 = cy - e.sh / 2;
					NkPrintfOutput("[NkMontage] carton ligne %d : boite x %d..%d, y %d..%d (%dx%d)%s\n", e.line, x0,
								   x0 + e.sl, y0, y0 + e.sh, e.sl, e.sh,
								   (x0 < 0 || y0 < 0 || x0 + e.sl > m.l || y0 + e.sh > m.h) ? " DEBORDE de l'image"
																							: "");
				}
			}
		media::NkH264Encoder enc;
		if (!enc.Open(m.output.CStr(), m.l, m.h, m.ips, 1, m.qp, m.ips)) {
			NkPrintfOutput("[NkMontage] ECHEC : encodeur (%s, %dx%d)\n", m.output.CStr(), m.l, m.h);
			return 2;
		}
		NkVector<uint8> img;
		img.Resize((usize)(m.l * m.h * 3));
		int32 total = 0;
		int32 code = 0;
		for (usize pi = 0; pi < m.shots.Size() && code == 0; ++pi) {
			Plan &pl = m.shots[pi];
			int32 n = Arrondi(pl.duree * (float32)m.ips);
			if (Mute("une-image-de-moins") && pi + 1 == m.shots.Size())
				n -= 1;
			// Les films du plan, ouverts et placés à leur début.
			NkVector<Reader *> readers;
			for (usize ei = 0; ei < pl.elements.Size(); ++ei) {
				const Element &e = pl.elements[ei];
				if (e.genre != Kind::NK_Kind_Video) {
					readers.PushBack(nullptr);
					continue;
				}
				Reader *lc = new Reader();
				readers.PushBack(lc);
				if (!lc->reader.Open(e.path.CStr())) {
					NkPrintfOutput("[NkMontage] ECHEC : film illisible (ligne %d) : %s\n", e.line, e.path.CStr());
					code = 2;
					break;
				}
				const media::NkVideoReaderInfo &inf = lc->reader.Info();
				lc->ips = inf.fps > 0.0 ? (float32)inf.fps : (float32)m.ips;
				lc->depart = Mute("debut-ignore") ? 0 : Arrondi(e.start * lc->ips);
				if (lc->depart > 0 && !lc->reader.SeekFrame(lc->depart)) {
					NkPrintfOutput("[NkMontage] ECHEC : debut hors du film (ligne %d)\n", e.line);
					code = 2;
					break;
				}
				lc->current = lc->depart - 1;
			}
			for (int32 k = 0; k < n && code == 0; ++k) {
				const float32 t = (float32)k / (float32)m.ips;
				Fill(&img[0], m.l, m.h, m.background);
				for (usize ei = 0; ei < pl.elements.Size(); ++ei) {
					const Element &e = pl.elements[ei];
					if (e.genre == Kind::NK_Kind_Video) {
						Reader *lc = readers[ei];
						const int32 voulu = lc->depart + (int32)(t * e.vitesse * lc->ips + 0.001f);
						while (!lc->finished && (lc->current < voulu || lc->image.width <= 0)) {
							if (lc->reader.ReadFrame(lc->image))
								lc->current = lc->image.index >= 0 ? lc->image.index : lc->current + 1;
							else
								lc->finished = true; // le film s'arrête : sa dernière image reste figée
						}
						Rect s, c;
						if (e.aSource)
							s = e.source;
						else {
							s.l = lc->image.width;
							s.h = lc->image.height;
						}
						if (e.hasTarget)
							c = e.target;
						else {
							c.l = m.l;
							c.h = m.h;
						}
						PaintVideo(&img[0], m.l, m.h, lc->image, s, c);
					} else if (e.genre == Kind::NK_Kind_Veil) {
						if (!Mute("voile-muet"))
							PaintVeil(&img[0], m.l, m.h, e, Presence(e, t));
					} else {
						if (!Mute("carton-muet"))
							PaintCard(&img[0], m.l, m.h, e, Presence(e, t));
					}
				}
				if (!enc.WriteFrame(&img[0], media::NkVideoInputFormat::NK_VideoInputFormat_RGB24)) {
					NkPrintfOutput("[NkMontage] ECHEC : encodage de l'image %d\n", total);
					code = 2;
				}
				++total;
			}
			for (usize i = 0; i < readers.Size(); ++i)
				delete readers[i];
			NkPrintfOutput("[NkMontage] plan %d (ligne %d) : %d image(s)\n", (int32)pi + 1, pl.line, n);
		}
		if (!enc.Close() && code == 0) {
			NkPrintfOutput("[NkMontage] ECHEC : fermeture du mp4\n");
			code = 2;
		}
		if (code == 0)
			NkPrintfOutput("[NkMontage] OK : %d image(s), %.3f s, %dx%d a %d ips, qp %d -> %s\n", total,
						   (double)total / (double)m.ips, m.l, m.h, m.ips, m.qp, m.output.CStr());
		return code;
	}

	// ---------------------------------------------------------------- le banc
	// Deux films synthétiques (A : un carré gris dont la valeur dit l'indice de l'image, rouge à gauche, bleu à
	// droite ; B : vert), une description écrite sur disque (le lecteur de la description est donc éprouvé aussi),
	// le montage, puis la RELECTURE du mp4 produit par NkVideoReader et sept critères.
	bool BuildSource(const char *path, int32 n, bool green) {
		const int32 L = 160, H = 96;
		media::NkH264Encoder enc;
		if (!enc.Open(path, L, H, 30, 1, 12, 30))
			return false;
		NkVector<uint8> img;
		img.Resize((usize)(L * H * 3));
		for (int32 i = 0; i < n; ++i) {
			for (int32 y = 0; y < H; ++y)
				for (int32 x = 0; x < L; ++x) {
					uint8 *o = &img[(usize)((y * L + x) * 3)];
					if (green) {
						o[0] = 40;
						o[1] = 200;
						o[2] = 60;
					} else if (x < 32 && y < 32) {
						o[0] = o[1] = o[2] = (uint8)(8 * i);
					} else if (x < 80) {
						o[0] = 220;
						o[1] = 40;
						o[2] = 40;
					} else {
						o[0] = 40;
						o[1] = 60;
						o[2] = 220;
					}
				}
			if (!enc.WriteFrame(&img[0], media::NkVideoInputFormat::NK_VideoInputFormat_RGB24))
				return false;
		}
		return enc.Close();
	}

	int32 Banc(const char *dossier) {
		const NkString a = NkString::Format("%s/banc_a.mp4", dossier);
		const NkString b = NkString::Format("%s/banc_b.mp4", dossier);
		const NkString output = NkString::Format("%s/banc_sortie.mp4", dossier);
		const NkString descr = NkString::Format("%s/banc.nkmontage", dossier);
		if (!BuildSource(a.CStr(), 30, false) || !BuildSource(b.CStr(), 15, true)) {
			NkPrintfOutput("[banc] ECHEC : sources synthetiques (dossier %s)\n", dossier);
			return 1;
		}
		const NkString text = NkString::Format(
			"# banc de NkMontage\n"
			// clang-format off
												"sortie \"%s\"\n"
												"format 96 160 30\n"
												"qualite 12\n"
												"fond 202020\n"
												"police inter\n"
												"plan 0,5   # 15 images ; la virgule décimale est acceptée\n"
												"video \"%s\" debut=0.2 source=0,0,80,96 cible=0,0,80,96\n"
												"voile 0,48,80,48 00000080\n"
												"carton \"Ab\" x=48 y=128 taille=28 graisse=1 texte=FFFFFF boite=000000FF marge=4 rayon=4\n"
												"plan 0.3333\n"
												"video \"%s\" source=0,0,160,96 cible=0,0,96,160\n",
			// clang-format on
			output.CStr(), a.CStr(), b.CStr());
		if (!NkFile::WriteAllText(descr.CStr(), text.CStr())) {
			NkPrintfOutput("[banc] ECHEC : description non ecrite\n");
			return 1;
		}
		int32 red = 0;
		auto critere = [&](const char *name, bool ok, const NkString &detail) {
			NkPrintfOutput("[banc] %s %s (%s)\n", name, ok ? "VERT" : "ROUGE", detail.CStr());
			if (!ok)
				++red;
		};
		Edit m;
		NkString err;
		if (!Read(descr.CStr(), m, err)) {
			NkPrintfOutput("[banc] ECHEC : description refusee : %s\n", err.CStr());
			return 1;
		}
		// b0 (11:45) : les rectangles lus EXACTEMENT. Les critères d'image se prennent au milieu des zones et ne
		// voyaient pas un décalage d'un pixel (la virgule lue comme décimale : cible 0,1,81,96).
		{
			const Element &v = m.shots[0].elements[0];
			const Element &w = m.shots[0].elements[1];
			const bool ok = v.target.x == 0 && v.target.y == 0 && v.target.l == 80 && v.target.h == 96 &&
							v.source.x == 0 && v.source.y == 0 && v.source.l == 80 && v.source.h == 96 &&
							w.zone.x == 0 && w.zone.y == 48 && w.zone.l == 80 && w.zone.h == 48;
			critere("b0 rectangles", ok,
					NkString::Format("cible %d,%d,%d,%d ; voile %d,%d,%d,%d ; attendus 0,0,80,96 et 0,48,80,48",
									 v.target.x, v.target.y, v.target.l, v.target.h, w.zone.x, w.zone.y, w.zone.l,
									 w.zone.h));
		}
		// b7 (11:45) : un nombre collé à l'option suivante (une espace perdue) est REFUSÉ, ligne nommée.
		{
			const NkString faute = NkString::Format("%s/banc_faute.nkmontage", dossier);
			NkFile::WriteAllText(faute.CStr(), "sortie \"x.mp4\"\nplan 1\ncarton \"Ab\" taille=28graisse=1\n");
			Edit mf;
			NkString ef;
			const bool refuse = !Read(faute.CStr(), mf, ef);
			critere("b7 nombre strict", refuse, refuse ? ef : NkString("taille=28graisse=1 accepte"));
		}
		if (Monter(m) != 0)
			return 1;
		media::NkVideoReader r;
		if (!r.Open(output.CStr())) {
			NkPrintfOutput("[banc] ECHEC : le mp4 produit ne se relit pas\n");
			return 1;
		}
		const media::NkVideoReaderInfo inf = r.Info();
		int32 n = 0;
		int32 gray0 = -1, gray9 = -1, red5 = -1, fond5 = -1, veil5 = -1, lights5 = 0, red14 = -1, green15 = -1;
		media::NkVideoFrame f;
		while (r.ReadFrame(f)) {
			auto px = [&](int32 x, int32 y) {
				// Adresse du pixel (x, y).
				return &f.rgba[(usize)((y * f.width + x) * 4)];
			};
			if (n == 0)
				gray0 = px(16, 16)[1];
			if (n == 9)
				gray9 = px(16, 16)[1];
			if (n == 5) {
				red5 = px(60, 20)[0];
				fond5 = px(88, 20)[0];
				veil5 = px(60, 70)[0];
				for (int32 y = 114; y < 142; ++y)
					for (int32 x = 26; x < 70; ++x) {
						const uint8 *p = px(x, y);
						if (p[0] > 200 && p[1] > 200 && p[2] > 200)
							++lights5;
					}
			}
			if (n == 14)
				red14 = px(60, 20)[0];
			if (n == 15)
				green15 = px(48, 80)[1] - px(48, 80)[0];
			++n;
		}
		// b1 : le compte et la taille (15 + 10 images, 96x160).
		critere("b1 images", n == 25 && inf.width == 96 && inf.height == 160,
				NkString::Format("%d image(s), %dx%d, attendu 25, 96x160", n, inf.width, inf.height));
		// b2 : le temps de la source (debut=0.2 s -> image 6 de A, gris 48 ; 9 images plus loin : 120).
		critere("b2 debut et vitesse", gray0 >= 40 && gray0 <= 56 && gray9 >= 112 && gray9 <= 128,
				NkString::Format("gris %d et %d, attendus 48 et 120", gray0, gray9));
		// b3 : le cadre (le rouge de A en (60,20) ; hors de la cible, en (88,20), le fond 0x20).
		critere("b3 cadre", red5 >= 190 && fond5 <= 50,
				NkString::Format("rouge %d (>=190), fond %d (<=50)", red5, fond5));
		// b4 : le voile noir à 50 % sur le bas de la cible (220 -> 110).
		critere("b4 voile", veil5 >= 90 && veil5 <= 130, NkString::Format("rouge voile %d, attendu 110", veil5));
		// b5 : le carton (des pixels blancs du texte « Ab » autour de (48,128)).
		critere("b5 carton", lights5 >= 20, NkString::Format("%d pixel(s) clairs, au moins 20", lights5));
		// b6 : la coupe franche entre les plans (image 14 : A ; image 15 : B).
		critere("b6 coupe", red14 >= 190 && green15 >= 100,
				NkString::Format("rouge %d en 14, vert-rouge %d en 15", red14, green15));
		NkPrintfOutput("[banc] NkMontage : %s (%d rouge(s))\n", red == 0 ? "VERT" : "ROUGE", red);
		return red == 0 ? 0 : 1;
	}

} // namespace

int main(int argc, char **argv) {
	if (argc < 2 || Equal(argv[1], "--aide")) {
		NkPrintfOutput("NkMontage : monte des films en H.264 d'apres une description (.nkmontage)\n"
					   // clang-format off
					   "  NkMontage <fichier.nkmontage>\n"
					   "  NkMontage --banc=<dossier existant>   (NK_MONTAGE_MUTATION pour la contre-epreuve)\n"
					   "Le format est decrit en tete de Tools/NkMontage/src/main.cpp.\n");
		// clang-format on
		return argc < 2 ? 1 : 0;
	}
	const char *a = argv[1];
	if (a[0] == '-' && a[1] == '-' && a[2] == 'b' && a[3] == 'a' && a[4] == 'n' && a[5] == 'c' && a[6] == '=')
		return Banc(a + 7);
	Edit m;
	NkString err;
	if (!Read(a, m, err)) {
		NkPrintfOutput("[NkMontage] description refusee : %s\n", err.CStr());
		return 1;
	}
	return Monter(m);
}
