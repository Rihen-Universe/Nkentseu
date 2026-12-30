/**
 * @file NkImageSettings.cpp
 * @brief (21/12/2026) Les reglages d'image, une seule description : voir NkImageSettings.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Realistic/NkImageSettings.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"
#include "NKRenderer/Tools/PostProcess/NkPostProcessStack.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			/// NK_IMAGE_COMMUNE_MUTATION=<etape> : la contre-epreuve du banc
			bool Mute(const char *step) {
				const char *m = env::GetEnvVar("NK_IMAGE_COMMUNE_MUTATION");
				if (!m)
					return false;
				usize i = 0;
				for (; m[i] && m[i] == step[i]; ++i) {
				}
				return m[i] == 0 && step[i] == 0;
			}

			float32 Bound(float32 v, float32 bas, float32 top) {
				return v < bas ? bas : (v > top ? top : v);
			}

			uint32 BitsDe(float32 f) {
				union {
						float32 f;
						uint32 u;
				} x;

				x.f = f;
				return x.u;
			}

			float32 RealOf(uint32 u) {
				union {
						float32 f;
						uint32 u;
				} x;

				x.u = u;
				return x.f;
			}

			// ── TOUS LES CHAMPS, UNE SEULE LISTE : l'ecriture, la lecture, la comparaison et le banc la parcourent.
			// Un champ ajoute a l'une des structures du moteur : l'ajouter ici (les deux tailles ci-dessous le
			// rappellent). static_assert(sizeof(NkPostConfig) == 164u, ...) avant la SSAO du chemin temps reel (+
			// contact et ses trois reels : 180)
			static_assert(sizeof(NkPostConfig) == 180u,
						  "NkPostConfig a change : ajouter le champ a ChampsImage, puis cette taille");
			static_assert(sizeof(NkSkyParams) == 224u,
						  "NkSkyParams a change : ajouter le champ a ChampsImage, puis cette taille");

			template <typename F, typename E> void Enumere(F &f, const char *name, E &e) {
				int32 v = (int32)e;
				f.Integer(name, v);
				e = (E)v;
			}

			template <typename F> void Integer32(F &f, const char *name, uint32 &u) {
				int32 v = (int32)u;
				f.Integer(name, v);
				u = (uint32)(v < 0 ? 0 : v);
			}

			template <typename F> void ImageFields(NkRrImageSettings &d, F &f) {
				NkSkyParams &c = d.ciel;
				Enumere(f, "ciel.modele", c.model);
				f.Floats("ciel.haut", &c.skyTop.x, 3);
				f.Floats("ciel.horizon", &c.horizon.x, 3);
				f.Floats("ciel.sol", &c.ground.x, 3);
				f.Floats("ciel.soleil_direction", &c.sunDirection.x, 3);
				f.Floats("ciel.trouble", &c.turbidity, 1);
				f.Yes("ciel.disque_du_soleil", c.sunDisc);
				f.Floats("ciel.soleil_force", &c.sunIntensity, 1);
				f.Floats("ciel.soleil_couleur", &c.sunColor.x, 3);
				f.Yes("ciel.nuages", c.clouds);
				f.Floats("ciel.nuages_couverture", &c.cloudCoverage, 1);
				f.Floats("ciel.nuages_densite", &c.cloudDensity, 1);
				f.Floats("ciel.nuages_echelle", &c.cloudScale, 1);
				f.Floats("ciel.nuages_couleur", &c.cloudColor.x, 3);
				f.Floats("ciel.nuages_vitesse", &c.cloudSpeed, 1);
				f.Floats("ciel.etoiles", &c.starIntensity, 1);
				f.Floats("ciel.etoiles_densite", &c.starDensity, 1);
				f.Floats("ciel.etoile_temperature", &c.alienTempK, 1);
				f.Floats("ciel.echelle_stockage", &c.storageScale, 1);
				f.Yes("ciel.sol_eclaire", c.solEclaire);
				f.Floats("ciel.sol_eclairement_soleil", &c.solEclairementSoleil, 1);
				f.Floats("ciel.rotation", &c.starRotation, 1);
				f.Floats("ciel.etoiles_filantes", &c.shootingRate, 1);
				f.Integer("ciel.lunes", c.moonCount);
				static const char *const kLune[NkSkyParams::kMaxMoons][6] = {
					{"lune1.direction", "lune1.taille", "lune1.couleur", "lune1.eclat", "lune1.phase_manuelle",
					 "lune1.phase"},
					{"lune2.direction", "lune2.taille", "lune2.couleur", "lune2.eclat", "lune2.phase_manuelle",
					 "lune2.phase"}};
				for (int32 m = 0; m < NkSkyParams::kMaxMoons; ++m) {
					f.Floats(kLune[m][0], &c.moons[m].direction.x, 3);
					f.Floats(kLune[m][1], &c.moons[m].angularSize, 1);
					f.Floats(kLune[m][2], &c.moons[m].color.x, 3);
					f.Floats(kLune[m][3], &c.moons[m].brightness, 1);
					f.Yes(kLune[m][4], c.moons[m].manualPhase);
					f.Floats(kLune[m][5], &c.moons[m].phase, 1);
				}
				f.Yes("ciel.visible", d.cielVisible);
				f.Floats("ciel.force", &d.cielForce, 1);
				f.Floats("fond", d.background, 3);
				f.Yes("soleil.eclaire", d.soleilEclaire);
				f.Yes("ambiance.du_ciel", d.ibl);
				f.Floats("ambiance.force", &d.iblForce, 1);
				f.Floats("ambiance.teinte", d.iblTint, 3);
				f.Floats("ombres.biais_normal", &d.shadows.biaisNormal, 1);
				f.Floats("ombres.biais_pente", &d.shadows.biaisPente, 1);
				f.Floats("ombres.douceur", &d.shadows.douceur, 1);
				f.Integer("ombres.qualite", d.shadows.quality);
				Integer32(f, "ombres.cascades", d.shadows.cascades);
				Integer32(f, "ombres.tuile", d.shadows.tile);
				f.Yes("ombres.ajustee_aux_porteurs", d.shadows.fittedToCasters);
				f.Yes("ombres.ajustement_serre", d.shadows.tightFit);
				f.Yes("ombres.bornes", d.shadows.bornes);
				f.Floats("ombres.bornes_min", d.shadows.mn, 3);
				f.Floats("ombres.bornes_max", d.shadows.mx, 3);
				f.Yes("brume.active", d.brume.active);
				f.Floats("brume.couleur", d.brume.color, 3);
				f.Floats("brume.densite", &d.brume.density, 1);
				f.Floats("brume.debut", &d.brume.begin, 1);
				f.Floats("brume.fin", &d.brume.end, 1);
				f.Floats("brume.base", &d.brume.base, 1);
				f.Floats("brume.epaisseur", &d.brume.thickness, 1);
				f.Floats("brume.souffle", &d.brume.souffle, 1);
				f.Floats("brume.vitesse", &d.brume.speed, 1);
				NkPostConfig &p = d.post;
				f.Yes("image.rendu_des_tons", p.toneMapping);
				f.Yes("image.aces", p.aces);
				f.Floats("image.exposition", &p.exposure, 1);
				f.Floats("image.gamma", &p.gamma, 1);
				f.Floats("image.plafond_hdr", &p.hdrSafetyClamp, 1);
				f.Yes("halo.actif", p.bloom);
				f.Floats("halo.seuil", &p.bloomThreshold, 1);
				f.Floats("halo.force", &p.bloomStrength, 1);
				Integer32(f, "halo.passes", p.bloomPasses);
				f.Floats("halo.rayon_traceur", &p.tracerBloomRadius, 1);
				f.Yes("occlusion.active", p.ssao);
				f.Floats("occlusion.rayon", &p.ssaoRadius, 1);
				f.Floats("occlusion.biais", &p.ssaoBias, 1);
				f.Floats("occlusion.force", &p.ssaoIntensity, 1);
				Integer32(f, "occlusion.echantillons", p.ssaoSamples);
				f.Yes("occlusion.centre_texel", p.ssaoCenterTexel);
				f.Yes("occlusion.hbao", p.hbao);
				// (22/12/2026) l'ombre de contact (NkPostConfig::contact) ; absente du fichier : le defaut commun
				f.Yes("occlusion.contact", p.contact);
				f.Floats("occlusion.contact_rayon", &p.contactRadius, 1);
				f.Floats("occlusion.contact_biais", &p.contactBiais, 1);
				f.Floats("occlusion.contact_force", &p.contactForce, 1);
				f.Yes("champ.actif", p.dof);
				f.Floats("champ.distance", &p.dofFocusDist, 1);
				f.Floats("champ.ouverture", &p.dofAperture, 1);
				f.Yes("flou.actif", p.motionBlur);
				f.Floats("flou.obturateur", &p.motionBlurShutter, 1);
				f.Yes("lissage.fxaa", p.fxaa);
				f.Yes("lissage.taa", p.taa);
				f.Integer("lissage.taa_variantes", p.taaVariants);
				f.Yes("etalonnage.actif", p.colorGrading);
				f.Floats("etalonnage.contraste", &p.contrast, 1);
				f.Floats("etalonnage.saturation", &p.saturation, 1);
				Enumere(f, "etalonnage.style", p.renderLook);
				Enumere(f, "etalonnage.courbe", p.curve);
				f.Floats("etalonnage.table_force", &p.lutStrength, 1);
				Integer32(f, "etalonnage.table_taille", p.lutSize);
				f.Floats("exposition.automatique", &p.autoExposureStrength, 1);
				f.Floats("exposition.cle", &p.autoExposureKey, 1);
				f.Floats("exposition.vitesse", &p.autoExposureSpeed, 1);
				f.Floats("exposition.luminance_min", &p.autoExposureMinLuma, 1);
				f.Floats("exposition.luminance_max", &p.autoExposureMaxLuma, 1);
				f.Floats("exposition.min", &p.autoExposureMinExp, 1);
				f.Floats("exposition.max", &p.autoExposureMaxExp, 1);
				f.Floats("exposition.tolerance", &p.autoExposureToleranceIL, 1);
				f.Floats("exposition.arret", &p.autoExposureEvStop, 1);
				f.Yes("reflets_ecran.actifs", p.ssr);
				f.Yes("reflets_ecran.basculables", p.ssrBasculable);
				f.Yes("vignette.active", p.vignette);
				f.Floats("vignette.force", &p.vignetteIntensity, 1);
				f.Yes("grain.actif", p.filmGrain);
				f.Floats("grain.force", &p.filmGrainStr, 1);
				f.Floats("nettete", &p.sharpness, 1);
				f.Floats("exposition_locale.force", &d.expoLocaleForce, 1);
				f.Floats("exposition_locale.hautes", &d.expoLocaleHautes, 1);
				f.Floats("exposition_locale.ombres", &d.localExposureShadows, 1);
				f.Yes("matieres.reflet_f0", d.reflectionF0);
				f.Yes("matieres.table_du_traceur", d.tracerBrdfTable);
			}

			struct NkSettingsWriter {
					NkString text;

					void Floats(const char *name, float32 *v, int32 n) {
						char l[240];
						int32 k = NkSnprintf(l, sizeof(l), "%s", name);
						for (int32 i = 0; i < n; ++i)
							k += NkSnprintf(l + k, sizeof(l) - (usize)k, " %.9f", (double)v[i]);
						for (int32 i = 0; i < n; ++i)
							k += NkSnprintf(l + k, sizeof(l) - (usize)k, "%s%08x", i ? " " : " [", BitsDe(v[i]));
						(void)NkSnprintf(l + k, sizeof(l) - (usize)k, "]\n");
						text += l;
					}

					void Integer(const char *name, int32 &v) {
						char l[120];
						(void)NkSnprintf(l, sizeof(l), "%s %d\n", name, (int)v);
						text += l;
					}

					void Yes(const char *name, bool &v) {
						int32 e = v ? 1 : 0;
						Integer(name, e);
					}
			};

			/// une ligne du fichier : le nom, trois nombres au plus, leurs bits s'ils y sont
			struct NkSettingsLine {
					char name[48] = {0};
					float32 v[3] = {0.f, 0.f, 0.f};
					uint32 bits[3] = {0u, 0u, 0u};
					int32 n = 0, nBits = 0;
					bool socket = false;
			};

			struct NkSettingsReader {
					NkVector<NkSettingsLine> lines;
					int32 placedCount = 0;

					NkSettingsLine *Find(const char *name) {
						for (usize i = 0; i < lines.Size(); ++i) {
							const char *a = lines[i].name, *b = name;
							while (*a && *a == *b)
								++a, ++b;
							if (*a == 0 && *b == 0)
								return &lines[i];
						}
						return nullptr;
					}

					void Floats(const char *name, float32 *v, int32 n) {
						NkSettingsLine *l = Find(name);
						if (!l || l->n < n)
							return; // absente ou incomplete : la valeur par defaut
						l->socket = true;
						++placedCount;
						for (int32 i = 0; i < n; ++i) {
							const float32 exact = RealOf(l->bits[i]);
							const float32 tol = 1e-5f * math::NkAbs(l->v[i]) + 1e-8f;
							// la valeur changee a la main l'emporte sur les bits d'avant
							v[i] = (l->nBits == n && (Mute("main") || math::NkAbs(exact - l->v[i]) <= tol)) ? exact
																											: l->v[i];
						}
					}

					void Integer(const char *name, int32 &v) {
						NkSettingsLine *l = Find(name);
						if (!l || l->n < 1)
							return;
						l->socket = true;
						++placedCount;
						v = (int32)(l->v[0] < 0.f ? l->v[0] - 0.5f : l->v[0] + 0.5f);
					}

					void Yes(const char *name, bool &v) {
						int32 e = v ? 1 : 0;
						Integer(name, e);
						v = e != 0;
					}
			};

			/// la comparaison : `a` se deroule, puis `b` contre lui
			struct NkBitCollector {
					NkVector<uint32> bits;

					void Floats(const char *, float32 *v, int32 n) {
						for (int32 i = 0; i < n; ++i)
							bits.PushBack(BitsDe(v[i]));
					}

					void Integer(const char *, int32 &v) {
						bits.PushBack((uint32)v);
					}

					void Yes(const char *, bool &v) {
						bits.PushBack(v ? 1u : 0u);
					}
			};

			/// le banc : une valeur differente du defaut dans CHAQUE champ
			struct NkScrambler {
					int32 k = 0;

					void Floats(const char *, float32 *v, int32 n) {
						for (int32 i = 0; i < n; ++i)
							v[i] = 0.1234567f + 0.0371f * (float32)(++k);
					}

					void Integer(const char *, int32 &v) {
						++k;
						v = v == 1 ? 2 : 1;
					}

					void Yes(const char *, bool &v) {
						++k;
						v = !v;
					}
			};

			void ReadLines(const NkString &t, NkSettingsReader &r) {
				const char *p = t.CStr();
				while (*p) {
					NkSettingsLine l;
					usize k = 0;
					while (*p == ' ' || *p == '\t')
						++p;
					if (*p != '#')
						while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
							if (k + 1 < sizeof(l.name))
								l.name[k++] = *p;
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
								const int32 h =
									q >= '0' && q <= '9' ? q - '0' : (q >= 'a' && q <= 'f' ? q - 'a' + 10 : -1);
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
						char word[40];
						usize m = 0;
						while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && *p != '[') {
							if (m + 1 < sizeof(word))
								word[m++] = *p;
							++p;
						}
						word[m] = 0;
						float32 v = 0.f;
						if (l.n < 3 && NkReadSignedReal(word, v))
							l.v[l.n++] = v;
					}
					while (*p && *p != '\n')
						++p;
					if (*p)
						++p;
					if (k)
						r.lines.PushBack(l);
				}
			}

			constexpr const char *kHeader = "nkimage 1";

			bool SameStart(const char *t, const char *d) {
				while (*d)
					if (*t++ != *d++)
						return false;
				return true;
			}
		} // namespace

		// La vue de NKCraft a sa creation (Viewport/NkDemo3D.cpp, HostInit) ; les raisons de chaque choix y sont
		// ecrites.
		NkRendererConfig NkRrImageConfig(graphics::NkGraphicsApi api, uint32 width, uint32 height) {
			NkRendererConfig cfg = NkRendererConfig::ForGame(api, width, height);
			cfg.shadow.cascadeCount = 1;
			cfg.Enable(NK_SubsystemFlags_Offscreen);
			cfg.postProcess.ssao = false;
			cfg.postProcess.ssaoCenterTexel = true;
			// (22/12/2026) l'ombre de contact sous les objets poses (NkPostConfig::contact) : la SSAO a petit
			// rayon, la SSAO restant eteinte ; NK_OMBRE_CONTACT=0 : l'avant, au bit
			cfg.postProcess.contact = true;
			cfg.postProcess.bloom = false;
			cfg.postProcess.taa = true;
			cfg.postProcess.ssrBasculable = true;
			return cfg;
		}

		NkRrImageSettings::NkRrImageSettings() {
			// la meme valeur par defaut des deux cotes : celle de la configuration commune
			post = NkRrImageConfig(graphics::NkGraphicsApi::NK_GraphicsApi_Vulkan, 16u, 16u).postProcess;
		}

		void NkRrImageClamp(NkRrImageSettings &d) {
			if (Mute("bornes"))
				return;
			NkPostConfig &p = d.post;
			p.exposure = Bound(p.exposure, 0.01f, 16.f);
			// le seuil du halo est en fraction du blanc affiche : 1 = seules les sources plus claires que le blanc
			p.bloomThreshold = Bound(p.bloomThreshold, 0.f, 16.f);
			p.bloomStrength = Bound(p.bloomStrength, 0.f, 8.f);
			p.tracerBloomRadius =
				p.tracerBloomRadius > 0.f ? (p.tracerBloomRadius > 0.25f ? 0.25f : p.tracerBloomRadius) : 0.f;
			// sous 5 cm, le disque d'ecran de l'occlusion tombe sous le texel : du bruit
			p.ssaoRadius = Bound(p.ssaoRadius, 0.05f, 10.f);
			p.ssaoIntensity = Bound(p.ssaoIntensity, 0.f, 4.f);
			p.contactRadius = Bound(p.contactRadius, 0.05f, 1.f); // une ombre de CONTACT : un metre au plus
			p.contactBiais = Bound(p.contactBiais, 0.f, 0.2f);
			p.contactForce = Bound(p.contactForce, 0.f, 8.f);
			p.vignetteIntensity = Bound(p.vignetteIntensity, 0.f, 1.f);
			p.autoExposureStrength = Bound(p.autoExposureStrength, 0.f, 1.f);
			p.autoExposureKey = Bound(p.autoExposureKey, 0.01f, 1.f);
			p.autoExposureSpeed = Bound(p.autoExposureSpeed, 0.f, 20.f);
			p.autoExposureMinExp = p.autoExposureMinExp < 1e-5f ? 1e-5f : p.autoExposureMinExp;
			p.autoExposureMaxExp =
				p.autoExposureMaxExp < p.autoExposureMinExp ? p.autoExposureMinExp : p.autoExposureMaxExp;
			d.shadows.biaisNormal = Bound(d.shadows.biaisNormal, 0.f, 8.f);
			d.shadows.biaisPente = Bound(d.shadows.biaisPente, 0.f, 0.05f);
			d.shadows.douceur = Bound(d.shadows.douceur, 0.f, 0.05f);
			d.shadows.quality = d.shadows.quality < 0 ? 0 : (d.shadows.quality > 4 ? 4 : d.shadows.quality);
			d.shadows.cascades = d.shadows.cascades < 1u ? 1u : (d.shadows.cascades > 4u ? 4u : d.shadows.cascades);
			d.iblForce = Bound(d.iblForce, 0.f, 2.f);
			d.cielForce = Bound(d.cielForce, 0.f, 10.f);
			d.ciel.turbidity = Bound(d.ciel.turbidity, 1.f, 10.f);
			d.ciel.sunIntensity = Bound(d.ciel.sunIntensity, 0.f, 200.f);
			d.ciel.storageScale = d.ciel.storageScale > 0.f ? d.ciel.storageScale : 1.f;
		}

		bool NkRrImageApply(NkRenderer *r, const NkRrImageSettings &requested, uint32 parts) {
			if (!r)
				return false;
			NkRrImageSettings d = requested;
			NkRrImageClamp(d);
			NkRender3D *r3 = r->GetRender3D();
			if (parts & NK_RrImagePart_Post)
				r->SetPostConfig(d.post);
			if (parts & NK_RrImagePart_Shadows)
				if (auto *sh = r->GetShadow()) {
					auto &c = sh->GetConfig();
					c.normalBias = d.shadows.biaisNormal;
					c.shadowBias = d.shadows.biaisPente;
					c.softness = d.shadows.douceur;
					c.quality = (NkVSMShadowQuality)d.shadows.quality;
					c.numCascades = d.shadows.cascades;
					c.cascadeBaseTile = d.shadows.tile;
					c.autoFitDirectional = d.shadows.fittedToCasters;
					c.tightAutoFit = d.shadows.tightFit;
					c.autoFitBornes = d.shadows.bornes;
					if (d.shadows.bornes) {
						c.autoFitMin = {d.shadows.mn[0], d.shadows.mn[1], d.shadows.mn[2]};
						c.autoFitMax = {d.shadows.mx[0], d.shadows.mx[1], d.shadows.mx[2]};
					}
				}
			if ((parts & NK_RrImagePart_Ambiance) && r3) {
				r3->SetIBLUseEnv(d.ibl);
				r3->SetIBLColor({d.iblTint[0], d.iblTint[1], d.iblTint[2]});
				r3->SetIBLStrength(d.iblForce);
				if (r3->IsSkyboxEnabled() != d.cielVisible)
					r3->SetSkyboxEnabled(d.cielVisible);
				r3->SetSkyIntensity(d.cielForce);
			}
			if ((parts & NK_RrImagePart_Materials) && r3) {
				r3->SetReflectionWeightF0(d.reflectionF0);
				r3->SetTracerBrdfTable(d.tracerBrdfTable);
			}
			if (parts & NK_RrImagePart_Local_Exposure)
				if (auto *pp = r->GetPostProcess()) {
					if (d.expoLocaleForce >= 0.f)
						pp->SetExpositionLocaleForce(d.expoLocaleForce);
					else
						pp->SetExpositionLocale(d.expoLocaleHautes, d.localExposureShadows);
				}
			if (parts & NK_RrImagePart_Background)
				r->SetBackgroundColor({d.background[0], d.background[1], d.background[2], 1.f});
			if (parts & NK_RrImagePart_Sky) {
				if (r3) {
					NkSkyParams vu = d.ciel; // le ciel dessine : l'echelle de stockage ne vaut que pour les cubes
					vu.storageScale = 1.f;
					r3->SetSkyParams(vu);
				}
				return NkRrImageBakeSky(r, d.ciel);
			}
			return true;
		}

		void NkRrImageRead(NkRenderer *r, NkRrImageSettings &d) {
			if (!r)
				return;
			d.post = r->GetConfig().postProcess;
			if (auto *sh = r->GetShadow()) {
				const auto &c = sh->GetConfig();
				d.shadows.biaisNormal = c.normalBias;
				d.shadows.biaisPente = c.shadowBias;
				d.shadows.douceur = c.softness;
				d.shadows.quality = (int32)c.quality;
				d.shadows.cascades = c.numCascades;
				d.shadows.tile = c.cascadeBaseTile;
				d.shadows.fittedToCasters = c.autoFitDirectional;
				d.shadows.tightFit = c.tightAutoFit;
				d.shadows.bornes = c.autoFitBornes;
				const NkVec3f mn = c.autoFitMin, mx = c.autoFitMax;
				d.shadows.mn[0] = mn.x, d.shadows.mn[1] = mn.y, d.shadows.mn[2] = mn.z;
				d.shadows.mx[0] = mx.x, d.shadows.mx[1] = mx.y, d.shadows.mx[2] = mx.z;
			}
			if (NkRender3D *r3 = r->GetRender3D()) {
				d.ibl = r3->GetIBLUseEnv();
				d.iblForce = r3->GetIBLStrength();
				const NkVec3f t = r3->GetIBLColor();
				d.iblTint[0] = t.x, d.iblTint[1] = t.y, d.iblTint[2] = t.z;
				d.cielVisible = r3->IsSkyboxEnabled();
				d.cielForce = r3->GetSkyIntensity();
			}
		}

		NkSkyParams NkRrImageBakedSky(const NkSkyParams &c) {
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
			s.storageScale = c.storageScale;
			return s;
		}

		bool NkRrImageBakeSky(NkRenderer *r, const NkSkyParams &ciel) {
			NkEnvironmentSystem *env = r ? r->GetEnvironment() : nullptr;
			if (!env)
				return false;
			env->LoadProceduralEx(NkRrImageBakedSky(ciel));
			// les cubes viennent d'etre recrees : sans ceci, les descripteurs lisent encore les anciens
			if (NkRender3D *r3 = r->GetRender3D())
				r3->RefreshEnvironmentBindings();
			return true;
		}

		bool NkRrImageSoleil(const NkRrImageSettings &d, NkLightDesc &output) {
			if (!d.soleilEclaire && !Mute("soleil"))
				return false;
			output = NkLightDesc{};
			output.type = NkLightType::NK_LightType_Directional;
			output.direction = d.ciel.sunDirection;
			output.color = d.ciel.sunColor;
			output.intensity = d.ciel.sunIntensity; // la meme echelle que le ciel : une seule unite pour les soleils
			output.attenuationMode = 1;
			output.castShadow = true;
			return true;
		}

		void NkRrImageBrume(const NkRrImageSettings &d, NkSceneContext &ctx) {
			ctx.fogEnabled = d.brume.active;
			ctx.fogColor = {d.brume.color[0], d.brume.color[1], d.brume.color[2]};
			ctx.fogDensity = d.brume.density;
			ctx.fogStart = d.brume.begin;
			ctx.fogEnd = d.brume.end;
			ctx.fogHeightBase = d.brume.base;
			ctx.fogThickness = d.brume.thickness;
			ctx.fogWind = d.brume.souffle;
			ctx.fogWindSpeed = d.brume.speed;
		}

		void NkRrImageApplyLevel(NkRrImageSettings &d, NkRrImageLevel n) {
			if (n == NkRrImageLevel::NK_RrImageLevel_Full && !Mute("niveau"))
				return;
			d.post.ssao = false;
			d.post.ssr = false;
			d.shadows.tile = d.shadows.tile > 1024u ? 1024u : d.shadows.tile;
			if (n != NkRrImageLevel::NK_RrImageLevel_Phone)
				return;
			d.post.bloom = false;
			d.post.contact = false; // la passe de l'ombre de contact coute celle de la SSAO
			d.post.taa = false;
			d.post.fxaa = true;
			d.shadows.quality = d.shadows.quality > 2 ? 2 : d.shadows.quality;
		}

		void NkRrImagePath(const char *scenePath, char *dst, usize cap) {
			if (!dst || !cap)
				return;
			dst[0] = 0;
			if (!scenePath || !scenePath[0])
				return;
			usize end = 0, point = 0;
			for (; scenePath[end]; ++end) {
				if (scenePath[end] == '.')
					point = end;
				else if (scenePath[end] == '/' || scenePath[end] == '\\')
					point = 0;
			}
			(void)NkSnprintf(dst, cap, "%.*s.nkimage", (int)(point ? point : end), scenePath);
		}

		bool NkRrImageWrite(const char *path, const NkRrImageSettings &d) {
			if (!path || !path[0])
				return false;
			NkSettingsWriter e;
			e.text = kHeader;
			e.text +=
				"\n# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\n"
				"# Les reglages d'image de la scene, communs a NKCraft et a Noge (NKRenderer, NkImageSettings.h).\n"
				"# Une ligne absente garde le defaut commun ; une valeur changee a la main l'emporte sur ses bits.\n";
			NkRrImageSettings copy = d;
			ImageFields(copy, e);
			return NkFile::WriteAllText(path, e.text.CStr());
		}

		bool NkRrImageReadFile(const char *path, NkRrImageSettings &d, NkRrImageSummary *b) {
			if (b)
				*b = NkRrImageSummary{};
			if (!path || !path[0] || !NkFile::Exists(path))
				return false;
			const NkString t = NkFile::ReadAllText(path);
			if (!SameStart(t.CStr(), kHeader))
				return false; // un autre fichier : rien n'est pose
			NkSettingsReader r;
			ReadLines(t, r);
			if (!Mute("defaut"))
				d = NkRrImageSettings{}; // une valeur absente = le defaut commun, jamais celle d'avant
			ImageFields(d, r);
			if (b) {
				b->read = true;
				b->placedCount = r.placedCount;
				for (usize i = 1; i < r.lines.Size(); ++i) // la premiere ligne est l'en-tete
					b->inconnues += r.lines[i].socket ? 0 : 1;
			}
			return true;
		}

		int32 NkRrImageDeviations(const NkRrImageSettings &a, const NkRrImageSettings &b, int32 *total) {
			NkRrImageSettings x = a, y = b;
			NkBitCollector ra, rb;
			ImageFields(x, ra);
			ImageFields(y, rb);
			int32 n = 0;
			for (usize i = 0; i < ra.bits.Size(); ++i)
				n += ra.bits[i] != rb.bits[i] ? 1 : 0;
			if (total)
				*total = (int32)ra.bits.Size();
			return n;
		}

		// ── LE BANC ──────────────────────────────────────────────────────────────────────────────────────────────
		int32 NkRrImageSettingsBench(const char *folder) {
			int32 failures = 0;
			auto verdict = [&](const char *what, bool ok) {
				NkPrintfOutput("[reglages-image] %s : %s\n", ok ? "VERT " : "ROUGE", what);
				failures += ok ? 0 : 1;
			};
			char f[512], l[256];
			(void)NkSnprintf(f, sizeof(f), "%s/banc.nkimage", folder && folder[0] ? folder : ".");
			const NkRrImageSettings fallback;
			NkRrImageSettings a, b;
			NkScrambler br;
			ImageFields(a, br);
			int32 total = 0;
			const int32 changes = NkRrImageDeviations(a, fallback, &total);
			(void)NkSnprintf(l, sizeof(l), "temoin : le banc change chaque valeur (%d sur %d)", (int)changes,
							 (int)total);
			verdict(l, changes == total && total > 120);
			NkRrImageSettings written = a;
			if (Mute("champ"))
				written.post.autoExposureKey = fallback.post.autoExposureKey;
			NkRrImageSummary bi;
			const bool lu = NkRrImageWrite(f, written) && NkRrImageReadFile(f, b, &bi);
			(void)NkSnprintf(l, sizeof(l),
							 "ecrite puis relue : %d valeur(s) differente(s) au bit, %d ligne(s) inconnue(s)",
							 (int)NkRrImageDeviations(a, b), (int)bi.inconnues);
			verdict(l, lu && NkRrImageDeviations(a, b) == 0 && bi.inconnues == 0);

			// une valeur absente = le defaut commun, meme si la description lue etait deja remplie
			bool ok = NkFile::WriteAllText(f, "nkimage 1\nimage.exposition 0.75\nreglage.inconnu 3\n");
			b = a;
			ok = ok && NkRrImageReadFile(f, b, &bi);
			(void)NkSnprintf(l, sizeof(l),
							 "un fichier d'une valeur : %d valeur(s) hors du defaut (1 attendue), %d inconnue (1)",
							 (int)NkRrImageDeviations(b, fallback), (int)bi.inconnues);
			verdict(l, ok && b.post.exposure == 0.75f && NkRrImageDeviations(b, fallback) == 1 && bi.inconnues == 1);

			// la valeur changee a la main l'emporte sur les bits d'avant (3f800000 = 1)
			ok = NkFile::WriteAllText(f, "nkimage 1\nambiance.force 0.500000000 [3f800000]\n");
			ok = ok && NkRrImageReadFile(f, b);
			verdict("une valeur changee a la main l'emporte sur ses bits", ok && b.iblForce == 0.5f);

			ok = NkFile::WriteAllText(f, "autre chose\nimage.exposition 0.75\n");
			b = a;
			verdict("un fichier etranger est refuse, rien n'est pose",
					ok && !NkRrImageReadFile(f, b) && NkRrImageDeviations(a, b) == 0);

			NkRrImageSettings h = fallback;
			h.post.exposure = 99.f;
			h.post.ssaoRadius = 0.f;
			h.iblForce = -1.f;
			h.shadows.quality = 9;
			h.ciel.sunIntensity = 900.f;
			NkRrImageClamp(h);
			verdict("les bornes (exposition 16, occlusion 5 cm, ambiance 0, ombres 4, soleil 200)",
					h.post.exposure == 16.f && h.post.ssaoRadius == 0.05f && h.iblForce == 0.f &&
						h.shadows.quality == 4 && h.ciel.sunIntensity == 200.f);
			NkRrImageSettings bd = fallback;
			NkRrImageClamp(bd);
			verdict("les bornes ne changent pas le defaut", NkRrImageDeviations(bd, fallback) == 0);

			NkRrImageSettings n0 = a, n2 = fallback;
			n0.shadows.tile = 2048u; // (le brouilleur pose 1) : une tuile qu'un niveau reduit
			const NkRrImageSettings n0Before = n0;
			NkRrImageApplyLevel(n0, NkRrImageLevel::NK_RrImageLevel_Full);
			n2.post.bloom = n2.post.ssao = true;
			n2.shadows.tile = 2048u;
			const NkRrImageSettings n2Before = n2;
			NkRrImageApplyLevel(n2, NkRrImageLevel::NK_RrImageLevel_Phone);
			(void)NkSnprintf(
				l, sizeof(l),
				"le niveau complet ne change rien (%d) ; le telephone reduit la meme description (%d valeurs)",
				(int)NkRrImageDeviations(n0, n0Before), (int)NkRrImageDeviations(n2, n2Before));
			verdict(l, NkRrImageDeviations(n0, n0Before) == 0 && !n2.post.bloom && !n2.post.ssao && !n2.post.taa &&
						   n2.post.fxaa && n2.shadows.tile == 1024u && n2.shadows.quality == 2);

			NkLightDesc s;
			NkRrImageSettings so = fallback;
			const bool turnedOff = !NkRrImageSoleil(so, s);
			so.soleilEclaire = true;
			so.ciel.sunIntensity = 40.f;
			const bool enabled = NkRrImageSoleil(so, s);
			verdict("le soleil du ciel : aucune lumiere s'il n'eclaire pas, sinon la directionnelle a sa force",
					turnedOff && enabled && s.type == NkLightType::NK_LightType_Directional && s.intensity == 40.f &&
						s.direction.x == so.ciel.sunDirection.x && s.castShadow);

			const NkSkyParams cu = NkRrImageBakedSky(a.ciel), isEmpty;
			verdict("le ciel cuit garde le soleil et son echelle, sans lune ni etoiles",
					cu.sunIntensity == a.ciel.sunIntensity && cu.storageScale == a.ciel.storageScale &&
						cu.moonCount == isEmpty.moonCount && cu.starIntensity == isEmpty.starIntensity &&
						cu.cloudSpeed == isEmpty.cloudSpeed);

			char c1[64], c2[64];
			NkRrImagePath("E:/a.b/piece.nkscene", c1, sizeof(c1));
			NkRrImagePath("E:/a.b/piece", c2, sizeof(c2));
			verdict("le chemin : piece.nkscene donne piece.nkimage",
					NkString(c1) == NkString("E:/a.b/piece.nkimage") && NkString(c2) == NkString(c1));
			(void)NkFile::Delete(f);
			NkPrintfOutput("[reglages-image] %s (%d echec(s))\n", failures == 0 ? "BANC VERT" : "BANC ROUGE",
						   (int)failures);
			return failures;
		}
	} // namespace renderer
} // namespace nkentseu
