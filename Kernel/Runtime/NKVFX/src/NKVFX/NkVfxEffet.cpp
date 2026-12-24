// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxEffet.cpp — voir NkVfxEffet.h (24/12/2026, nogee-materiaux-1).
// =============================================================================

#include "NKVFX/NkVfxEffet.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxProducteur.h"

namespace nkentseu {
	namespace vfx {

		namespace {
			/// Vrai si la contre-épreuve `nom` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Une vit ici :
			/// `vfx-effet-plan` (x et y du .nkvfx échangés sur les axes du plan : le critère E1 du banc doit rougir).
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

			/// (24/12/2026, nogee-materiaux-2) LA FORME « TRAIT » EN 3D. La goutte de pluie (l'étincelle) est un trait de
			/// pos - vitesse/30 à pos, la convention d'Unkeny 2D (NkUnkenyRenduEffets.cpp : « ce que l'oeil garde d'une
			/// goutte qui tombe »). L'instance 3D n'a qu'une taille et une rotation dans l'écran (24 octets, rien pour
			/// étirer) : le trait devient une CHAÎNE de sprites, de 1 à kSpritesParTrait, espacés d'environ une taille.
			/// AVANT : la forme était ignorée, la goutte restait un point de 3,5 cm (cause H2 de la pluie invisible).
			/// Contre-épreuve : NK_WS_MUTATION=vfx-trait-point rend le point d'avant (le critère F4 du banc rougit).
			constexpr uint32 kSpritesParTrait = 8u;

			/// 0xRRGGBBAA (producteur) -> RGBA8, le rouge dans l'octet bas (NkParticleStoreCPU, NkParticleInstance).
			uint32 VersInstance(uint32 c) noexcept {
				const uint32 r = (c >> 24) & 0xFFu, g = (c >> 16) & 0xFFu, b = (c >> 8) & 0xFFu, a = c & 0xFFu;
				return (a << 24) | (b << 16) | (g << 8) | r;
			}

			/// Le stockage d'un émetteur nourri par le producteur. Il ne bouge jamais après Demarrer (le producteur garde
			/// l'adresse du système et du réservoir) : il vit sur le tas, de NkVfxCreerStockageEffet à la destruction de
			/// l'émetteur par NkVFXSystem.
			class NkVfxStockageEffet final : public renderer::NkIParticleStore {
				public:
					NkVfxSysteme systeme;
					NkVfxPlan plan;
					NkVector<NkVfxParticule> reservoir;
					NkVector<renderer::NkParticleInstance> instances; ///< bâtis à chaque pas, même sans device (bancs)
					NkVfxProducteur producteur;
					uint32 pasFaits = 0u;
					bool demarre = false;

					bool Demarrer(NkIDevice *device) noexcept {
						mDevice = device;
						mCapacite = systeme.plafond > 0u ? systeme.plafond : 1u;
						// (24/12/2026, nogee-materiaux-2) un émetteur à forme « trait » : jusqu'à kSpritesParTrait instances
						// par particule (voir Pas) ; le tampon d'instances est agrandi d'autant, jamais dépassé.
						bool trait = false;
						for (uint32 e = 0; e < systeme.nbEmetteurs; ++e)
							trait = trait || systeme.emetteurs[e].forme == NkVfxForme::NK_TRAIT;
						mInstancesMax = mCapacite * (trait ? kSpritesParTrait : 1u);
						reservoir.Resize(mCapacite);
						instances.Clear();
						instances.Reserve(mInstancesMax);
						producteur.Commencer(systeme, reservoir.Data(), mCapacite);
						pasFaits = 0u;
						mVivantes = 0u;
						demarre = true;
						mVbo = mDevice != nullptr ? mDevice->CreateBuffer(NkBufferDesc::VertexDynamic(
														static_cast<uint64>(mInstancesMax) * sizeof(renderer::NkParticleInstance)))
												  : NkBufferHandle{};
						return mDevice == nullptr || mVbo.IsValid();
					}

					/// Un pas : le producteur avance de `dt`, puis ses particules sont posées dans le plan autour de `o`.
					uint32 Pas(float32 dt, const math::NkVec3f &o) noexcept {
						if (!demarre)
							(void)Demarrer(nullptr);
						pasFaits += producteur.Avancer(dt);
						const bool echange = MutationDemandee("vfx-effet-plan");
						const math::NkVec3f ax = echange ? plan.axeY : plan.axeX;
						const math::NkVec3f ay = echange ? plan.axeX : plan.axeY;
						const NkVfxParticule *p = producteur.Particules();
						const uint32 n = producteur.Nb();
						const bool point = MutationDemandee("vfx-trait-point");
						instances.Clear();
						for (uint32 i = 0; i < n; ++i) {
							renderer::NkParticleInstance r;
							r.size = p[i].taille;
							r.color = VersInstance(p[i].couleur);
							r.rotation = p[i].angle;
							// La chaîne d'un trait (k = 1 : le point d'avant) : de la queue pos - (vx, vy)/30 à la tête pos,
							// k sprites, le plus petit k qui les espace d'au plus une taille, borné à kSpritesParTrait et
							// à la place qui reste dans le tampon (une particule de plus garde au moins sa tête).
							const uint8 em = p[i].emetteur;
							const bool trait = !point && em < systeme.nbEmetteurs &&
											   systeme.emetteurs[em].forme == NkVfxForme::NK_TRAIT;
							const float32 dx = p[i].vx / 30.f, dy = p[i].vy / 30.f;
							uint32 k = 1u;
							if (trait && r.size > 0.f) {
								const float32 l2 = dx * dx + dy * dy;
								while (k < kSpritesParTrait && (float32)(k * k) * r.size * r.size < l2)
									++k;
								const uint32 reste = mInstancesMax - (uint32)instances.Size();
								const uint32 apres = n - 1u - i; // les particules suivantes gardent une tête chacune
								const uint32 libre = reste > apres ? reste - apres : 1u;
								k = k < libre ? k : libre;
							}
							for (uint32 j = 0; j < k; ++j) {
								// t = 1 : la tête (pos) ; t = 0 : la queue (pos - vitesse/30)
								const float32 t = k > 1u ? (float32)j / (float32)(k - 1u) : 1.f;
								const float32 px = p[i].x - (1.f - t) * dx, py = p[i].y - (1.f - t) * dy;
								r.pos = {o.x + ax.x * px + ay.x * py, o.y + ax.y * px + ay.y * py,
										 o.z + ax.z * px + ay.z * py};
								instances.PushBack(r);
							}
						}
						mVivantes = n;
						return n;
					}

