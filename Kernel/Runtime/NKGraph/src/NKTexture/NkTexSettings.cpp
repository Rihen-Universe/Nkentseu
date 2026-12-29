// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexSettings.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les reglages vus par quelqu'un (voir NkTexSettings.h) : des donnees et leur lecture.

#include "NKTexture/NkTexSettings.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeId;

		namespace {
			bool sDeaf = false;

			bool In(const char *name, const char *const *list, usize n) {
				for (usize i = 0; i < n; ++i)
					if (NkString(name) == NkString(list[i]))
						return true;
				return false;
			}

			template <usize N> bool In(const char *name, const char *const (&list)[N]) {
				return In(name, list, N);
			}

			bool EndsBy(const char *s, const char *end) {
				const NkString a(s), b(end);
				return a.Size() >= b.Size() && NkString(s + (a.Size() - b.Size())) == b;
			}

			/// Les morceaux « a; b; c » de la propriete `key` d'un noeud, sans blancs autour.
			void Pieces(const graph::NkNodeGraph &g, NkNodeId n, const char *key, NkVector<NkString> &out) {
				out.Clear();
				const NkGraphValue *v = g.FindProp(n, key);
				if (!v)
					return;
				NkString one;
				for (const char *c = v->text.CStr();; ++c) {
					if (*c && *c != ';') {
						if (*c != ' ' || !one.Empty())
							one.Append(*c);
						continue;
					}
					if (!one.Empty())
						out.PushBack(one);
					one = NkString();
					if (!*c)
						break;
				}
			}

			/// Le premier mot de `s` ; `rest` : ce qui suit.
			NkString Head(const NkString &s, NkString &rest) {
				NkString t;
				const char *c = s.CStr();
				for (; *c && *c != ' '; ++c)
					t.Append(*c);
				rest = NkString(*c ? c + 1 : c);
				return t;
			}
		} // namespace

		void NkTexMutationSockets(bool active) {
			sDeaf = active;
		}

		bool NkTexDeafSockets() {
			return sDeaf;
		}

		bool NkTexIsNumber(const NkTexSetting &r) {
			return !r.layer && (r.category == NkTexCategory::NK_TexCategory_Real ||
								r.category == NkTexCategory::NK_TexCategory_Integer);
		}

		NkTexFamily NkTexFamilyOf(const NkTexSetting &r) {
			static const char *const kRandom[] = {"graine", "desordre", "irregulier", "presence",
												  "hasard", "usure",	"inegal",	  "dechire"};
			static const char *const kColor[] = {"saturation", "lumiere", "lissage",  "opacite",
												 "mode",	   "teinte",  "contraste"};
			if (r.category == NkTexCategory::NK_TexCategory_Color || r.category == NkTexCategory::NK_TexCategory_Ramp ||
				In(r.name, kColor))
				return NkTexFamily::NK_TexFamily_Color;
			return In(r.name, kRandom) || EndsBy(r.name, "_alea") ? NkTexFamily::NK_TexFamily_Random
																  : NkTexFamily::NK_TexFamily_Shape;
		}

		const char *NkTexFamilyName(NkTexFamily f) {
			return f == NkTexFamily::NK_TexFamily_Random  ? "Hasard"
				   : f == NkTexFamily::NK_TexFamily_Color ? "Couleur"
														  : "Forme";
		}

		const char *NkTexUnit(const NkTexSetting &r) {
			static const char *const kDegrees[] = {"rotation", "angle",		"rotation_alea", "teinte",
												   "tourner",  "direction", "eventail"};
			static const char *const kTile[] = {"joint",	 "adouci",	"rayon",	 "force",	"decaler_x",
												"decaler_y", "largeur", "epaisseur", "distance"};
			if (!NkTexIsNumber(r))
				return "";
			if (In(r.name, kDegrees))
				return "°";
			if (NkString(r.name) == NkString("relief"))
				return "mm";
			return In(r.name, kTile) ? "tuile" : "";
		}

		NkString NkTexDisplay(const char *key) {
			static const struct {
					const char *key, *vu;
			} kSeen[] = {{"a", "image 1"},
						 {"b", "image 2"},
						 {"cotes", "côtés"},
						 {"decalage", "décalage"},
						 {"decalage_alea", "décalage au hasard"},
						 {"decaler_x", "décaler en x"},
						 {"decaler_y", "décaler en y"},
						 {"deformation", "déformation"},
						 {"densite", "densité"},
						 {"desordre", "désordre"},
						 {"echelle_x", "échelle x"},
						 {"echelle_y", "échelle y"},
						 {"entree", "entrée"},
						 {"identite", "identité"},
						 {"irregulier", "irrégulier"},
						 {"lumiere", "lumière"},
						 {"metal", "métal"},
						 {"opacite", "opacité"},
						 {"operation", "opération"},
						 {"presence", "présence"},
						 {"r", "rouge"},
						 {"v", "vert"},
						 {"rangees", "rangées"},
						 {"repeter", "répéter"},
						 {"repeter_x", "répéter en x"},
						 {"repeter_y", "répéter en y"},
						 {"rotation_alea", "rotation au hasard"},
						 {"rugosite", "rugosité"},
						 {"taille_alea", "taille au hasard"},
						 {"carre", "carré"},
						 {"creneau", "créneau"},
						 {"aretes", "arêtes"},
						 {"cretes", "crêtes"},
						 {"nettete", "netteté"},
						 {"eventail", "éventail"},
						 {"hauteur_alea", "hauteur au hasard"},
						 {"noeuds", "nœuds"},
						 {"regulier", "régulier"},
						 {"inegal", "inégal"},
						 {"lisere", "liseré"},
						 {"dome", "dôme"},
						 {"alterne", "alterné"},
						 {"tisse", "tissé"},
						 {"soude", "soudé"},
						 {"melange", "mélange"},
						 {"petales", "pétales"},
						 {"martele", "martelé"},
						 {"densite", "densité"},
						 {"dechire", "déchiré"},
						 {"croix", "croix"},
						 {"epaisseur", "épaisseur"},
						 {"position", "position"},
						 {"croisement", "croisement"},
						 {"difference", "différence"},
						 {"ecran", "écran"},
						 {"etoile", "étoile"},
						 {"lineaire", "linéaire"}};

			for (const auto &q : kSeen)
				if (NkString(key) == NkString(q.key))
					return NkString(q.vu);
			NkString r;
			for (const char *c = key; *c; ++c)
				r.Append(*c == '_' ? ' ' : *c);
			return r;
		}

		uint32 NkTexMainOnes(const NkTexKind &n, uint32 out[3]) {
			uint32 c = 0;
			for (uint32 k = 0; k < n.nSettings && c < 3u; ++k)
				if (!n.settings[k].layer && n.settings[k].category != NkTexCategory::NK_TexCategory_Text)
					out[c++] = k;
			return c;
		}

		uint32 NkTexSeenSettings(const NkTexKind &n) {
			uint32 c = 0;
			for (uint32 k = 0; k < n.nSettings; ++k)
				c += n.settings[k].layer ? 0u : 1u;
			return c;
		}

		float32 NkTexStepSize(const NkTexSetting &r) {
			const float32 l = r.maximum - r.minimum;
			if (r.category == NkTexCategory::NK_TexCategory_Integer)
				return 1.f;
			return l <= 0.3f ? 0.001f : l <= 4.f ? 0.01f : l <= 70.f ? 0.1f : 1.f;
		}

		float32 NkTexClamp(const NkTexSetting &r, float32 v, float32 step) {
			if (step > 0.f)
				v = math::NkFloor(v / step + 0.5f) * step;
			return v < r.minimum ? r.minimum : v > r.maximum ? r.maximum : v;
		}

		static float32 sImageNode = NK_TEX_NODE_IMAGES[0];

		float32 NkTexImageNode() {
			return sImageNode;
		}

		void NkTexPlaceImageNode(float32 side) {
			sImageNode = side;
		}

		float32 NkTexBlockHeight(const NkTexKind &n, bool shown, bool all) {
			uint32 k[3];
			const uint32 c = NkTexMainOnes(n, k);
			uint32 seen = 0; // un texte s'ecrit dans le panneau, pas sur le noeud
			for (uint32 i = 0; i < n.nSettings; ++i)
				seen += !n.settings[i].layer && n.settings[i].category != NkTexCategory::NK_TexCategory_Text ? 1u : 0u;
			if (!shown || !c)
				return sImageNode;
			return sImageNode + NK_TEX_NODE_SETTING * (float32)(all ? seen : c) + (seen > c ? NK_TEX_NODE_REST : 0.f) +
				   2.f;
		}

		float32 NkTexNodeHeight(const NkTexKind &n) {
			return NK_TEX_NODE_HEADER + 8.f + NK_TEX_NODE_ROW * (float32)(n.nInputs + n.nOutputs) +
				   NkTexBlockHeight(n, true, false) + 12.f;
		}

		void NkTexReadSockets(const graph::NkNodeGraph &g, NkNodeId n, NkVector<NkTexSocketImage> &out) {
			out.Clear();
			NkVector<NkString> m;
			Pieces(g, n, NK_TP_SOCKETS, m);
			for (const NkString &s : m) {
				NkTexSocketImage p;
				NkString a, b;
				p.setting = Head(s, a);
				const NkString black = Head(a, b);
				if (NkTexReadNumber(black.CStr(), p.black) && NkTexReadNumber(b.CStr(), p.white))
					out.PushBack(p);
			}
		}

		NkString NkTexWriteSockets(const NkVector<NkTexSocketImage> &p) {
			NkString s;
			for (usize i = 0; i < p.Size(); ++i)
				s = s + NkString(i ? "; " : "") + p[i].setting + NkString(" ") + NkTexWriteNumber(p[i].black) +
					NkString(" ") + NkTexWriteNumber(p[i].white);
			return s;
		}

		void NkTexImageRange(const NkTexSetting &r, float32 v, float32 &black, float32 &white) {
			if (v > 0.f) { // de rien au double
				black = r.minimum > 0.f ? r.minimum : 0.f;
				white = 2.f * v > r.maximum ? r.maximum : 2.f * v;
			} else if (r.minimum <= 0.f && r.maximum >= 1.f && r.maximum <= 4.f) {
				black = 0.f;
				white = 1.f;
			} else {
				black = r.minimum;
				white = r.maximum;
			}
		}

		void NkTexReadExposed(const graph::NkNodeGraph &g, NkVector<NkTexExpose> &out) {
			out.Clear();
			NkVector<NkString> m;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const NkNode *n = g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				Pieces(g, n->id, NK_TP_EXPOSED, m);
				for (const NkString &s : m) {
					NkTexExpose e;
					e.node = n->id;
					e.setting = Head(s, e.name);
					out.PushBack(e);
				}
			}
		}

	} // namespace textures
} // namespace nkentseu
