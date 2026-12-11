// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxProducteur.cpp
// =============================================================================
// Le producteur sans hôte (voir NkVfxProducteur.h).
//
// Un pas, dans cet ordre (l'ordre fait partie du résultat) :
//   1. chaque particule vieillit ; celle dont l'âge atteint la vie MEURT à sa dernière position (son sous-émetteur
//      de mort est annoncé) ; les autres bougent (gravité, frein exact exp(-frein·h), courbe de vitesse) et prennent
//      leur allure à leur âge (taille, couleur, angle, image). La mémoire est compactée SANS changer l'ordre ;
//   2. chaque émetteur, dans l'ordre, lâche sa rafale (au premier pas) puis son débit (tant qu'il boucle ou que son
//      âge est sous sa durée) ; chaque naissance annonce son sous-émetteur de naissance ;
//   3. la file des sous-naissances se vide dans l'ordre d'arrivée (un enfant qui annonce à son tour s'y ajoute).
//
// Deux contre-épreuves du CODE (NK_WS_MUTATION) :
//   - `vfx-sous-muet` : la mort n'annonce plus son sous-émetteur : P2 doit rougir ;
//   - `vfx-producteur-indice-decale` : une naissance refusée ne consomme pas son indice (les suivantes héritent de ses
//     tirages, le plafond DÉCALE les particules) : P4 doit rougir.
// =============================================================================

#include "NKVFXCore/NkVfxProducteur.h"

