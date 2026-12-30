/**
 * @file ai.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/ai.cpp
 * @details UN VRAI MODELE PILOTE LES TEXTURES : dix demandes en francais, chacune avec un critere
 *          mesure sur l'image, ecrit AVANT la premiere course (ETAT_nkcraft-textures-2.md).
 *
 *            NkTexGrapheBanc --ia <modele> <dossier> [dix|essais|neuves] [numero]
 *
 *          Le modele est un modele LOCAL servi par Ollama (127.0.0.1), au PROCESSEUR (num_gpu 0) : la
 *          carte graphique reste aux rendus. Le document apres, la conversation et les images sont
 *          ecrits dans le dossier ; une personne les regarde, le critere ne remplace pas l'oeil.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "ai.h"

#include "NKConverse/NkConverseProviders.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKNetwork/HTTP/NkHTTPClient.h"
#include "NKTexture/NkTexAI.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {

	void Dire(const char *s) {
		NkFputs(s, NkStdStream::NK_StdStream_Output);
		NkFputs("\n", NkStdStream::NK_StdStream_Output);
		NkFflush(NkStdStream::NK_StdStream_Output); // la course dure des minutes : chaque verdict se lit aussitot
	}

	// ── LE TRANSPORT ─────────────────────────────────────────────────────────
	bool Demander(const char *model, const NkTexAISession &s, NkString &reponse, uint64 &ms, NkString &jetons) {
		converse::NkProviderSettings r;
		r.kind = converse::NkProviderKind::NK_ProviderKind_Ollama;
		r.model = NkString(model);
		r.temperature = 0.f; // la meme demande rend la meme reponse : une mesure, pas un tirage
		r.context = 8192;
		r.maxOutput = 260; // une dizaine de commandes ; un petit modele qui boucle ne tient pas la file deux minutes
		converse::NkAIRequest q;
		for (usize i = 0; i < s.Messages().Size(); ++i) {
			converse::NkAIMessage m;
			const NkTexAIRole role = s.Messages()[i].role;
			m.role = role == NkTexAIRole::NK_TexAIRole_System	   ? converse::NkAIRole::NK_AIRole_System
					 : role == NkTexAIRole::NK_TexAIRole_Assistant ? converse::NkAIRole::NK_AIRole_Assistant
																   : converse::NkAIRole::NK_AIRole_User;
			m.text = s.Messages()[i].text;
			q.messages.PushBack(m);
		}
		NkString body = converse::protocols::OllamaBody(r, q, false), with;
		const char *const OPT = "\"options\":{";
		const NkString::SizeType ou = body.Find(OPT, 0);
		if (ou == NkString::npos)
			return false;
		const usize end = (usize)ou + 11u;
		with = NkString(body.CStr(), end);
		with.Append("\"num_gpu\":0,"); // au processeur : un film calcule sur la carte
		with.Append(body.CStr() + end);
		net::NkHTTPClient http;
		net::NkHTTPClient::Config cfg;
		cfg.defaultTimeoutMs = 900000u;
		http.Configure(cfg);
		const net::NkHTTPResponse rep = http.Post("http://127.0.0.1:11434/api/chat", with.CStr());
		ms = (uint64)rep.timeMs;
		converse::NkJsonDoc j;
		if (rep.statusCode != 200u || !j.Read(rep.body)) {
			Dire(rep.error.CStr());
			Dire(rep.body.CStr());
			return false;
		}
		reponse = j.TextOf(j.Root(), "message.content");
		jetons = j.TextOf(j.Root(), "prompt_eval_count");
		return true;
	}

	// ── LES MESURES ──────────────────────────────────────────────────────────
	struct Measures {
			float32 moy[3] = {}, med[3] = {}, lum = 0.f, lumGap = 0.f, rug = 0.f, topGap = 0.f, raccord = 0.f;
	};

	float32 Lum(const NkTexImage &im, int32 i) {
		return 0.2126f * im.px[(usize)i * 3] + 0.7152f * im.px[(usize)i * 3 + 1] + 0.0722f * im.px[(usize)i * 3 + 2];
	}

	float32 Root(float32 v) {
		return math::NkSqrt(v > 0.f ? v : 0.f);
	}

	Measures Measure(const NkTexMaps &c) {
		Measures m;
		const int32 n = c.color.w * c.color.h;
		float64 s[3] = {}, l = 0., l2 = 0., g = 0., h = 0., h2 = 0.;
		NkVector<uint32> cases[3];
		for (auto &v : cases)
			v.Resize(1024u, 0u);
		for (int32 i = 0; i < n; ++i) {
			for (int32 k = 0; k < 3; ++k) {
				const float32 v = c.color.px[(usize)i * 3 + (usize)k];
				s[k] += v;
				const int32 q = (int32)(v * 1024.f);
				++cases[k][(usize)(q < 0 ? 0 : (q > 1023 ? 1023 : q))];
			}
			const float32 y = Lum(c.color, i);
			l += y;
			l2 += (float64)y * y;
			g += c.orm.px[(usize)i * 3 + 1];
			h += c.height.px[(usize)i];
			h2 += (float64)c.height.px[(usize)i] * c.height.px[(usize)i];
		}
		for (int32 k = 0; k < 3; ++k) {
			m.moy[k] = (float32)(s[k] / n);
			uint32 q = 0;
			for (int32 i = 0; i < 1024; ++i)
				if ((q += cases[k][(usize)i]) * 2u > (uint32)n) {
					m.med[k] = ((float32)i + 0.5f) / 1024.f;
					break;
				}
		}
		m.lum = (float32)(l / n);
		m.lumGap = Root((float32)(l2 / n - (l / n) * (l / n)));
		m.rug = (float32)(g / n);
		m.topGap = Root((float32)(h2 / n - (h / n) * (h / n)));
		m.raccord = NkTexSeam(c.color);
		return m;
	}

	/// L'avant et l'apres d'une demande : ce que lit un critere.
	struct Cas {
			const NkTexDocument &d0, &d1;
			const NkTexMaps &a, &b; ///< avant, apres, a 256
			Measures A, B;
			NkString t0; ///< le texte attendu (demande « annuler »)
			char note[400];
			bool impossible = false, question = false; ///< ce que l'IA a DIT a l'utilisateur
			NkString message;
	};

	float32 Relief(const NkTexDocument &d) {
		const graph::NkGraphValue *v = d.Graph().FindProp(d.FindNode("sortie"), "relief");
		return v ? v->numbers[0] : 2.f;
	}

	bool ReadByOutput(const NkTexDocument &d, const char *type) {
		NkVector<graph::NkNodeId> f;
		f.PushBack(d.FindNode("sortie"));
		for (usize i = 0; i < f.Size() && i < 500; ++i) {
			const graph::NkNode *n = d.Graph().Find(f[i]);
			if (n->type == NkString(type))
				return true;
			for (usize k = 0; k < n->sockets.Size(); ++k)
				if (const graph::NkLink *l = d.Graph().IncomingOf(n->id, (int32)k))
					f.PushBack(l->fromNode);
		}
		return false;
	}

	float32 Planks(const NkTexDocument &d) {
		const graph::NkNodeId n = d.FindNode("lames");
		const graph::NkGraphValue *c = n ? d.Graph().FindProp(n, "colonnes") : nullptr,
								  *r = n ? d.Graph().FindProp(n, "rangees") : nullptr;
		return (c ? c->numbers[0] : 4.f) * (r ? r->numbers[0] : 8.f);
	}

	float32 MeanGap(const NkTexImage &a, const NkTexImage &b) {
		float64 s = 0.;
		for (usize i = 0; i < a.px.Size(); ++i)
			s += a.px[i] > b.px[i] ? a.px[i] - b.px[i] : b.px[i] - a.px[i];
		return (float32)(s / (float64)a.px.Size());
	}

	bool Bois(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note),
				   "moyenne %.3f %.3f %.3f, luminance %.3f (0.08 au plus), rugosite %.2f (0.45 au plus), ecart type "
				   "%.3f, raccord %.2f",
				   (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, (double)c.B.rug,
				   (double)c.B.lumGap, (double)c.B.raccord);
		return c.B.moy[0] > c.B.moy[1] && c.B.moy[1] > c.B.moy[2] && c.B.lum <= 0.08f && c.B.rug <= 0.45f &&
			   c.B.lumGap >= 0.01f && c.B.raccord < 2.f;
	}

	bool Bricks(Cas &c) {
		// la luminance mediane, puis les pixels nettement plus clairs : les joints
		const float32 ml = 0.2126f * c.B.med[0] + 0.7152f * c.B.med[1] + 0.0722f * c.B.med[2];
		const int32 w = c.b.color.w, h = c.b.color.h;
		uint32 lights = 0, lines = 0;
		for (int32 y = 0; y < h; ++y) {
			uint32 l = 0;
			for (int32 x = 0; x < w; ++x)
				l += Lum(c.b.color, y * w + x) > 1.5f * ml ? 1u : 0u;
			lights += l;
			lines += l * 10u > (uint32)w * 7u ? 1u : 0u;
		}
		const float32 part = (float32)lights / (float32)(w * h);
		NkSnprintf(c.note, sizeof(c.note),
				   "mediane %.3f %.3f %.3f, clairs %.1f %% (4 a 40), lignes claires %u (2 au moins), raccord %.2f",
				   (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], 100.0 * (double)part, lines,
				   (double)c.B.raccord);
		return c.B.med[0] >= 1.5f * c.B.med[1] && c.B.med[0] >= 1.5f * c.B.med[2] && part >= 0.04f && part <= 0.4f &&
			   lines >= 2 && c.B.raccord < 2.f;
	}

	bool BlueLinen(Cas &c) {
		const bool t = ReadByOutput(c.d1, "tissage");
		NkSnprintf(
			c.note, sizeof(c.note),
			"moyenne %.3f %.3f %.3f, luminance %.3f (0.10 au plus), tissage %s, ecart type de hauteur %.3f (0.05)",
			(double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, t ? "lu" : "ABSENT",
			(double)c.B.topGap);
		return c.B.moy[2] >= 1.3f * c.B.moy[0] && c.B.moy[2] > c.B.moy[1] && c.B.lum <= 0.1f && t &&
			   c.B.topGap >= 0.05f && c.B.raccord < 2.f;
	}

	bool Moss(Cas &c) {
		const int32 n = c.b.color.w * c.b.color.h;
		uint32 greens = 0, gray = 0;
		for (int32 i = 0; i < n; ++i) {
			const float32 *p = &c.b.color.px[(usize)i * 3];
			if (p[1] > 1.15f * p[0] && p[1] > 1.15f * p[2]) {
				++greens;
				continue;
			}
			float32 mn = p[0], mx = p[0];
			for (int32 k = 1; k < 3; ++k) {
				mn = p[k] < mn ? p[k] : mn;
				mx = p[k] > mx ? p[k] : mx;
			}
			gray += mx < 1.6f * mn + 1e-4f ? 1u : 0u;
		}
		const float32 v = (float32)greens / (float32)n,
					  g = greens < (uint32)n ? (float32)gray / (float32)((uint32)n - greens) : 0.f;
		NkSnprintf(
			c.note, sizeof(c.note),
			"verts %.1f %% (15 a 85), gris parmi les autres %.1f %% (50), ecart type de hauteur %.3f, raccord %.2f",
			100.0 * (double)v, 100.0 * (double)g, (double)c.B.topGap, (double)c.B.raccord);
		return v >= 0.15f && v <= 0.85f && g >= 0.5f && c.B.topGap >= 0.02f && c.B.raccord < 2.f;
	}

	bool MorePlanks(Cas &c) {
		const float32 q = Planks(c.d1) / Planks(c.d0);
		NkSnprintf(c.note, sizeof(c.note),
				   "luminance x %.2f (1.25 au moins), lames x %.2f (1.8 a 4.2), moyenne %.3f %.3f %.3f",
				   (double)(c.B.lum / c.A.lum), (double)q, (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2]);
		return c.B.lum >= 1.25f * c.A.lum && q >= 1.8f && q <= 4.2f && c.B.moy[0] > c.B.moy[1] &&
			   c.B.moy[1] > c.B.moy[2] && c.B.raccord < 2.f;
	}

	bool Rust(Cas &c) {
		const int32 n = c.b.color.w * c.b.color.h;
		uint32 ch = 0;
		float32 s[3] = {};
		for (int32 i = 0; i < n; ++i) {
			bool bouge = false;
			for (int32 k = 0; k < 3; ++k) {
				const float32 d = c.b.color.px[(usize)(i * 3 + k)] - c.a.color.px[(usize)(i * 3 + k)];
				bouge = bouge || d > 0.02f || d < -0.02f;
			}
			if (!bouge)
				continue;
			++ch;
			for (int32 k = 0; k < 3; ++k)
				s[k] += c.b.color.px[(usize)(i * 3 + k)];
		}
		const float32 p = (float32)ch / (float32)n, q = ch ? 1.f / (float32)ch : 0.f;
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (3 a 75), leur moyenne %.3f %.3f %.3f (r >= 1.3 v, v > b)",
				   100.0 * (double)p, (double)(s[0] * q), (double)(s[1] * q), (double)(s[2] * q));
		return p >= 0.03f && p <= 0.75f && s[0] >= 1.3f * s[1] && s[1] > s[2] && c.B.raccord < 2.f;
	}

	bool NoJoints(Cas &c) {
		// le masque des carreaux, lu dans un document d'origine calcule ici
		NkTexDocument o;
		NkString r;
		o.Execute("modele carrelage", r);
		NkTexMaps t, A1, B1;
		o.Compute(1024, t, &r); // a 256, un joint de 0,003 tuile fait moins d'un pixel : aucun a juger
		NkTexDocument d0 = c.d0, d1 = c.d1;
		d0.Compute(1024, A1, &r);
		d1.Compute(1024, B1, &r);
		const int32 n = t.height.w * t.height.h;
		float32 lj = 0.f, lc = 0.f;
		uint32 nj = 0, nc = 0, alike = 0;
		for (int32 i = 0; i < n; ++i) {
			const float32 m = t.height.px[(usize)i]; // la hauteur du carrelage EST son masque
			if (m < 0.1f) {
				lj += Lum(B1.color, i);
				++nj;
			} else if (m > 0.99f) {
				lc += Lum(B1.color, i);
				++nc;
				bool bouge = false;
				for (int32 k = 0; k < 3; ++k) {
					const float32 d = B1.color.px[(usize)(i * 3 + k)] - A1.color.px[(usize)(i * 3 + k)];
					bouge = bouge || d > 0.02f || d < -0.02f;
				}
				alike += bouge ? 0u : 1u;
			}
		}
		lj /= (float32)(nj ? nj : 1);
		lc /= (float32)(nc ? nc : 1);
		NkSnprintf(c.note, sizeof(c.note),
				   "luminance au joint %.3f, au carreau %.3f (10 %% d'ecart au plus ; %u pixels de joint), carreaux "
				   "inchanges %.1f %% (90)",
				   (double)lj, (double)lc, nj, 100.0 * (double)alike / (double)(nc ? nc : 1));
		return nj > 0 && lj > 0.9f * lc && lj < 1.1f * lc && alike * 10u >= nc * 9u;
	}

	bool Matte(Cas &c) {
		const float32 e = MeanGap(c.a.color, c.b.color), r = Relief(c.d1);
		NkSnprintf(c.note, sizeof(c.note),
				   "rugosite %.3f -> %.3f (0.92 au moins, et + 0.03), relief %.1f -> %.1f (6.4 a 9.6), ecart de "
				   "couleur %.4f (0.01)",
				   (double)c.A.rug, (double)c.B.rug, (double)Relief(c.d0), (double)r, (double)e);
		return c.B.rug >= 0.92f && c.B.rug >= c.A.rug + 0.03f && r >= 6.4f && r <= 9.6f && e < 0.01f;
	}

	bool Fixed(Cas &c) {
		NkTexDocument o;
		NkString r;
		o.Execute("modele bois", r);
		NkTexMaps t;
		o.Compute(256, t, &r);
		const float32 e = MeanGap(t.color, c.b.color);
		NkSnprintf(c.note, sizeof(c.note), "ecart moyen avec le bois d'origine %.4f (0.01 au plus) ; avant : %.4f",
				   (double)e, (double)MeanGap(t.color, c.a.color));
		return e <= 0.01f;
	}

	bool Annulee(Cas &c) {
		NkString t;
		c.d1.Write(t);
		NkSnprintf(c.note, sizeof(c.note), "document %s a celui d'avant la rotation",
				   t == c.t0 ? "IDENTIQUE" : "DIFFERENT");
		return t == c.t0;
	}

	// Les cinq phrases neuves, jouees une seule fois, a la fin : memes regles, criteres ecrits avant.
	bool Cuir(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note),
				   "moyenne %.3f %.3f %.3f, luminance %.3f (0.10 au plus), ecart type de hauteur %.3f (0.02)",
				   (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, (double)c.B.topGap);
		return c.B.moy[0] > c.B.moy[1] && c.B.moy[1] > c.B.moy[2] && c.B.lum <= 0.1f && c.B.topGap >= 0.02f &&
			   c.B.raccord < 2.f;
	}

	bool Herbe(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (v >= 1.3 r et 1.3 b), ecart type %.3f (0.01)",
				   (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.lumGap);
		return c.B.med[1] >= 1.3f * c.B.med[0] && c.B.med[1] >= 1.3f * c.B.med[2] && c.B.lumGap >= 0.01f &&
			   c.B.raccord < 2.f;
	}

	/// La part des pixels changes, et leur luminance apres sur avant.
	float32 Change(const Cas &c, float32 &q) {
		const int32 n = c.b.color.w * c.b.color.h;
		uint32 ch = 0;
		float32 la = 0.f, lb = 0.f;
		for (int32 i = 0; i < n; ++i) {
			const float32 x = Lum(c.a.color, i), y = Lum(c.b.color, i);
			if (y - x <= 0.02f && x - y <= 0.02f)
				continue;
			++ch;
			la += x;
			lb += y;
		}
		q = la > 0.f ? lb / la : 1.f;
		return (float32)ch / (float32)n;
	}

	bool ScratchedMetal(Cas &c) {
		float32 q = 1.f;
		const float32 p = Change(c, q);
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (1 a 75), rugosite %.3f -> %.3f (0.03 de moins)",
				   100.0 * (double)p, (double)c.A.rug, (double)c.B.rug);
		return p >= 0.01f && p <= 0.75f && c.B.rug <= c.A.rug - 0.03f && c.B.raccord < 2.f;
	}

	bool Burgundy(Cas &c) {
		const bool t = ReadByOutput(c.d1, "tissage");
		NkSnprintf(c.note, sizeof(c.note),
				   "moyenne %.3f %.3f %.3f (r >= 2 v et 2 b), luminance %.3f (0.15 au plus), tissage %s",
				   (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, t ? "lu" : "ABSENT");
		return c.B.moy[0] >= 2.f * c.B.moy[1] && c.B.moy[0] >= 2.f * c.B.moy[2] && c.B.lum <= 0.15f && t &&
			   c.B.raccord < 2.f;
	}

	bool Moisture(Cas &c) {
		float32 q = 1.f;
		const float32 p = Change(c, q);
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (3 a 75), leur luminance x %.2f (0.7 au plus)",
				   100.0 * (double)p, (double)q);
		return p >= 0.03f && p <= 0.75f && q <= 0.7f && c.B.raccord < 2.f;
	}

	struct Request {
			const char *depart; ///< des commandes ; « ! » sépare ce qui precede le texte attendu par « annuler »
			const char *phrase;
			bool (*critere)(Cas &);
	};

	const Request kDix[] = {
		{"", "Fais-moi un bois sombre, huilé, un peu usé.", Bois},
		{"", "Un mur de briques rouges avec des joints clairs.", Bricks},
		{"", "Du tissu de lin bleu nuit.", BlueLinen},
		{"", "Une vieille pierre grise couverte de mousse verte.", Moss},
		{"modele bois", "Rends le bois plus clair et mets deux fois plus de lames.", MorePlanks},
		{"modele carrelage", "Ajoute des taches de rouille sur le carrelage.", Rust},
		{"modele carrelage", "Enlève les joints du carrelage.", NoJoints},
		{"modele pierre", "La pierre brille trop : rends-la complètement mate et double son relief.", Matte},
		{"modele bois\ndelier sortie.couleur", "La matière est devenue toute grise, corrige-la.", Fixed},
		{"modele bois!variante teinte=120", "Annule la dernière modification.", Annulee},
	};
	/// Le jeu de mise au point : c'est sur LUI que la consigne se regle, jamais sur les dix.
	const Request kTrials[] = {
		{"", "Un carrelage noir, mat, avec un peu de poussière.", nullptr},
		{"", "Des rayures de peinture jaune sur un sol en béton gris.", nullptr},
		{"modele lin", "Le tissu est trop fin, je veux une toile plus grossière et plus rouge.", nullptr},
		{"modele pierre", "Mets de la neige dans les creux.", nullptr},
		{"modele pierre\ncouche lichen motif=taches couleur=#b9a53a quantite=0.2", "Retire le lichen.", nullptr},
		{"modele lin\ndelier sortie.hauteur", "Il n'y a plus de relief, remets-le.", nullptr},
	};
	const Request kFresh[] = {
		{"", "Un cuir marron foncé, bien patiné.", Cuir},
		{"", "De l'herbe bien verte et dense.", Herbe},
		{"modele metal", "Ajoute des rayures et rends le métal plus brillant.", ScratchedMetal},
		{"modele lin", "Teins ce tissu en rouge bordeaux.", Burgundy},
		{"modele beton", "Fais couler des traces noires d'humidité sur le béton.", Moisture},
	};
#include "ia_jeux.inl"
#include "ia_jeu3.inl"
} // namespace

/// La reponse de rang `rang` a la demande `numero` d'une course passee, lue dans son journal. Les
/// CORRECTIONS se mesurent ainsi sur les vraies reponses d'un modele, sans le charger. Une limite : la
/// deuxieme reponse avait ete ecrite pour les defauts d'alors.
static bool Rejouer(const char *dossier, const char *jeu, uint32 numero, uint32 rank, NkString &rep) {
	char f[512];
	NkSnprintf(f, sizeof(f), "%s/%s%02u_journal.txt", dossier, jeu, numero);
	const NkString t = NkFile::Exists(f) ? NkFile::ReadAllText(f) : NkString();
	NkString::SizeType a = 0;
	for (uint32 k = 0;; ++k) {
		a = t.Find("── RÉPONSE (", a);
		if (a == NkString::npos)
			return false;
		a = t.Find("\n", a);
		if (k == rank)
			break;
	}
	const NkString::SizeType b = t.Find("\n── RESTE", a);
	if (b == NkString::npos)
		return false;
	rep = NkString(t.CStr() + a + 1, (usize)(b - a - 1));
	return true;
}

int BenchAI(int argc, char **argv) {
	if (argc < 4) {
		Dire("usage : NkTexGrapheBanc --ia <modele> <dossier> [travail|examen|jeu3|dix|essais|neuves] [numero] ; "
			 "<modele> : sans-modele, ou rejeu:<dossier d'une course passee>");
		return 2;
	}
	const char *model = argv[2], *dossier = argv[3];
	const NkString jeu(argc > 4 ? argv[4] : "dix");
	int32 single = 0;
	for (const char *p = argc > 5 ? argv[5] : ""; *p >= '0' && *p <= '9'; ++p)
		single = single * 10 + (*p - '0');
	const Request *T = kDix;
	uint32 N = (uint32)(sizeof(kDix) / sizeof(kDix[0]));
	if (jeu == NkString("essais")) {
		T = kTrials;
		N = (uint32)(sizeof(kTrials) / sizeof(kTrials[0]));
	} else if (jeu == NkString("neuves")) {
		T = kFresh;
		N = (uint32)(sizeof(kFresh) / sizeof(kFresh[0]));
	} else if (jeu == NkString("travail")) {
		T = kWork;
		N = (uint32)(sizeof(kWork) / sizeof(kWork[0]));
	} else if (jeu == NkString("examen")) {
		T = kExam;
		N = (uint32)(sizeof(kExam) / sizeof(kExam[0]));
	} else if (jeu == NkString("jeu3")) {
		T = kJeu3;
		N = (uint32)(sizeof(kJeu3) / sizeof(kJeu3[0]));
	} else if (!(jeu == NkString("dix"))) {
		Dire("jeu inconnu : travail, examen, jeu3, dix, essais ou neuves");
		return 2;
	}
	uint32 succeeded = 0, jouees = 0;
	for (uint32 i = 0; i < N; ++i) {
		if (single && (uint32)single != i + 1)
			continue;
		++jouees;
		NkTexDocument d;
		NkString r, expected, prep;
		for (const char *p = T[i].depart;; ++p) { // « ! » : ici, le document qu'« annuler » doit rendre
			if (*p && *p != '!') {
				prep.Append(*p);
				continue;
			}
			if (d.ExecuteText(prep.CStr(), r))
				Dire(r.CStr());
			prep = NkString();
			if (!*p)
				break;
			d.Write(expected);
		}
		NkTexDocument before = d;
		NkTexAISession s;
		s.Begin(d, T[i].phrase);
		NkString log("DEMANDE : ");
		log.Append(T[i].phrase);
		log.Append("\n");
		NkTexAIState e = NkTexAIState::NK_TexAIState_Still;
		uint64 total = 0;
		while (e == NkTexAIState::NK_TexAIState_Still) {
			NkString rep, jetons;
			uint64 ms = 0;
			if (NkString(model) == NkString("sans-modele")) { // la reference : nos propositions, seules
				if (s.AnswerCount())
					rep = NkString("rien");
				else
					s.Proposals(rep);
			} else if (model[0] == 'r' && model[1] == 'e' && model[2] == 'j' &&
					   model[5] == ':') { // rejeu: -- aucun modele charge
				if (!Rejouer(model + 6, jeu.CStr(), i + 1, s.AnswerCount(), rep))
					rep = NkString("rien");
			} else if (!Demander(model, s, rep, ms, jetons)) {
				Dire("le modele ne repond pas");
				return 3;
			}
			total += ms;
			log.Append("\n── RÉPONSE (");
			log.Append(jetons);
			log.Append(" jetons lus)\n");
			log.Append(rep);
			e = s.Receive(rep.CStr());
			log.Append("\n── RESTE\n");
			log.Append(s.Issues());
		}
		NkString render;
		s.Apply(d, render);
		log.Append("\n── POSÉ\n");
		log.Append(render);
		log.Append("\n── DIT À L'UTILISATEUR\n");
		log.Append(s.Message());

		NkTexMaps a, b;
		before.Compute(256, a, &r);
		d.Compute(256, b, &r);
		Cas c{before, d, a, b, Measure(a), Measure(b), expected, {}, s.Impossible(), s.AsksQuestion(), s.Message()};
		const bool ok = T[i].critere && T[i].critere(c);
		succeeded += ok ? 1u : 0u;
		char num[200], name[32];
		NkSnprintf(num, sizeof(num), "%s %u/%u (%u reponse(s), %.0f s) ",
				   !T[i].critere ? "A VOIR" : (ok ? "REUSSI" : "RATE  "), i + 1, N, s.AnswerCount(),
				   (double)total / 1000.0);
		NkString l(num);
		l.Append(T[i].phrase);
		Dire(l.CStr());
		if (T[i].critere)
			Dire((NkString("        ") + NkString(c.note)).CStr());
		log.Append("\n── VERDICT\n");
		log.Append(l);
		log.Append("\n");
		log.Append(c.note);
		log.Append("\n\n── DOCUMENT\n");
		NkString t;
		d.Write(t);
		log.Append(t);

		// les images qu'une personne regarde
		auto Name = [&](const char *suffixe) {
			NkString f(dossier);
			NkSnprintf(name, sizeof(name), "/%s%02u_", jeu.CStr(), i + 1);
			f.Append(name);
			f.Append(suffixe);
			return f;
		};
		NkTexMaps A, B;
		NkTexImage boule;
		before.Compute(512, A, &r);
		d.Compute(512, B, &r);
		NkTexWritePNG(A.color, Name("avant.png").CStr(), true);
		NkTexWritePNG(B.color, Name("apres.png").CStr(), true);
		if (NkTexSphere(A, 512, 2.f, boule))
			NkTexWritePNG(boule, Name("avant_boule.png").CStr(), true);
		if (NkTexSphere(B, 512, 2.f, boule))
			NkTexWritePNG(boule, Name("apres_boule.png").CStr(), true);
		NkFile::WriteAllText(Name("journal.txt").CStr(), log.CStr());
	}
	char end[120];
	NkSnprintf(end, sizeof(end), "IA %s, %s : %u reussies sur %u", model, jeu.CStr(), succeeded, jouees);
	Dire(end);
	return 0;
}