					bool Init(NkIDevice *device, const renderer::NkEmitterDesc &desc) override {
						(void)desc;
						return Demarrer(device);
					}

					void Shutdown(NkIDevice *device) override {
						if (device != nullptr && mVbo.IsValid())
							device->DestroyBuffer(mVbo);
						mVbo = {};
						mDevice = nullptr;
					}

					/// Les naissances viennent du producteur seul : celles de NkVFXSystem (débit, Burst) sont ignorées.
					void Spawn(const renderer::NkParticleBirth *births, uint32 n) override {
						(void)births;
						(void)n;
					}

					void Step(NkICommandBuffer *cmd, const renderer::NkEmitterDesc &desc, float32 dt,
							  renderer::NkParticleStepStats &stats) override {
						(void)cmd;
						const math::NkVec3f o = plan.lirePosition != nullptr ? plan.lirePosition(desc) : plan.origine;
						const uint32 n = Pas(dt, o);
						stats.alive += n;
						if (n == 0u || mDevice == nullptr || !mVbo.IsValid())
							return;
						// (24/12/2026, nogee-materiaux-2) les INSTANCES, plus nombreuses que les particules quand un trait
						// est une chaîne (Pas) ; avant : n particules (égal tant que la forme était ignorée).
						// mDevice->WriteBuffer(mVbo, instances.Data(), n * static_cast<uint32>(sizeof(renderer::NkParticleInstance)));
						// stats.uploadBytes += n * static_cast<uint32>(sizeof(renderer::NkParticleInstance));
						const uint32 octets = static_cast<uint32>(instances.Size()) * static_cast<uint32>(sizeof(renderer::NkParticleInstance));
						mDevice->WriteBuffer(mVbo, instances.Data(), octets);
						stats.uploadBytes += octets;
					}

					NkBufferHandle InstanceBuffer() const override {
						return mVbo;
					}
					/// Rien à tirer sans tampon (sans device : les bancs lisent `instances`).
					uint32 DrawCount() const override {
						return mVbo.IsValid() ? static_cast<uint32>(instances.Size()) : 0u;
					}
					/// (24/12/2026, nogee-materiaux-2) les PARTICULES vivantes (avant : les instances, égales tant que la
					/// forme « trait » n'était pas une chaîne). DrawCount, lui, compte les instances à tirer.
					uint32 AliveCount() const override {
						return mVivantes;
					}
					bool IsGPU() const override {
						return false;
					}

				private:
					NkIDevice *mDevice = nullptr;
					NkBufferHandle mVbo;
					uint32 mCapacite = 0u;
					uint32 mInstancesMax = 0u; ///< la taille du tampon d'instances (mCapacite, fois 8 avec un trait)
					uint32 mVivantes = 0u;	   ///< les particules du dernier pas
			};
		} // namespace

		renderer::NkIParticleStore *NkVfxCreerStockageEffet(const char *texte, uint32 taille, const NkVfxPlan &plan,
															 NkVfxEffetInfo *info) noexcept {
			NkVfxEffetInfo lu;
			NkVfxSysteme s;
			NkVfxErreurFormat erreur;
			if (texte == nullptr || taille == 0u || !NkVfxLireTexte(texte, taille, s, &erreur)) {
				lu.ligneErreur = erreur.ligne;
				lu.raison = erreur.raison != nullptr ? erreur.raison : "texte vide";
				if (info != nullptr)
					*info = lu;
				return nullptr;
			}
			lu.plafond = s.plafond;
			lu.emetteurs = s.nbEmetteurs;
			for (uint32 e = 0; e < s.nbEmetteurs; ++e)
				lu.additif = lu.additif || s.emetteurs[e].additif;
			if (info != nullptr)
				*info = lu;
			NkVfxStockageEffet *st = memory::NkGetDefaultAllocator().New<NkVfxStockageEffet>();
			if (st == nullptr)
				return nullptr;
			st->systeme = s;
			st->plan = plan;
			return st;
		}

		void NkVfxAvancerEffet(renderer::NkIParticleStore *s, float32 dt) noexcept {
			if (s == nullptr)
				return;
			NkVfxStockageEffet *e = static_cast<NkVfxStockageEffet *>(s);
			(void)e->Pas(dt, e->plan.origine);
		}

		const renderer::NkParticleInstance *NkVfxInstancesEffet(const renderer::NkIParticleStore *s, uint32 &nombre,
																uint32 *pas) noexcept {
			nombre = 0u;
			if (s == nullptr)
				return nullptr;
			const NkVfxStockageEffet *e = static_cast<const NkVfxStockageEffet *>(s);
			nombre = static_cast<uint32>(e->instances.Size());
			if (pas != nullptr)
				*pas = e->pasFaits;
			return e->instances.Data();
		}

	} // namespace vfx
} // namespace nkentseu
