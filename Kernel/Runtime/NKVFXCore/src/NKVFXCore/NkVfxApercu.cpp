// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxApercu.cpp
// =============================================================================
// L'aperçu d'un effet .nkvfx (voir NkVfxApercu.h) : l'instantané en forme close, le résumé, l'effet neuf.
// Deux contre-épreuves du CODE vivent ici (NK_WS_MUTATION, la variable de tous les bancs) :
//   - `vfx-apercu-immobile` : chaque particule reste à son point d'apparition (A2 doit rougir) ;
//   - `vfx-apercu-premier-emetteur` : seul le premier émetteur est montré (A3 doit rougir).
// =============================================================================

#include "NKVFXCore/NkVfxApercu.h"

#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace vfx {

		namespace {

			/// Vrai si la contre-épreuve `nom` est demandée (comme NkVfxFormat.cpp).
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

			/// Le mélange de bits d'un tirage (fin de MurmurHash3, améliorée) : une entrée, une sortie, aucun état.
			uint32 Melanger(uint32 x) noexcept {
				x ^= x >> 16;
				x *= 0x7FEB352Du;
				x ^= x >> 15;
				x *= 0x846CA68Bu;
				x ^= x >> 16;
				return x;
			}

			/// Un tirage dans [0, 1) : les 24 bits hauts (exacts en float32).
			float32 Unite(uint32 h) noexcept {
				return static_cast<float32>(h >> 8) * (1.f / 16777216.f);
			}

			float32 Melange(float32 a, float32 b, float32 t) noexcept {
				return a + (b - a) * t;
			}

			/// Une composante RGBA (0 = rouge, octet haut) mélangée entre deux couleurs.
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

			/// Le régime d'un émetteur : les particules vivantes en même temps (débit x vie moyenne, plus la rafale),
			/// borné par son plafond. Zéro : il n'émet rien.
			float32 Regime(const NkVfxEmetteur &e) noexcept {
				const float32 vie = (e.vieMin + e.vieMax) * 0.5f;
				float32 r = (e.debit > 0.f && vie > 0.f ? e.debit * vie : 0.f) + static_cast<float32>(e.rafale);
				const float32 plafond = static_cast<float32>(e.maxParticules);
				r = r > plafond ? plafond : r;
				return r > 0.f ? r : 0.f;
			}

			void Etendre(NkVfxBoiteApercu &b, const NkVfxPointApercu &p) noexcept {
				const float32 x0 = p.x - p.rayon, x1 = p.x + p.rayon, y0 = p.y - p.rayon, y1 = p.y + p.rayon;
				if (b.x0 > b.x1) {
					b.x0 = x0;
					b.x1 = x1;
					b.y0 = y0;
					b.y1 = y1;
					return;
				}
				b.x0 = x0 < b.x0 ? x0 : b.x0;
				b.x1 = x1 > b.x1 ? x1 : b.x1;
				b.y0 = y0 < b.y0 ? y0 : b.y0;
				b.y1 = y1 > b.y1 ? y1 : b.y1;
			}

			/// Écrit `s` à partir de `tampon[n]` ; faux s'il ne tient pas (zéro final compris).
			bool Ajouter(char *tampon, uint32 capacite, uint32 &n, const char *s) noexcept {
				for (; *s != '\0'; ++s) {
					if (n + 1u >= capacite) {
						return false;
					}
					tampon[n++] = *s;
				}
				tampon[n] = '\0';
				return true;
			}

			bool AjouterEntier(char *tampon, uint32 capacite, uint32 &n, uint32 v) noexcept {
				char chiffres[12] = {};
				uint32 k = 0u;
				do {
					chiffres[k++] = static_cast<char>('0' + v % 10u);
					v /= 10u;
				} while (v != 0u && k < 11u);
				char endroit[12] = {};
				for (uint32 i = 0u; i < k; ++i) {
					endroit[i] = chiffres[k - 1u - i];
				}
				return Ajouter(tampon, capacite, n, endroit);
			}

		} // namespace

		uint32 NkVfxInstantane(const NkVfxSysteme &s, NkVfxPointApercu *sortie, uint32 max, NkVfxBoiteApercu *boite) noexcept {
			if (boite != nullptr) {
				*boite = NkVfxBoiteApercu();
			}
			const uint32 nbE = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
			if (sortie == nullptr || max == 0u || nbE == 0u) {
				return 0u;
			}
			const bool premierSeul = MutationDemandee("vfx-apercu-premier-emetteur");
			const bool immobile = MutationDemandee("vfx-apercu-immobile");
			// La part de chaque émetteur : son régime, réduit d'un même facteur si le total dépasse `max` ou le plafond
			// du système ; un émetteur qui émet a toujours au moins un point (il se voit).
			float32 regimes[NK_VFX_EMETTEURS_MAX] = {};
			float32 total = 0.f;
			for (uint32 e = 0u; e < nbE; ++e) {
				regimes[e] = (premierSeul && e > 0u) ? 0.f : Regime(s.emetteurs[e]);
				total += regimes[e];
			}
			if (total <= 0.f) {
				return 0u;
			}
			uint32 borne = max;
			borne = (s.plafond > 0u && s.plafond < borne) ? s.plafond : borne;
			const float32 facteur = total > static_cast<float32>(borne) ? static_cast<float32>(borne) / total : 1.f;
			uint32 n = 0u;
			for (uint32 e = 0u; e < nbE && n < borne; ++e) {
				if (regimes[e] <= 0.f) {
					continue;
				}
				const NkVfxEmetteur &em = s.emetteurs[e];
				uint32 part = static_cast<uint32>(regimes[e] * facteur + 0.5f);
				part = part == 0u ? 1u : part;
				part = part > borne - n ? borne - n : part;
				// Une rafale SEULE (aucun débit) : toutes ses particules ont le même âge, peu après le tir.
				const bool rafaleSeule = em.debit <= 0.f;
				const uint32 graine = Melanger(s.graine * 0x9E3779B9u ^ Melanger(em.graine + 0x632BE5ABu * (e + 1u)));
				for (uint32 k = 0u; k < part; ++k) {
					const uint32 h = Melanger(graine ^ (0x85EBCA6Bu * (k + 1u)));
					const float32 u0 = Unite(Melanger(h + 0x27D4EB2Fu));
					const float32 u1 = Unite(Melanger(h + 0x165667B1u));
					const float32 u2 = Unite(Melanger(h + 0xD3A2646Cu));
					const float32 u3 = Unite(Melanger(h + 0xFD7046C5u));
					const float32 u4 = Unite(Melanger(h + 0xB55A4F09u));
					const float32 vie = Melange(em.vieMin, em.vieMax, u0);
					// L'âge, réparti sur la vie (régime établi : une particule à chaque fraction de vie).
					const float32 fraction = rafaleSeule ? 0.35f : (static_cast<float32>(k) + 0.5f) / static_cast<float32>(part);
					const float32 t = vie > 0.f ? vie * fraction : 0.f;
					// L'apparition dans la zone.
					float32 x0 = 0.f, y0 = 0.f;
					switch (em.zone) {
						case NkVfxZone::NK_DISQUE: {
							const float32 r = em.rayonZone * math::NkSqrt(u1);
							const float32 a = 6.2831853f * u2;
							x0 = r * math::NkCos(a);
							y0 = r * math::NkSin(a);
							break;
						}
						case NkVfxZone::NK_LIGNE:
							x0 = (u1 - 0.5f) * em.largeurZone;
							break;
						case NkVfxZone::NK_BOITE:
							// Le format v1 n'a pas de hauteur de boîte : largeur x (2 x rayon).
							x0 = (u1 - 0.5f) * em.largeurZone;
							y0 = (u2 * 2.f - 1.f) * em.rayonZone;
							break;
						default:
							break;
					}
					// La vitesse : la direction, écartée de la dispersion au plus.
					const float32 angle = em.direction + (u3 * 2.f - 1.f) * em.dispersion;
					const float32 vitesse = Melange(em.vitesseMin, em.vitesseMax, u4);
					const float32 vx = vitesse * math::NkCos(angle);
					const float32 vy = vitesse * math::NkSin(angle);
					// (vfx-7, v2) Le point d'émission.
					x0 += em.decalageX;
					y0 += em.decalageY;
					// Le mouvement EXACT : dv/dt = -frein·v - gravite·ŷ + graviteX·x̂ (graviteX : v2, nulle en v1).
					float32 x = x0, y = y0;
					if (!immobile) {
						if (em.frein > 1e-4f) {
							const float32 f = (1.f - math::NkExp(-em.frein * t)) / em.frein;
							x = x0 + vx * f + em.graviteX * (t - f) / em.frein;
							y = y0 + vy * f - em.gravite * (t - f) / em.frein;
						} else {
							x = x0 + vx * t + 0.5f * em.graviteX * t * t;
							y = y0 + vy * t - 0.5f * em.gravite * t * t;
						}
					}
					const float32 v = vie > 0.f ? fraction : 0.f;
					NkVfxPointApercu &p = sortie[n++];
					p.x = x;
					p.y = y;
					// (vfx-7, v2) La courbe de taille multiplie la taille début-fin ; le dégradé remplace les trois
					// couleurs. La courbe de vitesse n'entre pas dans cette forme close (le mouvement exact n'y a plus
					// d'expression simple) : l'aperçu la néglige, c'est dit ; la rotation ne se voit pas sur un point.
					float32 taille = Melange(em.tailleDebut, em.tailleFin, v);
					if (em.courbeTaille.present) {
						taille *= NkVfxEvaluer(em.courbeTaille, v);
					}
					p.rayon = taille > 0.f ? taille * 0.5f : 0.f;
					p.couleur = em.degrade.present ? NkVfxEvaluer(em.degrade, v)
							  : v < 0.5f		   ? MelangeCouleur(em.couleurDebut, em.couleurMilieu, v * 2.f)
												   : MelangeCouleur(em.couleurMilieu, em.couleurFin, v * 2.f - 1.f);
					p.emetteur = static_cast<uint8>(e);
					p.forme = static_cast<uint8>(em.forme);
					p.additif = em.additif;
					if (boite != nullptr) {
						Etendre(*boite, p);
					}
				}
			}
			return n;
		}

		NkVfxResume NkVfxResumer(const NkVfxSysteme &s) noexcept {
			NkVfxResume r;
			r.emetteurs = s.nbEmetteurs < NK_VFX_EMETTEURS_MAX ? s.nbEmetteurs : NK_VFX_EMETTEURS_MAX;
			r.plafond = s.plafond;
			r.dimension = s.dimension;
			for (uint32 e = 0u; e < r.emetteurs; ++e) {
				r.trainees += s.emetteurs[e].trainee.present ? 1u : 0u;
				r.lumieres += s.emetteurs[e].lumiere.present ? 1u : 0u;
				r.distorsions += s.emetteurs[e].distorsion.present ? 1u : 0u;
			}
			return r;
		}

		uint32 NkVfxDecrire(const NkVfxSysteme &s, char *tampon, uint32 capacite) noexcept {
			if (tampon == nullptr || capacite == 0u) {
				return 0u;
			}
			tampon[0] = '\0';
			const NkVfxResume r = NkVfxResumer(s);
			uint32 n = 0u;
			bool ok = true;
			if (r.emetteurs == 0u) {
				ok = Ajouter(tampon, capacite, n, "aucun émetteur");
			} else {
				ok = AjouterEntier(tampon, capacite, n, r.emetteurs) &&
					 Ajouter(tampon, capacite, n, r.emetteurs == 1u ? " émetteur" : " émetteurs");
				const char *modules[3] = {r.trainees > 0u ? "traînée" : nullptr, r.lumieres > 0u ? "lumière" : nullptr,
										  r.distorsions > 0u ? "distorsion" : nullptr};
				bool premier = true;
				for (uint32 k = 0u; k < 3u && ok; ++k) {
					if (modules[k] == nullptr) {
						continue;
					}
					ok = Ajouter(tampon, capacite, n, premier ? " · " : ", ") && Ajouter(tampon, capacite, n, modules[k]);
					premier = false;
				}
			}
			if (!ok) {
				tampon[0] = '\0';
				return 0u;
			}
			return n;
		}

		void NkVfxEffetNeuf(NkVfxSysteme &sortie) noexcept {
			sortie = NkVfxSysteme();
			sortie.nbEmetteurs = 1u;
			NkVfxEmetteur &e = sortie.emetteurs[0];
			const char nom[] = "etincelles";
			for (uint32 i = 0u; i + 1u < sizeof(nom) && i + 1u < NK_VFX_NOM_MAX; ++i) {
				e.nom[i] = nom[i];
			}
			e.debit = 40.f;
			e.zone = NkVfxZone::NK_DISQUE;
			e.rayonZone = 0.15f;
			e.vieMin = 0.6f;
			e.vieMax = 1.2f;
			e.vitesseMin = 0.8f;
			e.vitesseMax = 1.6f;
			e.dispersion = 0.45f;
			e.gravite = 0.6f;
			e.frein = 0.4f;
			e.tailleDebut = 0.12f;
			e.tailleFin = 0.02f;
			e.couleurDebut = 0xFFE08AFFu; // jaune chaud
			e.couleurMilieu = 0xFF8A2EC0u; // orange
			e.couleurFin = 0xB0301800u;	  // braise éteinte
			e.additif = true;
		}

	} // namespace vfx
} // namespace nkentseu
