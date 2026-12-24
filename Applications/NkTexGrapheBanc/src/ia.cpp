// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ia.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// UN VRAI MODELE PILOTE LES TEXTURES : dix demandes en francais, chacune avec un critere
// mesure sur l'image, ecrit AVANT la premiere course (ETAT_nkcraft-textures-2.md).
//
//   NkTexGrapheBanc --ia <modele> <dossier> [dix|essais|neuves] [numero]
//
// Le modele est un modele LOCAL servi par Ollama (127.0.0.1), au PROCESSEUR (num_gpu 0) : la
// carte graphique reste aux rendus. Le document apres, la conversation et les images sont
// ecrits dans le dossier ; une personne les regarde, le critere ne remplace pas l'oeil.

#include "ia.h"

#include "NKConverse/NkConverseProviders.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKNetwork/HTTP/NkHTTPClient.h"
#include "NKTexture/NkTexIA.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {

	void Dire(const char *s) {
		NkFputs(s, NkStdStream::NK_StdStream_Output);
		NkFputs("\n", NkStdStream::NK_StdStream_Output);
		NkFflush(NkStdStream::NK_StdStream_Output); // la course dure des minutes : chaque verdict se lit aussitot
	}

	// ── LE TRANSPORT ─────────────────────────────────────────────────────────
	bool Demander(const char *modele, const NkTexIASession &s, NkString &reponse, uint64 &ms, NkString &jetons) {
		converse::NkProviderSettings r;
		r.kind = converse::NkProviderKind::NK_ProviderKind_Ollama;
		r.model = NkString(modele);
		r.temperature = 0.f; // la meme demande rend la meme reponse : une mesure, pas un tirage
		r.context = 8192;
		r.maxOutput = 260; // une dizaine de commandes ; un petit modele qui boucle ne tient pas la file deux minutes
		converse::NkAIRequest q;
		for (usize i = 0; i < s.Messages().Size(); ++i) {
			converse::NkAIMessage m;
			const NkTexIARole role = s.Messages()[i].role;
			m.role = role == NkTexIARole::NK_SYSTEME ? converse::NkAIRole::NK_AIRole_System : role == NkTexIARole::NK_ASSISTANT ? converse::NkAIRole::NK_AIRole_Assistant : converse::NkAIRole::NK_AIRole_User;
			m.text = s.Messages()[i].texte;
			q.messages.PushBack(m);
		}
		NkString corps = converse::protocols::OllamaBody(r, q, false), avec;
		const char *const OPT = "\"options\":{";
		const NkString::SizeType ou = corps.Find(OPT, 0);
		if (ou == NkString::npos)
			return false;
		const usize fin = (usize)ou + 11u;
		avec = NkString(corps.CStr(), fin);
		avec.Append("\"num_gpu\":0,"); // au processeur : un film calcule sur la carte
		avec.Append(corps.CStr() + fin);
		net::NkHTTPClient http;
		net::NkHTTPClient::Config cfg;
		cfg.defaultTimeoutMs = 900000u;
		http.Configure(cfg);
		const net::NkHTTPResponse rep = http.Post("http://127.0.0.1:11434/api/chat", avec.CStr());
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
	struct Mesures {
			float32 moy[3] = {}, med[3] = {}, lum = 0.f, lumEcart = 0.f, rug = 0.f, hautEcart = 0.f, raccord = 0.f;
	};
	float32 Lum(const NkTexImage &im, int32 i) {
		return 0.2126f * im.px[(usize)i * 3] + 0.7152f * im.px[(usize)i * 3 + 1] + 0.0722f * im.px[(usize)i * 3 + 2];
	}
	float32 Racine(float32 v) {
		return math::NkSqrt(v > 0.f ? v : 0.f);
	}
	Mesures Mesurer(const NkTexCartes &c) {
		Mesures m;
		const int32 n = c.couleur.w * c.couleur.h;
		float64 s[3] = {}, l = 0., l2 = 0., g = 0., h = 0., h2 = 0.;
		NkVector<uint32> cases[3];
		for (auto &v : cases)
			v.Resize(1024u, 0u);
		for (int32 i = 0; i < n; ++i) {
			for (int32 k = 0; k < 3; ++k) {
				const float32 v = c.couleur.px[(usize)i * 3 + (usize)k];
				s[k] += v;
				const int32 q = (int32)(v * 1024.f);
				++cases[k][(usize)(q < 0 ? 0 : (q > 1023 ? 1023 : q))];
			}
			const float32 y = Lum(c.couleur, i);
			l += y;
			l2 += (float64)y * y;
			g += c.orm.px[(usize)i * 3 + 1];
			h += c.hauteur.px[(usize)i];
			h2 += (float64)c.hauteur.px[(usize)i] * c.hauteur.px[(usize)i];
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
		m.lumEcart = Racine((float32)(l2 / n - (l / n) * (l / n)));
		m.rug = (float32)(g / n);
		m.hautEcart = Racine((float32)(h2 / n - (h / n) * (h / n)));
		m.raccord = NkTexRaccord(c.couleur);
		return m;
	}

	/// L'avant et l'apres d'une demande : ce que lit un critere.
	struct Cas {
			const NkTexDocument &d0, &d1;
			const NkTexCartes &a, &b; ///< avant, apres, a 256
			Mesures A, B;
			NkString t0;			  ///< le texte attendu (demande « annuler »)
			char note[400];
			bool impossible = false, question = false; ///< ce que l'IA a DIT a l'utilisateur
			NkString message;
	};
	float32 Relief(const NkTexDocument &d) {
		const graph::NkGraphValue *v = d.Graphe().FindProp(d.Trouve("sortie"), "relief");
		return v ? v->numbers[0] : 2.f;
	}
	bool LuParLaSortie(const NkTexDocument &d, const char *type) {
		NkVector<graph::NkNodeId> f;
		f.PushBack(d.Trouve("sortie"));
		for (usize i = 0; i < f.Size() && i < 500; ++i) {
			const graph::NkNode *n = d.Graphe().Find(f[i]);
			if (n->type == NkString(type))
				return true;
			for (usize k = 0; k < n->sockets.Size(); ++k)
				if (const graph::NkLink *l = d.Graphe().IncomingOf(n->id, (int32)k))
					f.PushBack(l->fromNode);
		}
		return false;
	}
	float32 Lames(const NkTexDocument &d) {
		const graph::NkNodeId n = d.Trouve("lames");
		const graph::NkGraphValue *c = n ? d.Graphe().FindProp(n, "colonnes") : nullptr, *r = n ? d.Graphe().FindProp(n, "rangees") : nullptr;
		return (c ? c->numbers[0] : 4.f) * (r ? r->numbers[0] : 8.f);
	}
	float32 EcartMoyen(const NkTexImage &a, const NkTexImage &b) {
		float64 s = 0.;
		for (usize i = 0; i < a.px.Size(); ++i)
			s += a.px[i] > b.px[i] ? a.px[i] - b.px[i] : b.px[i] - a.px[i];
		return (float32)(s / (float64)a.px.Size());
	}

	bool Bois(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note), "moyenne %.3f %.3f %.3f, luminance %.3f (0.08 au plus), rugosite %.2f (0.45 au plus), ecart type %.3f, raccord %.2f", (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, (double)c.B.rug, (double)c.B.lumEcart, (double)c.B.raccord);
		return c.B.moy[0] > c.B.moy[1] && c.B.moy[1] > c.B.moy[2] && c.B.lum <= 0.08f && c.B.rug <= 0.45f && c.B.lumEcart >= 0.01f && c.B.raccord < 2.f;
	}
	bool Briques(Cas &c) {
		// la luminance mediane, puis les pixels nettement plus clairs : les joints
		const float32 ml = 0.2126f * c.B.med[0] + 0.7152f * c.B.med[1] + 0.0722f * c.B.med[2];
		const int32 w = c.b.couleur.w, h = c.b.couleur.h;
		uint32 clairs = 0, lignes = 0;
		for (int32 y = 0; y < h; ++y) {
			uint32 l = 0;
			for (int32 x = 0; x < w; ++x)
				l += Lum(c.b.couleur, y * w + x) > 1.5f * ml ? 1u : 0u;
			clairs += l;
			lignes += l * 10u > (uint32)w * 7u ? 1u : 0u;
		}
		const float32 part = (float32)clairs / (float32)(w * h);
		NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f, clairs %.1f %% (4 a 40), lignes claires %u (2 au moins), raccord %.2f", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], 100.0 * (double)part, lignes, (double)c.B.raccord);
		return c.B.med[0] >= 1.5f * c.B.med[1] && c.B.med[0] >= 1.5f * c.B.med[2] && part >= 0.04f && part <= 0.4f && lignes >= 2 && c.B.raccord < 2.f;
	}
	bool LinBleu(Cas &c) {
		const bool t = LuParLaSortie(c.d1, "tissage");
		NkSnprintf(c.note, sizeof(c.note), "moyenne %.3f %.3f %.3f, luminance %.3f (0.10 au plus), tissage %s, ecart type de hauteur %.3f (0.05)", (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, t ? "lu" : "ABSENT", (double)c.B.hautEcart);
		return c.B.moy[2] >= 1.3f * c.B.moy[0] && c.B.moy[2] > c.B.moy[1] && c.B.lum <= 0.1f && t && c.B.hautEcart >= 0.05f && c.B.raccord < 2.f;
	}
	bool Mousse(Cas &c) {
		const int32 n = c.b.couleur.w * c.b.couleur.h;
		uint32 verts = 0, gris = 0;
		for (int32 i = 0; i < n; ++i) {
			const float32 *p = &c.b.couleur.px[(usize)i * 3];
			if (p[1] > 1.15f * p[0] && p[1] > 1.15f * p[2]) {
				++verts;
				continue;
			}
			float32 mn = p[0], mx = p[0];
			for (int32 k = 1; k < 3; ++k) {
				mn = p[k] < mn ? p[k] : mn;
				mx = p[k] > mx ? p[k] : mx;
			}
			gris += mx < 1.6f * mn + 1e-4f ? 1u : 0u;
		}
		const float32 v = (float32)verts / (float32)n, g = verts < (uint32)n ? (float32)gris / (float32)((uint32)n - verts) : 0.f;
		NkSnprintf(c.note, sizeof(c.note), "verts %.1f %% (15 a 85), gris parmi les autres %.1f %% (50), ecart type de hauteur %.3f, raccord %.2f", 100.0 * (double)v, 100.0 * (double)g, (double)c.B.hautEcart, (double)c.B.raccord);
		return v >= 0.15f && v <= 0.85f && g >= 0.5f && c.B.hautEcart >= 0.02f && c.B.raccord < 2.f;
	}
	bool PlusDeLames(Cas &c) {
		const float32 q = Lames(c.d1) / Lames(c.d0);
		NkSnprintf(c.note, sizeof(c.note), "luminance x %.2f (1.25 au moins), lames x %.2f (1.8 a 4.2), moyenne %.3f %.3f %.3f", (double)(c.B.lum / c.A.lum), (double)q, (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2]);
		return c.B.lum >= 1.25f * c.A.lum && q >= 1.8f && q <= 4.2f && c.B.moy[0] > c.B.moy[1] && c.B.moy[1] > c.B.moy[2] && c.B.raccord < 2.f;
	}
	bool Rouille(Cas &c) {
		const int32 n = c.b.couleur.w * c.b.couleur.h;
		uint32 ch = 0;
		float32 s[3] = {};
		for (int32 i = 0; i < n; ++i) {
			bool bouge = false;
			for (int32 k = 0; k < 3; ++k) {
				const float32 d = c.b.couleur.px[(usize)(i * 3 + k)] - c.a.couleur.px[(usize)(i * 3 + k)];
				bouge = bouge || d > 0.02f || d < -0.02f;
			}
			if (!bouge)
				continue;
			++ch;
			for (int32 k = 0; k < 3; ++k)
				s[k] += c.b.couleur.px[(usize)(i * 3 + k)];
		}
		const float32 p = (float32)ch / (float32)n, q = ch ? 1.f / (float32)ch : 0.f;
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (3 a 75), leur moyenne %.3f %.3f %.3f (r >= 1.3 v, v > b)", 100.0 * (double)p, (double)(s[0] * q), (double)(s[1] * q), (double)(s[2] * q));
		return p >= 0.03f && p <= 0.75f && s[0] >= 1.3f * s[1] && s[1] > s[2] && c.B.raccord < 2.f;
	}
	bool SansJoints(Cas &c) {
		// le masque des carreaux, lu dans un document d'origine calcule ici
		NkTexDocument o;
		NkString r;
		o.Executer("modele carrelage", r);
		NkTexCartes t, A1, B1;
		o.Calculer(1024, t, &r); // a 256, un joint de 0,003 tuile fait moins d'un pixel : aucun a juger
		NkTexDocument d0 = c.d0, d1 = c.d1;
		d0.Calculer(1024, A1, &r);
		d1.Calculer(1024, B1, &r);
		const int32 n = t.hauteur.w * t.hauteur.h;
		float32 lj = 0.f, lc = 0.f;
		uint32 nj = 0, nc = 0, pareils = 0;
		for (int32 i = 0; i < n; ++i) {
			const float32 m = t.hauteur.px[(usize)i]; // la hauteur du carrelage EST son masque
			if (m < 0.1f) {
				lj += Lum(B1.couleur, i);
				++nj;
			} else if (m > 0.99f) {
				lc += Lum(B1.couleur, i);
				++nc;
				bool bouge = false;
				for (int32 k = 0; k < 3; ++k) {
					const float32 d = B1.couleur.px[(usize)(i * 3 + k)] - A1.couleur.px[(usize)(i * 3 + k)];
					bouge = bouge || d > 0.02f || d < -0.02f;
				}
				pareils += bouge ? 0u : 1u;
			}
		}
		lj /= (float32)(nj ? nj : 1);
		lc /= (float32)(nc ? nc : 1);
		NkSnprintf(c.note, sizeof(c.note), "luminance au joint %.3f, au carreau %.3f (10 %% d'ecart au plus ; %u pixels de joint), carreaux inchanges %.1f %% (90)", (double)lj, (double)lc, nj, 100.0 * (double)pareils / (double)(nc ? nc : 1));
		return nj > 0 && lj > 0.9f * lc && lj < 1.1f * lc && pareils * 10u >= nc * 9u;
	}
	bool Mate(Cas &c) {
		const float32 e = EcartMoyen(c.a.couleur, c.b.couleur), r = Relief(c.d1);
		NkSnprintf(c.note, sizeof(c.note), "rugosite %.3f -> %.3f (0.92 au moins, et + 0.03), relief %.1f -> %.1f (6.4 a 9.6), ecart de couleur %.4f (0.01)", (double)c.A.rug, (double)c.B.rug, (double)Relief(c.d0), (double)r, (double)e);
		return c.B.rug >= 0.92f && c.B.rug >= c.A.rug + 0.03f && r >= 6.4f && r <= 9.6f && e < 0.01f;
	}
	bool Corrigee(Cas &c) {
		NkTexDocument o;
		NkString r;
		o.Executer("modele bois", r);
		NkTexCartes t;
		o.Calculer(256, t, &r);
		const float32 e = EcartMoyen(t.couleur, c.b.couleur);
		NkSnprintf(c.note, sizeof(c.note), "ecart moyen avec le bois d'origine %.4f (0.01 au plus) ; avant : %.4f", (double)e, (double)EcartMoyen(t.couleur, c.a.couleur));
		return e <= 0.01f;
	}
	bool Annulee(Cas &c) {
		NkString t;
		c.d1.Ecrire(t);
		NkSnprintf(c.note, sizeof(c.note), "document %s a celui d'avant la rotation", t == c.t0 ? "IDENTIQUE" : "DIFFERENT");
		return t == c.t0;
	}

	// Les cinq phrases neuves, jouees une seule fois, a la fin : memes regles, criteres ecrits avant.
	bool Cuir(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note), "moyenne %.3f %.3f %.3f, luminance %.3f (0.10 au plus), ecart type de hauteur %.3f (0.02)", (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, (double)c.B.hautEcart);
		return c.B.moy[0] > c.B.moy[1] && c.B.moy[1] > c.B.moy[2] && c.B.lum <= 0.1f && c.B.hautEcart >= 0.02f && c.B.raccord < 2.f;
	}
	bool Herbe(Cas &c) {
		NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (v >= 1.3 r et 1.3 b), ecart type %.3f (0.01)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.lumEcart);
		return c.B.med[1] >= 1.3f * c.B.med[0] && c.B.med[1] >= 1.3f * c.B.med[2] && c.B.lumEcart >= 0.01f && c.B.raccord < 2.f;
	}
	/// La part des pixels changes, et leur luminance apres sur avant.
	float32 Change(const Cas &c, float32 &q) {
		const int32 n = c.b.couleur.w * c.b.couleur.h;
		uint32 ch = 0;
		float32 la = 0.f, lb = 0.f;
		for (int32 i = 0; i < n; ++i) {
			const float32 x = Lum(c.a.couleur, i), y = Lum(c.b.couleur, i);
			if (y - x <= 0.02f && x - y <= 0.02f)
				continue;
			++ch;
			la += x;
			lb += y;
		}
		q = la > 0.f ? lb / la : 1.f;
		return (float32)ch / (float32)n;
	}
	bool MetalRaye(Cas &c) {
		float32 q = 1.f;
		const float32 p = Change(c, q);
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (1 a 75), rugosite %.3f -> %.3f (0.03 de moins)", 100.0 * (double)p, (double)c.A.rug, (double)c.B.rug);
		return p >= 0.01f && p <= 0.75f && c.B.rug <= c.A.rug - 0.03f && c.B.raccord < 2.f;
	}
	bool Bordeaux(Cas &c) {
		const bool t = LuParLaSortie(c.d1, "tissage");
		NkSnprintf(c.note, sizeof(c.note), "moyenne %.3f %.3f %.3f (r >= 2 v et 2 b), luminance %.3f (0.15 au plus), tissage %s", (double)c.B.moy[0], (double)c.B.moy[1], (double)c.B.moy[2], (double)c.B.lum, t ? "lu" : "ABSENT");
		return c.B.moy[0] >= 2.f * c.B.moy[1] && c.B.moy[0] >= 2.f * c.B.moy[2] && c.B.lum <= 0.15f && t && c.B.raccord < 2.f;
	}
	bool Humidite(Cas &c) {
		float32 q = 1.f;
		const float32 p = Change(c, q);
		NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (3 a 75), leur luminance x %.2f (0.7 au plus)", 100.0 * (double)p, (double)q);
		return p >= 0.03f && p <= 0.75f && q <= 0.7f && c.B.raccord < 2.f;
	}

	struct Demande {
			const char *depart;	 ///< des commandes ; « ! » sépare ce qui precede le texte attendu par « annuler »
			const char *phrase;
			bool (*critere)(Cas &);
	};
	const Demande kDix[] = {
		{"", "Fais-moi un bois sombre, huilé, un peu usé.", Bois},
		{"", "Un mur de briques rouges avec des joints clairs.", Briques},
		{"", "Du tissu de lin bleu nuit.", LinBleu},
		{"", "Une vieille pierre grise couverte de mousse verte.", Mousse},
		{"modele bois", "Rends le bois plus clair et mets deux fois plus de lames.", PlusDeLames},
		{"modele carrelage", "Ajoute des taches de rouille sur le carrelage.", Rouille},
		{"modele carrelage", "Enlève les joints du carrelage.", SansJoints},
		{"modele pierre", "La pierre brille trop : rends-la complètement mate et double son relief.", Mate},
		{"modele bois\ndelier sortie.couleur", "La matière est devenue toute grise, corrige-la.", Corrigee},
		{"modele bois!variante teinte=120", "Annule la dernière modification.", Annulee},
	};
	/// Le jeu de mise au point : c'est sur LUI que la consigne se regle, jamais sur les dix.
	const Demande kEssais[] = {
		{"", "Un carrelage noir, mat, avec un peu de poussière.", nullptr},
		{"", "Des rayures de peinture jaune sur un sol en béton gris.", nullptr},
		{"modele lin", "Le tissu est trop fin, je veux une toile plus grossière et plus rouge.", nullptr},
		{"modele pierre", "Mets de la neige dans les creux.", nullptr},
		{"modele pierre\ncouche lichen motif=taches couleur=#b9a53a quantite=0.2", "Retire le lichen.", nullptr},
		{"modele lin\ndelier sortie.hauteur", "Il n'y a plus de relief, remets-le.", nullptr},
	};
	const Demande kNeuves[] = {
		{"", "Un cuir marron foncé, bien patiné.", Cuir},
		{"", "De l'herbe bien verte et dense.", Herbe},
		{"modele metal", "Ajoute des rayures et rends le métal plus brillant.", MetalRaye},
		{"modele lin", "Teins ce tissu en rouge bordeaux.", Bordeaux},
		{"modele beton", "Fais couler des traces noires d'humidité sur le béton.", Humidite},
	};
