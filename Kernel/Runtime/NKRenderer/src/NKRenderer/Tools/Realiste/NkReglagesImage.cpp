// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkReglagesImage.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026, rendu-tr-socle-18) Les reglages d'image, une seule description : voir NkReglagesImage.h.
// -----------------------------------------------------------------------------
#include "NKRenderer/Tools/Realiste/NkReglagesImage.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/PostProcess/NkLireReel.h"
#include "NKRenderer/Tools/PostProcess/NkPostProcessStack.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			/// NK_IMAGE_COMMUNE_MUTATION=<etape> : la contre-epreuve du banc
			bool Mute(const char *etape) {
				const char *m = env::GetEnvVar("NK_IMAGE_COMMUNE_MUTATION");
				if (!m)
					return false;
				usize i = 0;
				for (; m[i] && m[i] == etape[i]; ++i) {
				}
				return m[i] == 0 && etape[i] == 0;
			}
			float32 Borne(float32 v, float32 bas, float32 haut) {
				return v < bas ? bas : (v > haut ? haut : v);
			}
			uint32 BitsDe(float32 f) {
				union {
						float32 f;
						uint32 u;
				} x;
				x.f = f;
				return x.u;
			}
			float32 ReelDe(uint32 u) {
				union {
						float32 f;
						uint32 u;
				} x;
				x.u = u;
				return x.f;
			}

			// ── TOUS LES CHAMPS, UNE SEULE LISTE : l'ecriture, la lecture, la comparaison et le banc la parcourent.
			// Un champ ajoute a l'une des structures du moteur : l'ajouter ici (les deux tailles ci-dessous le rappellent).
			// static_assert(sizeof(NkPostConfig) == 164u, ...) avant rendu-tr-socle-31 (+ contact et ses trois reels : 180)
			static_assert(sizeof(NkPostConfig) == 180u, "NkPostConfig a change : ajouter le champ a ChampsImage, puis cette taille");
			static_assert(sizeof(NkSkyParams) == 224u, "NkSkyParams a change : ajouter le champ a ChampsImage, puis cette taille");
			template <typename F, typename E> void Enumere(F &f, const char *nom, E &e) {
				int32 v = (int32)e;
				f.Entier(nom, v);
				e = (E)v;
			}
			template <typename F> void Entier32(F &f, const char *nom, uint32 &u) {
				int32 v = (int32)u;
				f.Entier(nom, v);
				u = (uint32)(v < 0 ? 0 : v);
			}
			template <typename F> void ChampsImage(NkRrReglagesImage &d, F &f) {
				NkSkyParams &c = d.ciel;
				Enumere(f, "ciel.modele", c.model);
				f.Reels("ciel.haut", &c.skyTop.x, 3);
				f.Reels("ciel.horizon", &c.horizon.x, 3);
				f.Reels("ciel.sol", &c.ground.x, 3);
				f.Reels("ciel.soleil_direction", &c.sunDirection.x, 3);
				f.Reels("ciel.trouble", &c.turbidity, 1);
				f.Oui("ciel.disque_du_soleil", c.sunDisc);
				f.Reels("ciel.soleil_force", &c.sunIntensity, 1);
				f.Reels("ciel.soleil_couleur", &c.sunColor.x, 3);
				f.Oui("ciel.nuages", c.clouds);
				f.Reels("ciel.nuages_couverture", &c.cloudCoverage, 1);
				f.Reels("ciel.nuages_densite", &c.cloudDensity, 1);
				f.Reels("ciel.nuages_echelle", &c.cloudScale, 1);
				f.Reels("ciel.nuages_couleur", &c.cloudColor.x, 3);
				f.Reels("ciel.nuages_vitesse", &c.cloudSpeed, 1);
				f.Reels("ciel.etoiles", &c.starIntensity, 1);
				f.Reels("ciel.etoiles_densite", &c.starDensity, 1);
				f.Reels("ciel.etoile_temperature", &c.alienTempK, 1);
				f.Reels("ciel.echelle_stockage", &c.echelleStockage, 1);
				f.Oui("ciel.sol_eclaire", c.solEclaire);
				f.Reels("ciel.sol_eclairement_soleil", &c.solEclairementSoleil, 1);
				f.Reels("ciel.rotation", &c.starRotation, 1);
				f.Reels("ciel.etoiles_filantes", &c.shootingRate, 1);
				f.Entier("ciel.lunes", c.moonCount);
				static const char *const kLune[NkSkyParams::kMaxMoons][6] = {
					{"lune1.direction", "lune1.taille", "lune1.couleur", "lune1.eclat", "lune1.phase_manuelle", "lune1.phase"},
					{"lune2.direction", "lune2.taille", "lune2.couleur", "lune2.eclat", "lune2.phase_manuelle", "lune2.phase"}};
				for (int32 m = 0; m < NkSkyParams::kMaxMoons; ++m) {
					f.Reels(kLune[m][0], &c.moons[m].direction.x, 3);
					f.Reels(kLune[m][1], &c.moons[m].angularSize, 1);
					f.Reels(kLune[m][2], &c.moons[m].color.x, 3);
					f.Reels(kLune[m][3], &c.moons[m].brightness, 1);
					f.Oui(kLune[m][4], c.moons[m].manualPhase);
					f.Reels(kLune[m][5], &c.moons[m].phase, 1);
				}
				f.Oui("ciel.visible", d.cielVisible);
				f.Reels("ciel.force", &d.cielForce, 1);
				f.Reels("fond", d.fond, 3);
				f.Oui("soleil.eclaire", d.soleilEclaire);
				f.Oui("ambiance.du_ciel", d.ibl);
				f.Reels("ambiance.force", &d.iblForce, 1);
				f.Reels("ambiance.teinte", d.iblTeinte, 3);
				f.Reels("ombres.biais_normal", &d.ombres.biaisNormal, 1);
				f.Reels("ombres.biais_pente", &d.ombres.biaisPente, 1);
				f.Reels("ombres.douceur", &d.ombres.douceur, 1);
				f.Entier("ombres.qualite", d.ombres.qualite);
				Entier32(f, "ombres.cascades", d.ombres.cascades);
				Entier32(f, "ombres.tuile", d.ombres.tuile);
				f.Oui("ombres.ajustee_aux_porteurs", d.ombres.ajusteeAuxPorteurs);
				f.Oui("ombres.ajustement_serre", d.ombres.ajustementSerre);
				f.Oui("ombres.bornes", d.ombres.bornes);
				f.Reels("ombres.bornes_min", d.ombres.mn, 3);
				f.Reels("ombres.bornes_max", d.ombres.mx, 3);
				f.Oui("brume.active", d.brume.active);
				f.Reels("brume.couleur", d.brume.couleur, 3);
				f.Reels("brume.densite", &d.brume.densite, 1);
				f.Reels("brume.debut", &d.brume.debut, 1);
				f.Reels("brume.fin", &d.brume.fin, 1);
				f.Reels("brume.base", &d.brume.base, 1);
				f.Reels("brume.epaisseur", &d.brume.epaisseur, 1);
				f.Reels("brume.souffle", &d.brume.souffle, 1);
				f.Reels("brume.vitesse", &d.brume.vitesse, 1);
				NkPostConfig &p = d.post;
				f.Oui("image.rendu_des_tons", p.toneMapping);
				f.Oui("image.aces", p.aces);
				f.Reels("image.exposition", &p.exposure, 1);
				f.Reels("image.gamma", &p.gamma, 1);
				f.Reels("image.plafond_hdr", &p.hdrSafetyClamp, 1);
				f.Oui("halo.actif", p.bloom);
				f.Reels("halo.seuil", &p.bloomThreshold, 1);
				f.Reels("halo.force", &p.bloomStrength, 1);
				Entier32(f, "halo.passes", p.bloomPasses);
				f.Reels("halo.rayon_traceur", &p.bloomRayonTraceur, 1);
				f.Oui("occlusion.active", p.ssao);
				f.Reels("occlusion.rayon", &p.ssaoRadius, 1);
				f.Reels("occlusion.biais", &p.ssaoBias, 1);
				f.Reels("occlusion.force", &p.ssaoIntensity, 1);
				Entier32(f, "occlusion.echantillons", p.ssaoSamples);
				f.Oui("occlusion.centre_texel", p.ssaoCentreTexel);
				f.Oui("occlusion.hbao", p.hbao);
				// (22/12/2026, rendu-tr-socle-31) l'ombre de contact (NkPostConfig::contact) ; absente du fichier : le defaut commun
				f.Oui("occlusion.contact", p.contact);
				f.Reels("occlusion.contact_rayon", &p.contactRayon, 1);
				f.Reels("occlusion.contact_biais", &p.contactBiais, 1);
				f.Reels("occlusion.contact_force", &p.contactForce, 1);
				f.Oui("champ.actif", p.dof);
				f.Reels("champ.distance", &p.dofFocusDist, 1);
				f.Reels("champ.ouverture", &p.dofAperture, 1);
				f.Oui("flou.actif", p.motionBlur);
				f.Reels("flou.obturateur", &p.motionBlurShutter, 1);
				f.Oui("lissage.fxaa", p.fxaa);
				f.Oui("lissage.taa", p.taa);
				f.Entier("lissage.taa_variantes", p.taaVariantes);
				f.Oui("etalonnage.actif", p.colorGrading);
				f.Reels("etalonnage.contraste", &p.contrast, 1);
				f.Reels("etalonnage.saturation", &p.saturation, 1);
				Enumere(f, "etalonnage.style", p.styleRendu);
				Enumere(f, "etalonnage.courbe", p.courbe);
				f.Reels("etalonnage.table_force", &p.lutStrength, 1);
				Entier32(f, "etalonnage.table_taille", p.lutSize);
				f.Reels("exposition.automatique", &p.autoExposureStrength, 1);
				f.Reels("exposition.cle", &p.autoExposureKey, 1);
				f.Reels("exposition.vitesse", &p.autoExposureSpeed, 1);
				f.Reels("exposition.luminance_min", &p.autoExposureMinLuma, 1);
				f.Reels("exposition.luminance_max", &p.autoExposureMaxLuma, 1);
				f.Reels("exposition.min", &p.autoExposureMinExp, 1);
				f.Reels("exposition.max", &p.autoExposureMaxExp, 1);
				f.Reels("exposition.tolerance", &p.autoExposureToleranceIL, 1);
				f.Reels("exposition.arret", &p.autoExposureArretIL, 1);
				f.Oui("reflets_ecran.actifs", p.ssr);
				f.Oui("reflets_ecran.basculables", p.ssrBasculable);
				f.Oui("vignette.active", p.vignette);
				f.Reels("vignette.force", &p.vignetteIntens, 1);
				f.Oui("grain.actif", p.filmGrain);
				f.Reels("grain.force", &p.filmGrainStr, 1);
				f.Reels("nettete", &p.nettete, 1);
				f.Reels("exposition_locale.force", &d.expoLocaleForce, 1);
				f.Reels("exposition_locale.hautes", &d.expoLocaleHautes, 1);
				f.Reels("exposition_locale.ombres", &d.expoLocaleOmbres, 1);
				f.Oui("matieres.reflet_f0", d.refletF0);
				f.Oui("matieres.table_du_traceur", d.tableBrdfTraceur);
			}

			struct Ecrivain {
					NkString texte;
					void Reels(const char *nom, float32 *v, int32 n) {
						char l[240];
						int32 k = NkSnprintf(l, sizeof(l), "%s", nom);
						for (int32 i = 0; i < n; ++i)
							k += NkSnprintf(l + k, sizeof(l) - (usize)k, " %.9f", (double)v[i]);
						for (int32 i = 0; i < n; ++i)
							k += NkSnprintf(l + k, sizeof(l) - (usize)k, "%s%08x", i ? " " : " [", BitsDe(v[i]));
						(void)NkSnprintf(l + k, sizeof(l) - (usize)k, "]\n");
						texte += l;
					}
					void Entier(const char *nom, int32 &v) {
						char l[120];
						(void)NkSnprintf(l, sizeof(l), "%s %d\n", nom, (int)v);
						texte += l;
					}
					void Oui(const char *nom, bool &v) {
						int32 e = v ? 1 : 0;
						Entier(nom, e);
					}
			};
			/// une ligne du fichier : le nom, trois nombres au plus, leurs bits s'ils y sont
			struct Ligne {
					char nom[48] = {0};
					float32 v[3] = {0.f, 0.f, 0.f};
					uint32 bits[3] = {0u, 0u, 0u};
					int32 n = 0, nBits = 0;
					bool prise = false;
			};
			struct Lecteur {
					NkVector<Ligne> lignes;
					int32 posees = 0;
					Ligne *Trouver(const char *nom) {
						for (usize i = 0; i < lignes.Size(); ++i) {
							const char *a = lignes[i].nom, *b = nom;
							while (*a && *a == *b)
								++a, ++b;
							if (*a == 0 && *b == 0)
								return &lignes[i];
						}
						return nullptr;
					}
					void Reels(const char *nom, float32 *v, int32 n) {
						Ligne *l = Trouver(nom);
						if (!l || l->n < n)
							return; // absente ou incomplete : la valeur par defaut
						l->prise = true;
						++posees;
						for (int32 i = 0; i < n; ++i) {
							const float32 exact = ReelDe(l->bits[i]);
							const float32 tol = 1e-5f * math::NkAbs(l->v[i]) + 1e-8f;
							// la valeur changee a la main l'emporte sur les bits d'avant
							v[i] = (l->nBits == n && (Mute("main") || math::NkAbs(exact - l->v[i]) <= tol)) ? exact : l->v[i];
						}
					}
					void Entier(const char *nom, int32 &v) {
						Ligne *l = Trouver(nom);
						if (!l || l->n < 1)
							return;
						l->prise = true;
						++posees;
						v = (int32)(l->v[0] < 0.f ? l->v[0] - 0.5f : l->v[0] + 0.5f);
					}
					void Oui(const char *nom, bool &v) {
						int32 e = v ? 1 : 0;
						Entier(nom, e);
						v = e != 0;
					}
			};
			/// la comparaison : `a` se deroule, puis `b` contre lui
			struct Releveur {
					NkVector<uint32> bits;
					void Reels(const char *, float32 *v, int32 n) {
						for (int32 i = 0; i < n; ++i)
							bits.PushBack(BitsDe(v[i]));
					}
					void Entier(const char *, int32 &v) {
						bits.PushBack((uint32)v);
					}
					void Oui(const char *, bool &v) {
						bits.PushBack(v ? 1u : 0u);
					}
			};
			/// le banc : une valeur differente du defaut dans CHAQUE champ
			struct Brouilleur {
					int32 k = 0;
					void Reels(const char *, float32 *v, int32 n) {
						for (int32 i = 0; i < n; ++i)
							v[i] = 0.1234567f + 0.0371f * (float32)(++k);
					}
					void Entier(const char *, int32 &v) {
						++k;
						v = v == 1 ? 2 : 1;
					}
					void Oui(const char *, bool &v) {
						++k;
						v = !v;
					}
			};

			void LireLignes(const NkString &t, Lecteur &r) {
				const char *p = t.CStr();
				while (*p) {
					Ligne l;
					usize k = 0;
					while (*p == ' ' || *p == '\t')
						++p;
					if (*p != '#')
						while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
							if (k + 1 < sizeof(l.nom))
								l.nom[k++] = *p;
							++p;
						}
					bool bits = false;
					while (k && *p && *p != '\n' && *p != '#') {
						if (*p == ' ' || *p == '\t' || *p == '\r' || *p == ']') {
							++p;
							continue;
						}
						if (*p == '[') {
							bits = true;
							++p;
							continue;
						}
						if (bits) {
							uint32 u = 0;
							int32 c = 0;
							for (;; ++p, ++c) {
								const char q = *p;
								const int32 h = q >= '0' && q <= '9' ? q - '0' : (q >= 'a' && q <= 'f' ? q - 'a' + 10 : -1);
								if (h < 0)
									break;
								u = (u << 4) | (uint32)h;
							}
							if (c != 8)
								break;
							if (l.nBits < 3)
								l.bits[l.nBits++] = u;
							continue;
						}
						char mot[40];
						usize m = 0;
						while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && *p != '[') {
							if (m + 1 < sizeof(mot))
								mot[m++] = *p;
							++p;
						}
						mot[m] = 0;
						float32 v = 0.f;
						if (l.n < 3 && NkLireReelSigne(mot, v))
							l.v[l.n++] = v;
					}
					while (*p && *p != '\n')
						++p;
					if (*p)
						++p;
					if (k)
						r.lignes.PushBack(l);
				}
			}
			constexpr const char *kEntete = "nkimage 1";
			bool MemeDebut(const char *t, const char *d) {
				while (*d)
					if (*t++ != *d++)
						return false;
				return true;
			}
		} // namespace

		// La vue de NKCraft a sa creation (Viewport/NkDemo3D.cpp, HostInit) ; les raisons de chaque choix y sont ecrites.
		NkRendererConfig NkRrImageConfig(graphics::NkGraphicsApi api, uint32 largeur, uint32 hauteur) {
			NkRendererConfig cfg = NkRendererConfig::ForGame(api, largeur, hauteur);
			cfg.shadow.cascadeCount = 1;
			cfg.Enable(NK_SubsystemFlags_Offscreen);
			cfg.postProcess.ssao = false;
			cfg.postProcess.ssaoCentreTexel = true;
			// (22/12/2026, rendu-tr-socle-31) l'ombre de contact sous les objets poses (NkPostConfig::contact) : la SSAO a petit
			// rayon, la SSAO restant eteinte ; NK_OMBRE_CONTACT=0 : l'avant, au bit
			cfg.postProcess.contact = true;
			cfg.postProcess.bloom = false;
			cfg.postProcess.taa = true;
			cfg.postProcess.ssrBasculable = true;
			return cfg;
		}

		NkRrReglagesImage::NkRrReglagesImage() {
			// la meme valeur par defaut des deux cotes : celle de la configuration commune
			post = NkRrImageConfig(graphics::NkGraphicsApi::NK_GFX_API_VULKAN, 16u, 16u).postProcess;
		}

		void NkRrImageBorner(NkRrReglagesImage &d) {
			if (Mute("bornes"))
				return;
			NkPostConfig &p = d.post;
			p.exposure = Borne(p.exposure, 0.01f, 16.f);
			// le seuil du halo est en fraction du blanc affiche : 1 = seules les sources plus claires que le blanc
			p.bloomThreshold = Borne(p.bloomThreshold, 0.f, 16.f);
			p.bloomStrength = Borne(p.bloomStrength, 0.f, 8.f);
			p.bloomRayonTraceur = p.bloomRayonTraceur > 0.f ? (p.bloomRayonTraceur > 0.25f ? 0.25f : p.bloomRayonTraceur) : 0.f;
			// sous 5 cm, le disque d'ecran de l'occlusion tombe sous le texel : du bruit
			p.ssaoRadius = Borne(p.ssaoRadius, 0.05f, 10.f);
			p.ssaoIntensity = Borne(p.ssaoIntensity, 0.f, 4.f);
			p.contactRayon = Borne(p.contactRayon, 0.05f, 1.f); // (rendu-tr-socle-31) une ombre de CONTACT : un metre au plus
			p.contactBiais = Borne(p.contactBiais, 0.f, 0.2f);
			p.contactForce = Borne(p.contactForce, 0.f, 8.f);
			p.vignetteIntens = Borne(p.vignetteIntens, 0.f, 1.f);
			p.autoExposureStrength = Borne(p.autoExposureStrength, 0.f, 1.f);
			p.autoExposureKey = Borne(p.autoExposureKey, 0.01f, 1.f);
			p.autoExposureSpeed = Borne(p.autoExposureSpeed, 0.f, 20.f);
			p.autoExposureMinExp = p.autoExposureMinExp < 1e-5f ? 1e-5f : p.autoExposureMinExp;
			p.autoExposureMaxExp = p.autoExposureMaxExp < p.autoExposureMinExp ? p.autoExposureMinExp : p.autoExposureMaxExp;
			d.ombres.biaisNormal = Borne(d.ombres.biaisNormal, 0.f, 8.f);
			d.ombres.biaisPente = Borne(d.ombres.biaisPente, 0.f, 0.05f);
			d.ombres.douceur = Borne(d.ombres.douceur, 0.f, 0.05f);
			d.ombres.qualite = d.ombres.qualite < 0 ? 0 : (d.ombres.qualite > 4 ? 4 : d.ombres.qualite);
			d.ombres.cascades = d.ombres.cascades < 1u ? 1u : (d.ombres.cascades > 4u ? 4u : d.ombres.cascades);
			d.iblForce = Borne(d.iblForce, 0.f, 2.f);
			d.cielForce = Borne(d.cielForce, 0.f, 10.f);
			d.ciel.turbidity = Borne(d.ciel.turbidity, 1.f, 10.f);
			d.ciel.sunIntensity = Borne(d.ciel.sunIntensity, 0.f, 200.f);
			d.ciel.echelleStockage = d.ciel.echelleStockage > 0.f ? d.ciel.echelleStockage : 1.f;
		}

		bool NkRrImageAppliquer(NkRenderer *r, const NkRrReglagesImage &demandee, uint32 parts) {
			if (!r)
				return false;
			NkRrReglagesImage d = demandee;
			NkRrImageBorner(d);
			NkRender3D *r3 = r->GetRender3D();
			if (parts & NK_RrPartImage_Post)
				r->SetPostConfig(d.post);
			if (parts & NK_RrPartImage_Ombres)
				if (auto *sh = r->GetShadow()) {
					auto &c = sh->GetConfig();
					c.normalBias = d.ombres.biaisNormal;
					c.shadowBias = d.ombres.biaisPente;
					c.softness = d.ombres.douceur;
					c.quality = (NkVSMShadowQuality)d.ombres.qualite;
					c.numCascades = d.ombres.cascades;
					c.cascadeBaseTile = d.ombres.tuile;
					c.autoFitDirectional = d.ombres.ajusteeAuxPorteurs;
					c.autoFitSerre = d.ombres.ajustementSerre;
					c.autoFitBornes = d.ombres.bornes;
					if (d.ombres.bornes) {
						c.autoFitMin = {d.ombres.mn[0], d.ombres.mn[1], d.ombres.mn[2]};
						c.autoFitMax = {d.ombres.mx[0], d.ombres.mx[1], d.ombres.mx[2]};
					}
				}
			if ((parts & NK_RrPartImage_Ambiance) && r3) {
				r3->SetIBLUseEnv(d.ibl);
				r3->SetIBLColor({d.iblTeinte[0], d.iblTeinte[1], d.iblTeinte[2]});
				r3->SetIBLStrength(d.iblForce);
				if (r3->IsSkyboxEnabled() != d.cielVisible)
					r3->SetSkyboxEnabled(d.cielVisible);
				r3->SetSkyIntensity(d.cielForce);
			}
			if ((parts & NK_RrPartImage_Matieres) && r3) {
				r3->SetPoidsRefletF0(d.refletF0);
				r3->SetTableBrdfTraceur(d.tableBrdfTraceur);
			}
			if (parts & NK_RrPartImage_Expo_Locale)
				if (auto *pp = r->GetPostProcess()) {
					if (d.expoLocaleForce >= 0.f)
						pp->SetExpositionLocaleForce(d.expoLocaleForce);
					else
						pp->SetExpositionLocale(d.expoLocaleHautes, d.expoLocaleOmbres);
				}
			if (parts & NK_RrPartImage_Fond)
				r->SetBackgroundColor({d.fond[0], d.fond[1], d.fond[2], 1.f});
			if (parts & NK_RrPartImage_Ciel) {
				if (r3)
					{
						NkSkyParams vu = d.ciel; // le ciel dessine : l'echelle de stockage ne vaut que pour les cubes
						vu.echelleStockage = 1.f;
						r3->SetSkyParams(vu);
					}
				return NkRrImageCuireCiel(r, d.ciel);
			}
			return true;
		}

		void NkRrImageLire(NkRenderer *r, NkRrReglagesImage &d) {
			if (!r)
				return;
			d.post = r->GetConfig().postProcess;
			if (auto *sh = r->GetShadow()) {
				const auto &c = sh->GetConfig();
				d.ombres.biaisNormal = c.normalBias;
				d.ombres.biaisPente = c.shadowBias;
				d.ombres.douceur = c.softness;
				d.ombres.qualite = (int32)c.quality;
				d.ombres.cascades = c.numCascades;
				d.ombres.tuile = c.cascadeBaseTile;
				d.ombres.ajusteeAuxPorteurs = c.autoFitDirectional;
				d.ombres.ajustementSerre = c.autoFitSerre;
				d.ombres.bornes = c.autoFitBornes;
				const NkVec3f mn = c.autoFitMin, mx = c.autoFitMax;
				d.ombres.mn[0] = mn.x, d.ombres.mn[1] = mn.y, d.ombres.mn[2] = mn.z;
				d.ombres.mx[0] = mx.x, d.ombres.mx[1] = mx.y, d.ombres.mx[2] = mx.z;
			}
			if (NkRender3D *r3 = r->GetRender3D()) {
				d.ibl = r3->GetIBLUseEnv();
				d.iblForce = r3->GetIBLStrength();
				const NkVec3f t = r3->GetIBLColor();
				d.iblTeinte[0] = t.x, d.iblTeinte[1] = t.y, d.iblTeinte[2] = t.z;
				d.cielVisible = r3->IsSkyboxEnabled();
				d.cielForce = r3->GetSkyIntensity();
			}
		}

		NkSkyParams NkRrImageCielCuit(const NkSkyParams &c) {
			if (Mute("cuit"))
				return c;
			// ce que NKCraft donnait a la cuisson (Demo3DHostApplySky) ; le reste garde le defaut de NkSkyParams
			NkSkyParams s;
			s.model = c.model;
			s.skyTop = c.skyTop;
			s.horizon = c.horizon;
			s.ground = c.ground;
			s.solEclaire = c.solEclaire;
			s.solEclairementSoleil = c.solEclairementSoleil;
			s.sunDirection = c.sunDirection;
			s.turbidity = c.turbidity;
			s.sunDisc = c.sunDisc;
			s.sunIntensity = c.sunIntensity;
			s.sunColor = c.sunColor;
			s.clouds = c.clouds;
			s.cloudCoverage = c.cloudCoverage;
			s.cloudDensity = c.cloudDensity;
			s.cloudScale = c.cloudScale;
			s.cloudColor = c.cloudColor;
			s.echelleStockage = c.echelleStockage;
			return s;
		}
		bool NkRrImageCuireCiel(NkRenderer *r, const NkSkyParams &ciel) {
			NkEnvironmentSystem *env = r ? r->GetEnvironment() : nullptr;
			if (!env)
				return false;
			env->LoadProceduralEx(NkRrImageCielCuit(ciel));
			// les cubes viennent d'etre recrees : sans ceci, les descripteurs lisent encore les anciens
			if (NkRender3D *r3 = r->GetRender3D())
				r3->RefreshEnvironmentBindings();
			return true;
		}

		bool NkRrImageSoleil(const NkRrReglagesImage &d, NkLightDesc &sortie) {
			if (!d.soleilEclaire && !Mute("soleil"))
				return false;
			sortie = NkLightDesc{};
			sortie.type = NkLightType::NK_LightType_Directional;
			sortie.direction = d.ciel.sunDirection;
			sortie.color = d.ciel.sunColor;
			sortie.intensity = d.ciel.sunIntensity; // la meme echelle que le ciel : une seule unite pour les soleils
			sortie.attenuationMode = 1;
			sortie.castShadow = true;
			return true;
		}
		void NkRrImageBrume(const NkRrReglagesImage &d, NkSceneContext &ctx) {
			ctx.fogEnabled = d.brume.active;
			ctx.fogColor = {d.brume.couleur[0], d.brume.couleur[1], d.brume.couleur[2]};
			ctx.fogDensity = d.brume.densite;
			ctx.fogStart = d.brume.debut;
			ctx.fogEnd = d.brume.fin;
			ctx.fogHeightBase = d.brume.base;
			ctx.fogThickness = d.brume.epaisseur;
			ctx.fogWind = d.brume.souffle;
			ctx.fogWindSpeed = d.brume.vitesse;
		}

		void NkRrImageNiveau(NkRrReglagesImage &d, NkRrNiveauImage n) {
			if (n == NkRrNiveauImage::NK_RrNiveauImage_Complet && !Mute("niveau"))
				return;
			d.post.ssao = false;
			d.post.ssr = false;
			d.ombres.tuile = d.ombres.tuile > 1024u ? 1024u : d.ombres.tuile;
			if (n != NkRrNiveauImage::NK_RrNiveauImage_Telephone)
				return;
			d.post.bloom = false;
			d.post.contact = false; // (rendu-tr-socle-31) la passe de l'ombre de contact coute celle de la SSAO
			d.post.taa = false;
			d.post.fxaa = true;
			d.ombres.qualite = d.ombres.qualite > 2 ? 2 : d.ombres.qualite;
		}

		void NkRrImageChemin(const char *cheminScene, char *dst, usize cap) {
			if (!dst || !cap)
				return;
			dst[0] = 0;
			if (!cheminScene || !cheminScene[0])
				return;
			usize fin = 0, point = 0;
			for (; cheminScene[fin]; ++fin) {
				if (cheminScene[fin] == '.')
					point = fin;
				else if (cheminScene[fin] == '/' || cheminScene[fin] == '\\')
					point = 0;
			}
			(void)NkSnprintf(dst, cap, "%.*s.nkimage", (int)(point ? point : fin), cheminScene);
		}
		bool NkRrImageEcrire(const char *chemin, const NkRrReglagesImage &d) {
			if (!chemin || !chemin[0])
				return false;
			Ecrivain e;
			e.texte = kEntete;
			e.texte += "\n# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\n"
					   "# Les reglages d'image de la scene, communs a NKCraft et a Noge (NKRenderer, NkReglagesImage.h).\n"
					   "# Une ligne absente garde le defaut commun ; une valeur changee a la main l'emporte sur ses bits.\n";
			NkRrReglagesImage copie = d;
			ChampsImage(copie, e);
			return NkFile::WriteAllText(chemin, e.texte.CStr());
		}
		bool NkRrImageLireFichier(const char *chemin, NkRrReglagesImage &d, NkRrBilanImage *b) {
			if (b)
				*b = NkRrBilanImage{};
			if (!chemin || !chemin[0] || !NkFile::Exists(chemin))
				return false;
			const NkString t = NkFile::ReadAllText(chemin);
			if (!MemeDebut(t.CStr(), kEntete))
				return false; // un autre fichier : rien n'est pose
			Lecteur r;
			LireLignes(t, r);
			if (!Mute("defaut"))
				d = NkRrReglagesImage{}; // une valeur absente = le defaut commun, jamais celle d'avant
			ChampsImage(d, r);
			if (b) {
				b->lue = true;
				b->posees = r.posees;
				for (usize i = 1; i < r.lignes.Size(); ++i) // la premiere ligne est l'en-tete
					b->inconnues += r.lignes[i].prise ? 0 : 1;
			}
			return true;
		}
		int32 NkRrImageEcarts(const NkRrReglagesImage &a, const NkRrReglagesImage &b, int32 *total) {
			NkRrReglagesImage x = a, y = b;
			Releveur ra, rb;
			ChampsImage(x, ra);
			ChampsImage(y, rb);
			int32 n = 0;
			for (usize i = 0; i < ra.bits.Size(); ++i)
				n += ra.bits[i] != rb.bits[i] ? 1 : 0;
			if (total)
				*total = (int32)ra.bits.Size();
			return n;
		}

		// ── LE BANC ──────────────────────────────────────────────────────────────────────────────────────────────
		int32 NkRrBancReglagesImage(const char *dossier) {
			int32 echecs = 0;
			auto verdict = [&](const char *quoi, bool ok) {
				NkPrintfOutput("[reglages-image] %s : %s\n", ok ? "VERT " : "ROUGE", quoi);
				echecs += ok ? 0 : 1;
			};
			char f[512], l[256];
			(void)NkSnprintf(f, sizeof(f), "%s/banc.nkimage", dossier && dossier[0] ? dossier : ".");
			const NkRrReglagesImage defaut;
			NkRrReglagesImage a, b;
			Brouilleur br;
			ChampsImage(a, br);
			int32 total = 0;
			const int32 changes = NkRrImageEcarts(a, defaut, &total);
			(void)NkSnprintf(l, sizeof(l), "temoin : le banc change chaque valeur (%d sur %d)", (int)changes, (int)total);
			verdict(l, changes == total && total > 120);
			NkRrReglagesImage ecrite = a;
			if (Mute("champ"))
				ecrite.post.autoExposureKey = defaut.post.autoExposureKey;
			NkRrBilanImage bi;
			const bool lu = NkRrImageEcrire(f, ecrite) && NkRrImageLireFichier(f, b, &bi);
			(void)NkSnprintf(l, sizeof(l), "ecrite puis relue : %d valeur(s) differente(s) au bit, %d ligne(s) inconnue(s)",
							 (int)NkRrImageEcarts(a, b), (int)bi.inconnues);
			verdict(l, lu && NkRrImageEcarts(a, b) == 0 && bi.inconnues == 0);

			// une valeur absente = le defaut commun, meme si la description lue etait deja remplie
			bool ok = NkFile::WriteAllText(f, "nkimage 1\nimage.exposition 0.75\nreglage.inconnu 3\n");
			b = a;
			ok = ok && NkRrImageLireFichier(f, b, &bi);
			(void)NkSnprintf(l, sizeof(l), "un fichier d'une valeur : %d valeur(s) hors du defaut (1 attendue), %d inconnue (1)",
							 (int)NkRrImageEcarts(b, defaut), (int)bi.inconnues);
			verdict(l, ok && b.post.exposure == 0.75f && NkRrImageEcarts(b, defaut) == 1 && bi.inconnues == 1);

			// la valeur changee a la main l'emporte sur les bits d'avant (3f800000 = 1)
			ok = NkFile::WriteAllText(f, "nkimage 1\nambiance.force 0.500000000 [3f800000]\n");
			ok = ok && NkRrImageLireFichier(f, b);
			verdict("une valeur changee a la main l'emporte sur ses bits", ok && b.iblForce == 0.5f);

			ok = NkFile::WriteAllText(f, "autre chose\nimage.exposition 0.75\n");
			b = a;
			verdict("un fichier etranger est refuse, rien n'est pose", ok && !NkRrImageLireFichier(f, b) && NkRrImageEcarts(a, b) == 0);

			NkRrReglagesImage h = defaut;
			h.post.exposure = 99.f;
			h.post.ssaoRadius = 0.f;
			h.iblForce = -1.f;
			h.ombres.qualite = 9;
			h.ciel.sunIntensity = 900.f;
			NkRrImageBorner(h);
			verdict("les bornes (exposition 16, occlusion 5 cm, ambiance 0, ombres 4, soleil 200)",
					h.post.exposure == 16.f && h.post.ssaoRadius == 0.05f && h.iblForce == 0.f && h.ombres.qualite == 4 &&
						h.ciel.sunIntensity == 200.f);
			NkRrReglagesImage bd = defaut;
			NkRrImageBorner(bd);
			verdict("les bornes ne changent pas le defaut", NkRrImageEcarts(bd, defaut) == 0);

			NkRrReglagesImage n0 = a, n2 = defaut;
			n0.ombres.tuile = 2048u; // (le brouilleur pose 1) : une tuile qu'un niveau reduit
			const NkRrReglagesImage n0Avant = n0;
			NkRrImageNiveau(n0, NkRrNiveauImage::NK_RrNiveauImage_Complet);
			n2.post.bloom = n2.post.ssao = true;
			n2.ombres.tuile = 2048u;
			const NkRrReglagesImage n2Avant = n2;
			NkRrImageNiveau(n2, NkRrNiveauImage::NK_RrNiveauImage_Telephone);
			(void)NkSnprintf(l, sizeof(l), "le niveau complet ne change rien (%d) ; le telephone reduit la meme description (%d valeurs)",
							 (int)NkRrImageEcarts(n0, n0Avant), (int)NkRrImageEcarts(n2, n2Avant));
			verdict(l, NkRrImageEcarts(n0, n0Avant) == 0 && !n2.post.bloom && !n2.post.ssao && !n2.post.taa && n2.post.fxaa &&
						   n2.ombres.tuile == 1024u && n2.ombres.qualite == 2);

			NkLightDesc s;
			NkRrReglagesImage so = defaut;
			const bool eteint = !NkRrImageSoleil(so, s);
			so.soleilEclaire = true;
			so.ciel.sunIntensity = 40.f;
			const bool allume = NkRrImageSoleil(so, s);
			verdict("le soleil du ciel : aucune lumiere s'il n'eclaire pas, sinon la directionnelle a sa force",
					eteint && allume && s.type == NkLightType::NK_LightType_Directional && s.intensity == 40.f &&
						s.direction.x == so.ciel.sunDirection.x && s.castShadow);

			const NkSkyParams cu = NkRrImageCielCuit(a.ciel), vide;
			verdict("le ciel cuit garde le soleil et son echelle, sans lune ni etoiles",
					cu.sunIntensity == a.ciel.sunIntensity && cu.echelleStockage == a.ciel.echelleStockage && cu.moonCount == vide.moonCount &&
						cu.starIntensity == vide.starIntensity && cu.cloudSpeed == vide.cloudSpeed);

			char c1[64], c2[64];
			NkRrImageChemin("E:/a.b/piece.nkscene", c1, sizeof(c1));
			NkRrImageChemin("E:/a.b/piece", c2, sizeof(c2));
			verdict("le chemin : piece.nkscene donne piece.nkimage",
					NkString(c1) == NkString("E:/a.b/piece.nkimage") && NkString(c2) == NkString(c1));
			(void)NkFile::Delete(f);
			NkPrintfOutput("[reglages-image] %s (%d echec(s))\n", echecs == 0 ? "BANC VERT" : "BANC ROUGE", (int)echecs);
			return echecs;
		}
	} // namespace renderer
} // namespace nkentseu
