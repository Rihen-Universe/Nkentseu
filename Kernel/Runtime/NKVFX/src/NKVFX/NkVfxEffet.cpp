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
						reservoir.Resize(mCapacite);
						instances.Clear();
						instances.Reserve(mCapacite);
						producteur.Commencer(systeme, reservoir.Data(), mCapacite);
						pasFaits = 0u;
						demarre = true;
						mVbo = mDevice != nullptr ? mDevice->CreateBuffer(NkBufferDesc::VertexDynamic(
														static_cast<uint64>(mCapacite) * sizeof(renderer::NkParticleInstance)))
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
						instances.Clear();
						for (uint32 i = 0; i < n; ++i) {
							renderer::NkParticleInstance r;
							r.pos = {o.x + ax.x * p[i].x + ay.x * p[i].y, o.y + ax.y * p[i].x + ay.y * p[i].y,
									 o.z + ax.z * p[i].x + ay.z * p[i].y};
							r.size = p[i].taille;
							r.color = VersInstance(p[i].couleur);
							r.rotation = p[i].angle;
							instances.PushBack(r);
						}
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
						mDevice->WriteBuffer(mVbo, instances.Data(), n * static_cast<uint32>(sizeof(renderer::NkParticleInstance)));
						stats.uploadBytes += n * static_cast<uint32>(sizeof(renderer::NkParticleInstance));
					}

					NkBufferHandle InstanceBuffer() const override {
						return mVbo;
					}
					/// Rien à tirer sans tampon (sans device : les bancs lisent `instances`).
					uint32 DrawCount() const override {
						return mVbo.IsValid() ? static_cast<uint32>(instances.Size()) : 0u;
					}
					uint32 AliveCount() const override {
						return static_cast<uint32>(instances.Size());
					}
					bool IsGPU() const override {
						return false;
					}

				private:
					NkIDevice *mDevice = nullptr;
					NkBufferHandle mVbo;
					uint32 mCapacite = 0u;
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