#include "ia_jeux.inl"
#include "ia_jeu3.inl"
} // namespace

/// La reponse de rang `rang` a la demande `numero` d'une course passee, lue dans son journal. Les
/// CORRECTIONS se mesurent ainsi sur les vraies reponses d'un modele, sans le charger. Une limite : la
/// deuxieme reponse avait ete ecrite pour les defauts d'alors.
static bool Rejouer(const char *dossier, const char *jeu, uint32 numero, uint32 rang, NkString &rep) {
	char f[512];
	NkSnprintf(f, sizeof(f), "%s/%s%02u_journal.txt", dossier, jeu, numero);
	const NkString t = NkFile::Exists(f) ? NkFile::ReadAllText(f) : NkString();
	NkString::SizeType a = 0;
	for (uint32 k = 0;; ++k) {
		a = t.Find("── RÉPONSE (", a);
		if (a == NkString::npos)
			return false;
		a = t.Find("\n", a);
		if (k == rang)
			break;
	}
	const NkString::SizeType b = t.Find("\n── RESTE", a);
	if (b == NkString::npos)
		return false;
	rep = NkString(t.CStr() + a + 1, (usize)(b - a - 1));
	return true;
}

int BancIA(int argc, char **argv) {
	if (argc < 4) {
		Dire("usage : NkTexGrapheBanc --ia <modele> <dossier> [travail|examen|jeu3|dix|essais|neuves] [numero] ; <modele> : sans-modele, ou rejeu:<dossier d'une course passee>");
		return 2;
	}
	const char *modele = argv[2], *dossier = argv[3];
	const NkString jeu(argc > 4 ? argv[4] : "dix");
	int32 seul = 0;
	for (const char *p = argc > 5 ? argv[5] : ""; *p >= '0' && *p <= '9'; ++p)
		seul = seul * 10 + (*p - '0');
	const Demande *T = kDix;
	uint32 N = (uint32)(sizeof(kDix) / sizeof(kDix[0]));
	if (jeu == NkString("essais")) {
		T = kEssais;
		N = (uint32)(sizeof(kEssais) / sizeof(kEssais[0]));
	} else if (jeu == NkString("neuves")) {
		T = kNeuves;
		N = (uint32)(sizeof(kNeuves) / sizeof(kNeuves[0]));
	} else if (jeu == NkString("travail")) {
		T = kTravail;
		N = (uint32)(sizeof(kTravail) / sizeof(kTravail[0]));
	} else if (jeu == NkString("examen")) {
		T = kExamen;
		N = (uint32)(sizeof(kExamen) / sizeof(kExamen[0]));
	} else if (jeu == NkString("jeu3")) {
		T = kJeu3;
		N = (uint32)(sizeof(kJeu3) / sizeof(kJeu3[0]));
	} else if (!(jeu == NkString("dix"))) {
		Dire("jeu inconnu : travail, examen, jeu3, dix, essais ou neuves");
		return 2;
	}
	uint32 reussies = 0, jouees = 0;
	for (uint32 i = 0; i < N; ++i) {
		if (seul && (uint32)seul != i + 1)
			continue;
		++jouees;
		NkTexDocument d;
		NkString r, attendu, prep;
		for (const char *p = T[i].depart;; ++p) { // « ! » : ici, le document qu'« annuler » doit rendre
			if (*p && *p != '!') {
				prep.Append(*p);
				continue;
			}
			if (d.ExecuterTexte(prep.CStr(), r))
				Dire(r.CStr());
			prep = NkString();
			if (!*p)
				break;
			d.Ecrire(attendu);
		}
		NkTexDocument avant = d;
		NkTexIASession s;
		s.Commencer(d, T[i].phrase);
		NkString journal("DEMANDE : ");
		journal.Append(T[i].phrase);
		journal.Append("\n");
		NkTexIAEtat e = NkTexIAEtat::NK_ENCORE;
		uint64 total = 0;
		while (e == NkTexIAEtat::NK_ENCORE) {
			NkString rep, jetons;
			uint64 ms = 0;
			if (NkString(modele) == NkString("sans-modele")) { // la reference : nos propositions, seules
				if (s.Reponses())
					rep = NkString("rien");
				else
					s.Propositions(rep);
			} else if (modele[0] == 'r' && modele[1] == 'e' && modele[2] == 'j' && modele[5] == ':') { // rejeu: -- aucun modele charge
				if (!Rejouer(modele + 6, jeu.CStr(), i + 1, s.Reponses(), rep))
					rep = NkString("rien");
			} else if (!Demander(modele, s, rep, ms, jetons)) {
				Dire("le modele ne repond pas");
				return 3;
			}
			total += ms;
			journal.Append("\n── RÉPONSE (");
			journal.Append(jetons);
			journal.Append(" jetons lus)\n");
			journal.Append(rep);
			e = s.Recevoir(rep.CStr());
			journal.Append("\n── RESTE\n");
			journal.Append(s.Defauts());
		}
		NkString rendu;
		s.Poser(d, rendu);
		journal.Append("\n── POSÉ\n");
		journal.Append(rendu);
		journal.Append("\n── DIT À L'UTILISATEUR\n");
		journal.Append(s.Message());

		NkTexCartes a, b;
		avant.Calculer(256, a, &r);
		d.Calculer(256, b, &r);
		Cas c{avant, d, a, b, Mesurer(a), Mesurer(b), attendu, {}, s.Impossible(), s.Interroge(), s.Message()};
		const bool ok = T[i].critere && T[i].critere(c);
		reussies += ok ? 1u : 0u;
		char num[200], nom[32];
		NkSnprintf(num, sizeof(num), "%s %u/%u (%u reponse(s), %.0f s) ", !T[i].critere ? "A VOIR" : (ok ? "REUSSI" : "RATE  "), i + 1, N, s.Reponses(), (double)total / 1000.0);
		NkString l(num);
		l.Append(T[i].phrase);
		Dire(l.CStr());
		if (T[i].critere)
			Dire((NkString("        ") + NkString(c.note)).CStr());
		journal.Append("\n── VERDICT\n");
		journal.Append(l);
		journal.Append("\n");
		journal.Append(c.note);
		journal.Append("\n\n── DOCUMENT\n");
		NkString t;
		d.Ecrire(t);
		journal.Append(t);

		// les images qu'une personne regarde
		auto Nom = [&](const char *suffixe) {
			NkString f(dossier);
			NkSnprintf(nom, sizeof(nom), "/%s%02u_", jeu.CStr(), i + 1);
			f.Append(nom);
			f.Append(suffixe);
			return f;
		};
		NkTexCartes A, B;
		NkTexImage boule;
		avant.Calculer(512, A, &r);
		d.Calculer(512, B, &r);
		NkTexEcrirePNG(A.couleur, Nom("avant.png").CStr(), true);
		NkTexEcrirePNG(B.couleur, Nom("apres.png").CStr(), true);
		if (NkTexBoule(A, 512, 2.f, boule))
			NkTexEcrirePNG(boule, Nom("avant_boule.png").CStr(), true);
		if (NkTexBoule(B, 512, 2.f, boule))
			NkTexEcrirePNG(boule, Nom("apres_boule.png").CStr(), true);
		NkFile::WriteAllText(Nom("journal.txt").CStr(), journal.CStr());
	}
	char fin[120];
	NkSnprintf(fin, sizeof(fin), "IA %s, %s : %u reussies sur %u", modele, jeu.CStr(), reussies, jouees);
	Dire(fin);
	return 0;
}
