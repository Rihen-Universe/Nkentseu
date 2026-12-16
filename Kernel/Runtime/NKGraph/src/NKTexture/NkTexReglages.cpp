// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexReglages.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les reglages vus par quelqu'un (voir NkTexReglages.h) : des donnees et leur lecture.

#include "NKTexture/NkTexReglages.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexDocument.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeId;

		namespace {
			bool sSourdes = false;

			bool Dans(const char *nom, const char *const *liste, usize n) {
				for (usize i = 0; i < n; ++i)
					if (NkString(nom) == NkString(liste[i]))
						return true;
				return false;
			}
			template <usize N> bool Dans(const char *nom, const char *const (&liste)[N]) {
				return Dans(nom, liste, N);
			}
			bool FinitPar(const char *s, const char *fin) {
				const NkString a(s), b(fin);
				return a.Size() >= b.Size() && NkString(s + (a.Size() - b.Size())) == b;
			}
			/// Les morceaux « a; b; c » de la propriete `cle` d'un noeud, sans blancs autour.
			void Morceaux(const graph::NkNodeGraph &g, NkNodeId n, const char *cle, NkVector<NkString> &out) {
				out.Clear();
				const NkGraphValue *v = g.FindProp(n, cle);
				if (!v)
					return;
				NkString un;
				for (const char *c = v->text.CStr();; ++c) {
					if (*c && *c != ';') {
						if (*c != ' ' || !un.Empty())
							un.Append(*c);
						continue;
					}
					if (!un.Empty())
						out.PushBack(un);
					un = NkString();
					if (!*c)
						break;
				}
			}
			/// Le premier mot de `s` ; `reste` : ce qui suit.
			NkString Tete(const NkString &s, NkString &reste) {
				NkString t;
				const char *c = s.CStr();
				for (; *c && *c != ' '; ++c)
					t.Append(*c);
				reste = NkString(*c ? c + 1 : c);
				return t;
			}
		} // namespace

		void NkTexMutationPrises(bool actif) {
			sSourdes = actif;
		}
		bool NkTexPrisesSourdes() {
			return sSourdes;
		}

		bool NkTexEstNombre(const NkTexReglage &r) {
			return !r.calque && (r.genre == NkTexGenre::NK_REEL || r.genre == NkTexGenre::NK_ENTIER);
		}

		NkTexFamille NkTexFamilleDe(const NkTexReglage &r) {
			static const char *const kHasard[] = {"graine", "desordre", "irregulier", "presence", "hasard", "usure", "inegal", "dechire"};
			static const char *const kCouleur[] = {"saturation", "lumiere", "lissage", "opacite", "mode", "teinte", "contraste"};
			if (r.genre == NkTexGenre::NK_COULEUR || r.genre == NkTexGenre::NK_RAMPE || Dans(r.nom, kCouleur))
				return NkTexFamille::NK_COULEUR;
			return Dans(r.nom, kHasard) || FinitPar(r.nom, "_alea") ? NkTexFamille::NK_HASARD : NkTexFamille::NK_FORME;
		}
		const char *NkTexFamilleNom(NkTexFamille f) {
			return f == NkTexFamille::NK_HASARD ? "Hasard" : f == NkTexFamille::NK_COULEUR ? "Couleur" : "Forme";
		}

		const char *NkTexUnite(const NkTexReglage &r) {
			static const char *const kDegres[] = {"rotation", "angle", "rotation_alea", "teinte", "tourner", "direction", "eventail"};
			static const char *const kTuile[] = {"joint", "adouci", "rayon", "force", "decaler_x", "decaler_y", "largeur", "epaisseur", "distance"};
			if (!NkTexEstNombre(r))
				return "";
			if (Dans(r.nom, kDegres))
				return "°";
			if (NkString(r.nom) == NkString("relief"))
				return "mm";
			return Dans(r.nom, kTuile) ? "tuile" : "";
		}

		NkString NkTexAffiche(const char *cle) {
			static const struct {
					const char *cle, *vu;
			} kVus[] = {{"a", "image 1"}, {"b", "image 2"}, {"cotes", "côtés"}, {"decalage", "décalage"},
						{"decalage_alea", "décalage au hasard"}, {"decaler_x", "décaler en x"}, {"decaler_y", "décaler en y"},
						{"deformation", "déformation"}, {"densite", "densité"}, {"desordre", "désordre"}, {"echelle_x", "échelle x"},
						{"echelle_y", "échelle y"}, {"entree", "entrée"}, {"identite", "identité"}, {"irregulier", "irrégulier"},
						{"lumiere", "lumière"}, {"metal", "métal"}, {"opacite", "opacité"}, {"operation", "opération"},
						{"presence", "présence"}, {"r", "rouge"}, {"v", "vert"}, {"rangees", "rangées"}, {"repeter", "répéter"},
						{"repeter_x", "répéter en x"}, {"repeter_y", "répéter en y"}, {"rotation_alea", "rotation au hasard"},
						{"rugosite", "rugosité"}, {"taille_alea", "taille au hasard"}, {"carre", "carré"}, {"creneau", "créneau"},
						{"aretes", "arêtes"}, {"cretes", "crêtes"}, {"nettete", "netteté"}, {"eventail", "éventail"}, {"hauteur_alea", "hauteur au hasard"}, {"noeuds", "nœuds"}, {"regulier", "régulier"},
					{"inegal", "inégal"}, {"lisere", "liseré"}, {"dome", "dôme"}, {"alterne", "alterné"}, {"tisse", "tissé"}, {"soude", "soudé"}, {"melange", "mélange"}, {"petales", "pétales"},
					{"martele", "martelé"}, {"densite", "densité"}, {"dechire", "déchiré"}, {"croix", "croix"}, {"epaisseur", "épaisseur"}, {"position", "position"}, {"croisement", "croisement"}, {"difference", "différence"}, {"ecran", "écran"}, {"etoile", "étoile"}, {"lineaire", "linéaire"}};
			for (const auto &q : kVus)
				if (NkString(cle) == NkString(q.cle))
					return NkString(q.vu);
			NkString r;
			for (const char *c = cle; *c; ++c)
				r.Append(*c == '_' ? ' ' : *c);
			return r;
		}

		uint32 NkTexPrincipaux(const NkTexNature &n, uint32 out[3]) {
			uint32 c = 0;
			for (uint32 k = 0; k < n.nReglages && c < 3u; ++k)
				if (!n.reglages[k].calque && n.reglages[k].genre != NkTexGenre::NK_TEXTE)
					out[c++] = k;
			return c;
		}
		uint32 NkTexReglagesVus(const NkTexNature &n) {
			uint32 c = 0;
			for (uint32 k = 0; k < n.nReglages; ++k)
				c += n.reglages[k].calque ? 0u : 1u;
			return c;
		}

		float32 NkTexPas(const NkTexReglage &r) {
			const float32 l = r.maxi - r.mini;
			if (r.genre == NkTexGenre::NK_ENTIER)
				return 1.f;
			return l <= 0.3f ? 0.001f : l <= 4.f ? 0.01f : l <= 70.f ? 0.1f : 1.f;
		}
		float32 NkTexBorner(const NkTexReglage &r, float32 v, float32 pas) {
			if (pas > 0.f)
				v = math::NkFloor(v / pas + 0.5f) * pas;
			return v < r.mini ? r.mini : v > r.maxi ? r.maxi : v;
		}

		static float32 sImageNoeud = NK_TEX_NOEUD_IMAGES[0];
		float32 NkTexImageNoeud() {
			return sImageNoeud;
		}
		void NkTexPoserImageNoeud(float32 cote) {
			sImageNoeud = cote;
		}
		float32 NkTexHauteurBloc(const NkTexNature &n, bool montres, bool tous) {
			uint32 k[3];
			const uint32 c = NkTexPrincipaux(n, k);
			uint32 vus = 0; // un texte s'ecrit dans le panneau, pas sur le noeud
			for (uint32 i = 0; i < n.nReglages; ++i)
				vus += !n.reglages[i].calque && n.reglages[i].genre != NkTexGenre::NK_TEXTE ? 1u : 0u;
			if (!montres || !c)
				return sImageNoeud;
			return sImageNoeud + NK_TEX_NOEUD_REGLAGE * (float32)(tous ? vus : c) + (vus > c ? NK_TEX_NOEUD_SUITE : 0.f) + 2.f;
		}
		float32 NkTexHauteurNoeud(const NkTexNature &n) {
			return NK_TEX_NOEUD_ENTETE + 8.f + NK_TEX_NOEUD_RANGEE * (float32)(n.nEntrees + n.nSorties) + NkTexHauteurBloc(n, true, false) + 12.f;
		}

		void NkTexLirePrises(const graph::NkNodeGraph &g, NkNodeId n, NkVector<NkTexPriseImage> &out) {
			out.Clear();
			NkVector<NkString> m;
			Morceaux(g, n, NK_TP_PRISES, m);
			for (const NkString &s : m) {
				NkTexPriseImage p;
				NkString a, b;
				p.reglage = Tete(s, a);
				const NkString noir = Tete(a, b);
				if (NkTexLireNombre(noir.CStr(), p.noir) && NkTexLireNombre(b.CStr(), p.blanc))
					out.PushBack(p);
			}
		}
		NkString NkTexEcrirePrises(const NkVector<NkTexPriseImage> &p) {
			NkString s;
			for (usize i = 0; i < p.Size(); ++i)
				s = s + NkString(i ? "; " : "") + p[i].reglage + NkString(" ") + NkTexEcrireNombre(p[i].noir) + NkString(" ") + NkTexEcrireNombre(p[i].blanc);
			return s;
		}

		void NkTexPlageImage(const NkTexReglage &r, float32 v, float32 &noir, float32 &blanc) {
			if (v > 0.f) { // de rien au double
				noir = r.mini > 0.f ? r.mini : 0.f;
				blanc = 2.f * v > r.maxi ? r.maxi : 2.f * v;
			} else if (r.mini <= 0.f && r.maxi >= 1.f && r.maxi <= 4.f) {
				noir = 0.f;
				blanc = 1.f;
			} else {
				noir = r.mini;
				blanc = r.maxi;
			}
		}

		void NkTexLireExposes(const graph::NkNodeGraph &g, NkVector<NkTexExpose> &out) {
			out.Clear();
			NkVector<NkString> m;
			for (uint32 i = 0; i < g.RawNodeCount(); ++i) {
				const NkNode *n = g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				Morceaux(g, n->id, NK_TP_EXPOSES, m);
				for (const NkString &s : m) {
					NkTexExpose e;
					e.noeud = n->id;
					e.reglage = Tete(s, e.nom);
					out.PushBack(e);
				}
			}
		}

	} // namespace textures
} // namespace nkentseu
