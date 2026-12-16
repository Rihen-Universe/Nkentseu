// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAtelier.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'atelier de textures sans son ecran (voir NkTexAtelier.h).

#include "NKTexture/NkTexAtelier.h"

#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sSansGroupe = false;
		}

		void NkTexMutationAtelier(bool actif) {
			sSansGroupe = actif;
		}

		// ── COMMENCER ────────────────────────────────────────────────────────────
		bool NkTexAtelier::Dire(bool ok, const NkString &texte) {
			message = texte;
			refus = !ok;
			return ok;
		}

		void NkTexAtelier::Suivre() {
			toile = doc.Graphe();
		}

		bool NkTexAtelier::Choisir(const char *modele) {
			const NkTexModele *m = NkTexTrouveModele(modele);
			NkString r;
			const bool ok = m && doc.Executer((NkString("modele ") + NkString(m->cle)).CStr(), r);
			if (!ok)
				return Dire(false, m ? r : NkString("ce modele n'existe pas."));
			ouvert = true;
			chemin = NkString();
			mVersionFichier = doc.Version(); // une matiere de la bibliotheque, intacte : rien a perdre
			Suivre();
			return Dire(true, NkString("Matière « ") + NkString(m->titre) + NkString(" » : change-la avec les boutons, une phrase ou ses nœuds."));
		}

		void NkTexAtelier::Vierge() {
			doc.Lire("ajouter uniforme couleur couleur=#b4b4b4\nrelier couleur -> sortie.couleur");
			NkString r;
			doc.Executer("titre \"Ma matiere\"", r);
			ouvert = true;
			chemin = NkString();
			mVersionFichier = doc.Version();
			Suivre();
			Dire(true, NkString("Une matière grise : ajoute des nœuds, ou écris ce que tu veux."));
		}

		void NkTexAtelier::Fermer() {
			Lacher();
			mAttend = false;
			ouvert = false;
			propositions.Clear(); // elles parlaient de la matiere qu'on quitte
		}

		// ── MODIFIER ─────────────────────────────────────────────────────────────
		bool NkTexAtelier::Jouer(const char *commande) {
			NkString r;
			const bool ok = doc.Executer(commande, r);
			if (ok)
				Suivre();
			return Dire(ok, ok ? NkString() : r);
		}

		bool NkTexAtelier::JouerToile() {
			NkString r;
			const bool ok = NkTexJouerEcart(doc, toile, r);
			Suivre(); // refusee ou non, la toile montre le document
			return Dire(ok || r.Empty(), r);
		}

		void NkTexAtelier::Saisir() {
			if (mGeste)
				return;
			mGeste = true;
			if (!sSansGroupe)
				doc.OuvrirLot();
		}

		void NkTexAtelier::Lacher() {
			if (!mGeste)
				return;
			mGeste = false;
			if (!sSansGroupe)
				doc.FermerLot();
		}

		bool NkTexAtelier::Regler(graph::NkNodeId n, const char *reglage, const char *valeur) {
			const graph::NkNode *q = doc.Graphe().Find(n);
			if (!q)
				return false;
			NkString v(valeur);
			bool nu = !v.Empty();
			for (usize i = 0; i < v.Length(); ++i)
				nu = nu && v[i] != ' ' && v[i] != ';';
			if (!nu)
				v = NkString("\"") + v + NkString("\"");
			return Jouer((NkString("regler ") + q->label + NkString(" ") + NkString(reglage) + NkString("=") + v).CStr());
		}

		bool NkTexAtelier::Annuler() {
			Lacher();
			const bool ok = doc.Annuler();
			Suivre();
			return Dire(ok, NkString(ok ? "Annulé." : "Rien à annuler."));
		}

		bool NkTexAtelier::Retablir() {
			Lacher();
			const bool ok = doc.Retablir();
			Suivre();
			return Dire(ok, NkString(ok ? "Rétabli." : "Rien à rétablir."));
		}

		bool NkTexAtelier::Prendre(uint32 rang) {
			Lacher();
			if (rang >= (uint32)propositions.Size())
				return Dire(false, NkString("cette variante n'existe pas."));
			NkString e;
			if (!doc.Lire(propositions[rang].document.CStr(), &e))
				return Dire(false, NkString("Cette variante ne se relit pas : ") + e);
			ouvert = true;
			Suivre();
			return Dire(true, NkString("Variante choisie : ") + propositions[rang].titre);
		}

		// ── LES COULEURS ─────────────────────────────────────────────────────────
		uint32 NkTexAtelier::Couleurs(NkVector<NkTexArret> &out) const {
			out.Clear();
			const graph::NkNode *n = doc.Graphe().Find(doc.NoeudCouleur());
			const graph::NkGraphValue *v = n ? doc.Graphe().FindProp(n->id, n->type == NkString("rampe") ? "arrets" : "couleur") : nullptr;
			if (!v)
				return 0;
			if (n->type == NkString("rampe"))
				NkTexLireRampe(v->text.CStr(), out);
			else {
				NkTexArret a;
				if (NkTexLireCouleur(v->text.CStr(), a.c))
					out.PushBack(a);
			}
			return (uint32)out.Size();
		}

		bool NkTexAtelier::PoserCouleur(uint32 rang, const float32 lin[3]) {
			NkVector<NkTexArret> a;
			const graph::NkNodeId n = doc.NoeudCouleur();
			if (rang >= Couleurs(a))
				return Dire(false, NkString("cette matière n'a pas cette couleur."));
			for (int32 k = 0; k < 3; ++k)
				a[rang].c[k] = lin[k];
			if (doc.Graphe().Find(n)->type == NkString("uniforme"))
				return Regler(n, "couleur", NkTexEcrireCouleur(a[0].c).CStr());
			NkString t;
			for (usize i = 0; i < a.Size(); ++i)
				t = t + NkString(i ? "; " : "") + NkTexEcrireNombre(a[i].t) + NkString(" ") + NkTexEcrireCouleur(a[i].c);
			return Regler(n, "arrets", t.CStr());
		}

		// ── LE FICHIER ───────────────────────────────────────────────────────────
		bool NkTexAtelier::Enregistrer(const char *fichier) {
			NkString t;
			doc.Ecrire(t);
			if (!fichier || !*fichier || !NkFile::WriteAllText(fichier, t.CStr()))
				return Dire(false, NkString("Enregistrement impossible : ") + NkString(fichier ? fichier : ""));
			chemin = NkString(fichier);
			mVersionFichier = doc.Version();
			return Dire(true, NkString("Enregistré : ") + chemin);
		}

		bool NkTexAtelier::Ouvrir(const char *fichier) {
			if (!fichier || !NkFile::Exists(fichier))
				return Dire(false, NkString("Fichier introuvable : ") + NkString(fichier ? fichier : ""));
			const NkString t = NkFile::ReadAllText(fichier);
			NkString e;
			if (t.Empty() || !doc.Lire(t.CStr(), &e))
				return Dire(false, NkString("Ce fichier n'est pas une matière : ") + (e.Empty() ? NkString(fichier) : e));
			ouvert = true;
			chemin = NkString(fichier);
			propositions.Clear();
			(void)doc.Desserrer(); // un fichier d'avant les reglages sur les noeuds
			mVersionFichier = doc.Version();
			Suivre();
			return Dire(true, NkString("Ouvert : ") + chemin);
		}

		bool NkTexAtelier::Exporter(const char *dossier, int32 taille) {
			NkString r;
			const bool ok = doc.Exporter(dossier, taille, r);
			return Dire(ok, r);
		}

		// ── LA PHRASE ────────────────────────────────────────────────────────────
		void NkTexAtelier::Demander(const char *phrase) {
			Lacher();
			mPhrase = NkString(phrase);
			mIA = NkTexIASession();
			// A l'accueil, on cree : la matiere d'avant ne se melange pas a la nouvelle.
			mIA.Commencer(doc, phrase, ouvert ? NkTexIAMode::NK_AUTO : NkTexIAMode::NK_CREER);
			mAttend = true;
			Dire(true, NkString());
		}

		NkTexIAEtat NkTexAtelier::Repondre(const char *reponse) {
			if (!mAttend)
				return NkTexIAEtat::NK_ECHEC;
			const NkTexIAEtat e = mIA.Recevoir(reponse);
			if (e == NkTexIAEtat::NK_ENCORE)
				return e;
			mAttend = false;
			NkString r;
			const bool pose = e == NkTexIAEtat::NK_FINI && mIA.Poser(doc, r);
			if (pose) {
				if (!ouvert)
					chemin = NkString();
				ouvert = true;
				Suivre();
			}
			Dire(pose || mIA.Interroge(), mIA.Message().Empty() ? (pose ? NkString("C'est fait.") : NkString("Je n'ai rien pu faire de cette phrase : dis-la autrement, ou choisis un modèle.")) : mIA.Message());
			return e;
		}

		bool NkTexAtelier::SansModele() {
			if (!mAttend)
				return false;
			NkString p;
			mIA.Propositions(p);
			mIA.reponsesMax = 1; // personne ne corrigera
			return Repondre(p.CStr()) == NkTexIAEtat::NK_FINI && !refus;
		}

		// ── LES IMAGES ───────────────────────────────────────────────────────────
		void NkTexPixels::De(const NkTexImage &im, bool srgb, int32 cote) {
			w = h = 0;
			if (!im.Valide())
				return;
			const int32 l = cote > 0 && cote < im.w ? cote : im.w, ht = cote > 0 && cote < im.h ? cote : im.h;
			px.Resize((usize)l * (usize)ht * 4u);
			for (int32 y = 0; y < ht; ++y)
				for (int32 x = 0; x < l; ++x) {
					// la moyenne des pixels couverts : une reduction par saut ferait scintiller un tissage
					const int32 x0 = x * im.w / l, x1 = (x + 1) * im.w / l, y0 = y * im.h / ht, y1 = (y + 1) * im.h / ht;
					uint8 *o = px.Data() + ((usize)y * (usize)l + (usize)x) * 4u;
					for (int32 k = 0; k < 3; ++k) {
						float32 s = 0.f;
						for (int32 j = y0; j < y1; ++j)
							for (int32 i = x0; i < x1; ++i)
								s += im.Canal(i, j, k);
						s /= (float32)((x1 - x0) * (y1 - y0));
						s = s < 0.f ? 0.f : s;
						s = srgb ? NkTexVersSRGB(s) : s;
						o[k] = (uint8)(int32)((s > 1.f ? 1.f : s) * 255.f + 0.5f);
					}
					o[3] = 255;
				}
			w = l;
			h = ht;
		}

		void NkTexFabrique::Demarrer() {
			if (mLance)
				return;
			mLance = true;
			mFil.Start([this](void *) { Tourner(); });
		}

		void NkTexFabrique::Arreter() {
			if (!mLance)
				return;
			{
				threading::NkScopedLockMutex l(mVerrou);
				mFin = true;
			}
			mReveil.NotifyAll();
			mFil.Join();
			mLance = mFin = false;
		}

		void NkTexFabrique::Demander(const NkTexDocument &doc, const NkTexVoir &voir) {
			if (doc.Version() == mVoulue && voir == mVoir)
				return;
			{
				threading::NkScopedLockMutex l(mVerrou);
				mGraphe = doc.Graphe();
				mTuile = doc.Tuile();
				mVoulue = doc.Version();
				mVoir = voir;
				++mTour;
				mOccupe = true;
			}
			Demarrer();
			mReveil.NotifyOne();
		}

		void NkTexFabrique::Vignettes(int32 cote) {
			threading::NkScopedLockMutex l(mVerrou);
			if (cote == tailleVignette)
				return;
			tailleVignette = cote;
			if (mTour) { // une matiere est deja montree
				++mTour;
				mOccupe = true;
				mReveil.NotifyOne();
			}
		}

		bool NkTexFabrique::Recevoir(NkTexRendu &out) {
			threading::NkScopedLockMutex l(mVerrou);
			if (!mPrets.Size())
				return false;
			out = mPrets[0];
			mPrets.Erase(mPrets.Begin());
			return true;
		}

		void NkTexFabrique::Bibliotheque(int32 cote) {
			if (mCoteModeles)
				return;
			{
				threading::NkScopedLockMutex l(mVerrou);
				mCoteModeles = cote;
			}
			Demarrer();
			mReveil.NotifyOne();
		}

		bool NkTexFabrique::RecevoirModele(uint32 &indice, NkTexPixels &out) {
			threading::NkScopedLockMutex l(mVerrou);
			if (mModelesRendus >= mModeles.Size())
				return false;
			indice = mModelesRendus++;
			out = mModeles[indice];
			mModeles[indice].px = NkVector<uint8>(); // l'hote l'a : elle n'est pas gardee deux fois
			return true;
		}

		void NkTexFabrique::Catalogue(int32 cote) {
			if (mCoteNatures)
				return;
			{
				threading::NkScopedLockMutex l(mVerrou);
				mCoteNatures = cote;
			}
			Demarrer();
			mReveil.NotifyOne();
		}

		bool NkTexFabrique::RecevoirNature(uint32 &indice, NkTexPixels &out) {
			threading::NkScopedLockMutex l(mVerrou);
			if (mNaturesRendues >= mNatures.Size())
				return false;
			indice = mNaturesRendues++;
			out = mNatures[indice];
			mNatures[indice].px = NkVector<uint8>();
			return true;
		}

		void NkTexFabrique::Tourner() {
			for (;;) {
				graph::NkNodeGraph g;
				float32 tuile = 1.f;
				uint32 version = 0, tour = 0;
				int32 cote = 0, nature = 0, vignette = 0;
				NkTexVoir voir;
				{
					threading::NkScopedLockMutex l(mVerrou);
					while (!mFin && mTour == mPris && !(mCoteModeles && mModele < NkTexModeleCount()) && !(mCoteNatures && mNature < NkTexNatureCount())) {
						mOccupe = false;
						mReveil.Wait(l);
					}
					if (mFin)
						return;
					if (mTour != mPris) {
						g = mGraphe;
						tuile = mTuile;
						version = mVoulue;
						voir = mVoir;
						tour = mPris = mTour;
						vignette = tailleVignette;
					} else if (mCoteNatures && mNature < NkTexNatureCount())
						nature = mCoteNatures;
					else
						cote = mCoteModeles;
				}
				if (nature) { // un type de noeud, montre par lui-meme : le catalogue de l'editeur passe avant la bibliotheque
					NkTexDocument d;
					NkTexCartes c;
					NkTexPixels p;
					graph::NkNodeId n = graph::NK_NODE_INVALID;
					if (NkTexNatureExemple(NkTexNatureAt(mNature), d, n) && d.Calculer(nature, c, nullptr, true))
						if (const NkTexImage *im = d.calcul.ImageDe(n))
							p.De(*im, im->canaux >= 3 && !(NkString(NkTexNatureAt(mNature).cle) == NkString("normale")));
					threading::NkScopedLockMutex l(mVerrou);
					mNatures.PushBack(p);
					++mNature;
					continue;
				}
				if (cote) { // un modele de la bibliotheque, puis on regarde a nouveau si la matiere a change
					NkTexDocument d;
					NkString r;
					NkTexCartes c;
					NkTexImage b;
					NkTexPixels p;
					if (d.Executer((NkString("modele ") + NkString(NkTexModeleAt(mModele).cle)).CStr(), r) && d.Calculer(cote * 2, c, &r) && NkTexBoule(c, cote, 2.f, b))
						p.De(b, true);
					threading::NkScopedLockMutex l(mVerrou);
					mModeles.PushBack(p);
					++mModele;
					continue;
				}
				auto Perimee = [&]() {
					threading::NkScopedLockMutex l(mVerrou);
					return mFin || mTour != tour;
				};
				for (int32 passe = 0; passe < 2 && !Perimee(); ++passe) {
					NkChrono t;
					NkTexRendu r;
					NkTexCartes c;
					NkTexImage im;
					NkTexCalcul &k = passe ? mGrand : mPetit;
					const int32 n = passe ? tailleFine : vignette;
					r.version = version;
					r.esquisse = passe == 0;
					r.voir = voir;
					k.tuileM = tuile;
					if (k.Calculer(g, n, c, &r.erreur, passe == 0 || voir.noeud != graph::NK_NODE_INVALID)) {
						NkTexImage cartes[NK_TEX_CANAUX];
						for (uint32 q = 1; q < NK_TEX_CANAUX; ++q) { // l'ORM rendue a ses trois cartes
							if (passe && (int32)q != voir.carte)
								continue; // la fine ne refait que celle qu'on regarde
							static const int32 kOu[NK_TEX_CANAUX] = {0, 1, 2, 0, 0}; // rugosite : vert ; metal : bleu ; occlusion : rouge
							cartes[q].Creer(n, n, 1);
							for (int32 i = 0; i < n * n; ++i)
								cartes[q].px[(usize)i] = q == 3 ? c.hauteur.px[(usize)i] : c.orm.px[(usize)i * 3u + (usize)kOu[q]];
						}
						const NkTexImage *vu = voir.carte > 0 && voir.carte < (int32)NK_TEX_CANAUX ? &cartes[voir.carte] : voir.noeud != graph::NK_NODE_INVALID ? k.ImageDe(voir.noeud) : &c.couleur;
						vu = vu && vu->Valide() ? vu : &c.couleur; // le noeud vu vient d'etre retire
						r.plat.De(*vu, vu->canaux >= 3);
						if (NkTexRepete(*vu, passe ? 510 : 192, 3, im))
							r.repete.De(im, im.canaux >= 3);
						for (uint32 q = 0; q < NK_TEX_CANAUX && passe == 0; ++q)
							r.cartes[q].De(q ? cartes[q] : c.couleur, q == 0);
						if (NkTexBoule(c, passe ? 400 : 160, 2.f, im))
							r.objet.De(im, true);
						for (uint32 i = 0; passe == 0 && i < g.RawNodeCount(); ++i) {
							const graph::NkNode *q = g.RawNodeAt(i);
							const NkTexImage *v = !q || !q->alive ? nullptr : q->type == NkString("sortie") ? &c.couleur : k.ImageDe(q->id);
							if (!v || !v->Valide())
								continue;
							NkTexVignette vg;
							vg.noeud = q->id;
							vg.im.De(*v, v->canaux >= 3);
							r.vignettes.PushBack(vg);
						}
					}
					r.ms = (float32)t.Elapsed().ToMilliseconds();
					const bool echec = !r.erreur.Empty();
					threading::NkScopedLockMutex l(mVerrou);
					mPrets.PushBack(r);
					if (echec)
						break;
				}
			}
		}

	} // namespace textures
} // namespace nkentseu