#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxCourbe.h"
#include "NKVFXCore/NkVfxPlanche.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			bool MutationDemandee(const char *nom) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || nom == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *nom) {
					++m;
					++nom;
				}
				return *m == '\0' && *nom == '\0';
			}

			/// Le mélange de bits d'un tirage (le même que NkVfxApercu.cpp).
			uint32 Melanger(uint32 x) noexcept {
				x ^= x >> 16;
				x *= 0x7FEB352Du;
				x ^= x >> 15;
				x *= 0x846CA68Bu;
				x ^= x >> 16;
				return x;
			}

			/// Le tirage n° `canal` de la particule d'indice `indice` sous la clé `cle`.
			uint32 Tirage(uint32 cle, uint32 indice, uint32 canal) noexcept {
				return Melanger(Melanger(cle ^ (indice * 0x85EBCA6Bu + 0x27D4EB2Fu)) + canal * 0x9E3779B9u);
			}

			/// Dans [0, 1) : les 24 bits hauts.
			float32 Unite(uint32 h) noexcept {
				return static_cast<float32>(h >> 8) * (1.f / 16777216.f);
			}

			float32 Melange(float32 a, float32 b, float32 t) noexcept {
				return a + (b - a) * t;
			}

			uint32 MelangeCouleur(uint32 a, uint32 b, float32 t) noexcept {
				uint32 r = 0u;
				for (uint32 k = 0u; k < 4u; ++k) {
					const uint32 decalage = 24u - 8u * k;
					const float32 ca = static_cast<float32>((a >> decalage) & 0xFFu);
					const float32 cb = static_cast<float32>((b >> decalage) & 0xFFu);
					float32 c = Melange(ca, cb, t) + 0.5f;
					c = c < 0.f ? 0.f : (c > 255.f ? 255.f : c);
					r |= (static_cast<uint32>(c) & 0xFFu) << decalage;
				}
				return r;
			}

			bool MemeNom(const char *a, const char *b) noexcept {
				for (uint32 i = 0u; i < NK_VFX_NOM_MAX; ++i) {
					if (a[i] != b[i]) {
						return false;
					}
					if (a[i] == '\0') {
						return true;
					}
				}
				return true;
			}

			/// L'indice de l'émetteur nommé `nom` dans `s`, ou -1.
			int32 IndiceDe(const NkVfxSysteme &s, const char *nom) noexcept {
				if (nom[0] == '\0') {
					return -1;
				}
				const uint32 n = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
				for (uint32 e = 0u; e < n; ++e) {
					if (MemeNom(s.emetteurs[e].nom, nom)) {
						return static_cast<int32>(e);
					}
				}
				return -1;
			}

			struct Mutations {
					bool sousMuet;
					bool indiceDecale;
			};

			const Mutations &Lues() noexcept {
				static const Mutations m = {MutationDemandee("vfx-sous-muet"),
											MutationDemandee("vfx-producteur-indice-decale")};
				return m;
			}

		} // namespace

		void NkVfxProducteur::Commencer(const NkVfxSysteme &s, NkVfxParticule *reservoir, uint32 capacite) noexcept {
			mSysteme = &s;
			mReservoir = reservoir;
			mCapacite = reservoir != nullptr ? capacite : 0u;
			mPlafond = s.plafond < mCapacite ? s.plafond : mCapacite;
			mNb = 0u;
			mReste = 0.0;
			mNbEvenements = 0u;
			mBilan = NkVfxBilanProducteur();
			const uint32 n = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
			for (uint32 e = 0u; e < NK_VFX_EMETTEURS_MAX; ++e) {
				mEtats[e] = EtatEmetteur();
				mCibleNaissance[e] = -1;
				mCibleMort[e] = -1;
				if (e >= n) {
					continue;
				}
				const NkVfxEmetteur &em = s.emetteurs[e];
				mEtats[e].cle = Melanger(s.graine * 0x9E3779B9u ^ Melanger(em.graine + 0x632BE5ABu * (e + 1u)));
				// Une cible absente, ou soi-même : aucun sous-émetteur (le format le refuse déjà ; on ne boucle jamais).
				if (em.sousNaissance.present) {
					const int32 c = IndiceDe(s, em.sousNaissance.cible);
					mCibleNaissance[e] = c != static_cast<int32>(e) ? c : -1;
				}
				if (em.sousMort.present) {
					const int32 c = IndiceDe(s, em.sousMort.cible);
					mCibleMort[e] = c != static_cast<int32>(e) ? c : -1;
				}
			}
		}

		void NkVfxProducteur::Habiller(NkVfxParticule &p) const noexcept {
			const NkVfxEmetteur &em = mSysteme->emetteurs[p.emetteur];
			float32 u = p.vie > 0.f ? p.age / p.vie : 1.f;
			u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
			float32 taille = Melange(em.tailleDebut, em.tailleFin, u);
			if (em.courbeTaille.present) {
				taille *= NkVfxEvaluer(em.courbeTaille, u);
			}
			p.taille = taille;
			p.couleur = em.degrade.present ? NkVfxEvaluer(em.degrade, u)
					  : u < 0.5f		   ? MelangeCouleur(em.couleurDebut, em.couleurMilieu, u * 2.f)
										   : MelangeCouleur(em.couleurMilieu, em.couleurFin, u * 2.f - 1.f);
			p.angle = em.courbeRotation.present ? NkVfxEvaluer(em.courbeRotation, u) : 0.f;
			p.image = em.images.present ? NkVfxImageAuTemps(em.images, p.age, p.vie, p.tirage) : 0u;
		}

		void NkVfxProducteur::Annoncer(uint32 e, const NkVfxParticule &p, bool mort) noexcept {
			const int32 cible = mort ? mCibleMort[e] : mCibleNaissance[e];
			if (cible < 0) {
				return;
			}
			const NkVfxModuleSous &sous = mort ? mSysteme->emetteurs[e].sousMort : mSysteme->emetteurs[e].sousNaissance;
			// La clé de l'événement : le parent (son émetteur, sa clé de naissance) et le genre de l'événement.
			const uint32 cle = Melanger(mEtats[e].cle ^ Melanger(0xA511E9B3u * (static_cast<uint32>(p.generation) + 1u) +
																  (mort ? 0x5BD1E995u : 0x1B873593u)));
			if (!(Unite(Tirage(cle, p.indice, 7u)) < sous.chance)) {
				return; // la chance a dit non
			}
			if (mNbEvenements >= NK_VFX_EVENEMENTS_MAX) {
				++mBilan.evenementsPerdus;
				return;
			}
			Evenement &ev = mEvenements[mNbEvenements++];
			ev.x = p.x;
			ev.y = p.y;
			ev.vx = p.vx * sous.heritage;
			ev.vy = p.vy * sous.heritage;
			ev.cle = cle;
			ev.indice = p.indice;
			ev.cible = static_cast<uint8>(cible);
			ev.generation = static_cast<uint8>(p.generation < 255u ? p.generation + 1u : 255u);
			ev.mort = mort;
			ev.parent = static_cast<uint8>(e);
		}

		bool NkVfxProducteur::Naitre(uint32 e, uint32 cle, uint32 indice, float32 x0, float32 y0, float32 hvx,
									 float32 hvy, uint8 generation) noexcept {
			const NkVfxEmetteur &em = mSysteme->emetteurs[e];
			if (mEtats[e].vivantes >= em.maxParticules) {
				++mBilan.refuseesEmetteur;
				return false;
			}
			if (mNb >= mPlafond) {
				++mBilan.refuseesPlafond;
				return false;
			}
			NkVfxParticule p;
			p.emetteur = static_cast<uint8>(e);
			p.generation = generation;
			p.indice = indice;
			p.vie = Melange(em.vieMin, em.vieMax, Unite(Tirage(cle, indice, 0u)));
			const float32 u1 = Unite(Tirage(cle, indice, 1u));
			const float32 u2 = Unite(Tirage(cle, indice, 2u));
			float32 dx = 0.f, dy = 0.f;
			switch (em.zone) {
				case NkVfxZone::NK_DISQUE: {
					const float32 r = em.rayonZone * math::NkSqrt(u1);
					const float32 a = 6.2831853f * u2;
					dx = r * math::NkCos(a);
					dy = r * math::NkSin(a);
					break;
				}
				case NkVfxZone::NK_LIGNE:
					dx = (u1 - 0.5f) * em.largeurZone;
					break;
				case NkVfxZone::NK_BOITE:
					dx = (u1 - 0.5f) * em.largeurZone;
					dy = (u2 * 2.f - 1.f) * em.rayonZone;
					break;
				default:
					break;
			}
			const float32 angle = em.direction + (Unite(Tirage(cle, indice, 3u)) * 2.f - 1.f) * em.dispersion;
			const float32 vitesse = Melange(em.vitesseMin, em.vitesseMax, Unite(Tirage(cle, indice, 4u)));
			p.x = x0 + dx;
			p.y = y0 + dy;
			p.vx = vitesse * math::NkCos(angle) + hvx;
			p.vy = vitesse * math::NkSin(angle) + hvy;
			p.tirage = Tirage(cle, indice, 5u);
			Habiller(p);
			mReservoir[mNb++] = p;
			++mEtats[e].vivantes;
			++mBilan.naissances;
			if (generation > 0u) {
				++mBilan.sousNees;
			}
			Annoncer(e, p, false);
			return true;
		}

		void NkVfxProducteur::Pas() noexcept {
			if (mSysteme == nullptr || mReservoir == nullptr) {
				return;
			}
			const NkVfxSysteme &s = *mSysteme;
			const float32 h = NK_VFX_PAS;
			++mBilan.pas;
			mNbEvenements = 0u;
			// 1. vieillir, mourir, bouger.
			uint32 w = 0u;
			for (uint32 i = 0u; i < mNb; ++i) {
				NkVfxParticule p = mReservoir[i];
				const NkVfxEmetteur &em = s.emetteurs[p.emetteur];
				p.age += h;
				if (p.age >= p.vie) {
					++mBilan.morts;
					if (mEtats[p.emetteur].vivantes > 0u) {
						--mEtats[p.emetteur].vivantes;
					}
					if (!Lues().sousMuet) {
						Annoncer(p.emetteur, p, true);
					}
					continue;
				}
				p.vy -= em.gravite * h;
				p.vx += em.graviteX * h; // (point 4 du lot 2) la composante horizontale, > 0 vers +x
				if (em.frein > 0.f) {
					const float32 k = math::NkExp(-em.frein * h);
					p.vx *= k;
					p.vy *= k;
				}
				const float32 mult = em.courbeVitesse.present ? NkVfxEvaluer(em.courbeVitesse, p.age / p.vie) : 1.f;
				p.x += p.vx * mult * h;
				p.y += p.vy * mult * h;
				Habiller(p);
				mReservoir[w++] = p;
			}
			mNb = w;
			// 2. émettre.
			const uint32 n = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
			for (uint32 e = 0u; e < n; ++e) {
				const NkVfxEmetteur &em = s.emetteurs[e];
				EtatEmetteur &etat = mEtats[e];
				uint32 naissances = 0u;
				if (!etat.rafaleFaite) {
					etat.rafaleFaite = true;
					naissances = em.rafale;
				}
				if ((em.boucle || etat.age < em.duree) && em.debit > 0.f) {
					etat.accumulateur += em.debit * h;
					const uint32 k = static_cast<uint32>(etat.accumulateur);
					etat.accumulateur -= static_cast<float32>(k);
					naissances += k;
				}
				for (uint32 k = 0u; k < naissances; ++k) {
					const bool nee = Naitre(e, etat.cle, etat.naissances, em.decalageX, em.decalageY, 0.f, 0.f, 0u);
					if (nee || !Lues().indiceDecale) {
						++etat.naissances; // refusée ou non, l'indice est consommé
					}
				}
				etat.age += h;
			}
			// 3. les sous-naissances, dans l'ordre d'arrivée.
			for (uint32 q = 0u; q < mNbEvenements; ++q) {
				const Evenement ev = mEvenements[q];
				const NkVfxModuleSous &sous =
					ev.mort ? s.emetteurs[ev.parent].sousMort : s.emetteurs[ev.parent].sousNaissance;
				const uint32 nombre = sous.nombre < NK_VFX_SOUS_NOMBRE_MAX ? sous.nombre : NK_VFX_SOUS_NOMBRE_MAX;
				for (uint32 k = 0u; k < nombre; ++k) {
					Naitre(ev.cible, ev.cle, ev.indice * NK_VFX_SOUS_NOMBRE_MAX + k, ev.x, ev.y, ev.vx, ev.vy,
						   ev.generation);
				}
			}
		}

		uint32 NkVfxProducteur::Avancer(float32 dt) noexcept {
			if (!(dt > 0.f)) {
				return 0u;
			}
			mReste += static_cast<float64>(dt);
			const float64 pas = static_cast<float64>(NK_VFX_PAS);
			uint32 faits = 0u;
			// Une tolérance d'un millionième de pas : trois tranches de 1/60 font trois pas, pas deux.
			while (mReste >= pas * (1.0 - 1e-6)) {
				if (faits >= NK_VFX_PAS_PAR_APPEL_MAX) {
					mBilan.pasJetes += static_cast<uint32>(mReste / pas + 1e-6);
					mReste = 0.0;
					break;
				}
				mReste -= pas;
				Pas();
				++faits;
			}
			if (mReste < 0.0) {
				mReste = 0.0;
			}
			return faits;
		}

	} // namespace vfx
} // namespace nkentseu
