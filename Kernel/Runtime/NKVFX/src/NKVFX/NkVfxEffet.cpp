// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkVfxEffet.cpp — voir NkVfxEffet.h (24/12/2026).
// =============================================================================

#include "NKVFX/NkVfxEffet.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkEnv.h"
#include "NKVFXCore/NkVfxFormat.h"
#include "NKVFXCore/NkVfxProducer.h"

namespace nkentseu {
	namespace vfx {

		namespace {
			/// Vrai si la contre-épreuve `nom` est demandée (NK_WS_MUTATION, la variable de tous les bancs). Une vit
			/// ici : `vfx-effet-plan` (x et y du .nkvfx échangés sur les axes du plan : le critère E1 du banc doit
			/// rougir).
			bool MutationRequested(const char *name) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				if (m == nullptr || name == nullptr) {
					return false;
				}
				while (*m != '\0' && *m == *name) {
					++m;
					++name;
				}
				return *m == '\0' && *name == '\0';
			}

			/// (24/12/2026) LA FORME « TRAIT » EN 3D. La goutte de pluie (l'étincelle) est un trait de
			/// pos - vitesse/30 à pos, la convention d'Unkeny 2D (NkUnkenyEffectsRender.cpp : « ce que l'oeil garde
			/// d'une goutte qui tombe »). L'instance 3D n'a qu'une taille et une rotation dans l'écran (24 octets, rien
			/// pour étirer) : le trait devient une CHAÎNE de sprites, de 1 à kSpritesPerStreak, espacés d'environ une
			/// taille. AVANT : la forme était ignorée, la goutte restait un point de 3,5 cm (cause H2 de la pluie
			/// invisible). Contre-épreuve : NK_WS_MUTATION=vfx-trait-point rend le point d'avant (le critère F4 du banc
			/// rougit).
			constexpr uint32 kSpritesPerStreak = 8u;

			/// 0xRRGGBBAA (producteur) -> RGBA8, le rouge dans l'octet bas (NkParticleStoreCPU, NkParticleInstance).
			uint32 ToInstance(uint32 c) noexcept {
				const uint32 r = (c >> 24) & 0xFFu, g = (c >> 16) & 0xFFu, b = (c >> 8) & 0xFFu, a = c & 0xFFu;
				return (a << 24) | (b << 16) | (g << 8) | r;
			}

			/// Le stockage d'un émetteur nourri par le producteur. Il ne bouge jamais après Start (le producteur garde
			/// l'adresse du système et du réservoir) : il vit sur le tas, de NkVfxCreateEffectStore à la destruction de
			/// l'émetteur par NkVFXSystem.
			class NkVfxEffectStore final : public renderer::NkIParticleStore {
				public:
					NkVfxSystem system;
					NkVfxPlane plane;
					NkVector<NkVfxParticle> pool;
					NkVector<renderer::NkParticleInstance> instances; ///< bâtis à chaque pas, même sans device (bancs)
					NkVfxProducer producer;
					uint32 stepsDone = 0u;
					bool started = false;

					bool Start(NkIDevice *device) noexcept {
						mDevice = device;
						mCapacity = system.cap > 0u ? system.cap : 1u;
						// (24/12/2026) un émetteur à forme « trait » : jusqu'à kSpritesPerStreak instances
						// par particule (voir Pas) ; le tampon d'instances est agrandi d'autant, jamais dépassé.
						bool streak = false;
						for (uint32 e = 0; e < system.emitterCount; ++e)
							streak = streak || system.emitters[e].shape == NkVfxShape::NK_VfxShape_Streak;
						mInstancesMax = mCapacity * (streak ? kSpritesPerStreak : 1u);
						pool.Resize(mCapacity);
						instances.Clear();
						instances.Reserve(mInstancesMax);
						producer.Start(system, pool.Data(), mCapacity);
						stepsDone = 0u;
						mAlive = 0u;
						started = true;
						mVbo = mDevice != nullptr
								   ? mDevice->CreateBuffer(NkBufferDesc::VertexDynamic(
										 static_cast<uint64>(mInstancesMax) * sizeof(renderer::NkParticleInstance)))
								   : NkBufferHandle{};
						return mDevice == nullptr || mVbo.IsValid();
					}

					/// Un pas : le producteur avance de `dt`, puis ses particules sont posées dans le plan autour de
					/// `o`.
					uint32 Simulate(float32 dt, const math::NkVec3f &o) noexcept {
						if (!started)
							(void)Start(nullptr);
						stepsDone += producer.Advance(dt);
						const bool swapped = MutationRequested("vfx-effet-plan");
						const math::NkVec3f ax = swapped ? plane.axisY : plane.axisX;
						const math::NkVec3f ay = swapped ? plane.axisX : plane.axisY;
						const NkVfxParticle *p = producer.Particles();
						const uint32 n = producer.Count();
						const bool point = MutationRequested("vfx-trait-point");
						instances.Clear();
						for (uint32 i = 0; i < n; ++i) {
							renderer::NkParticleInstance r;
							r.size = p[i].size;
							r.color = ToInstance(p[i].color);
							r.rotation = p[i].angle;
							// La chaîne d'un trait (k = 1 : le point d'avant) : de la queue pos - (vx, vy)/30 à la tête
							// pos, k sprites, le plus petit k qui les espace d'au plus une taille, borné à
							// kSpritesPerStreak et à la place qui reste dans le tampon (une particule de plus garde au
							// moins sa tête).
							const uint8 em = p[i].emitter;
							const bool streak = !point && em < system.emitterCount &&
												system.emitters[em].shape == NkVfxShape::NK_VfxShape_Streak;
							const float32 dx = p[i].vx / 30.f, dy = p[i].vy / 30.f;
							uint32 k = 1u;
							if (streak && r.size > 0.f) {
								const float32 l2 = dx * dx + dy * dy;
								while (k < kSpritesPerStreak && (float32)(k * k) * r.size * r.size < l2)
									++k;
								const uint32 remaining = mInstancesMax - (uint32)instances.Size();
								const uint32 following =
									n - 1u - i; // les particules suivantes gardent une tête chacune
								const uint32 available = remaining > following ? remaining - following : 1u;
								k = k < available ? k : available;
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
						mAlive = n;
						return n;
					}

					bool Init(NkIDevice *device, const renderer::NkEmitterDesc &desc) override {
						(void)desc;
						return Start(device);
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
						const math::NkVec3f o = plane.readPosition != nullptr ? plane.readPosition(desc) : plane.origin;
						const uint32 n = Simulate(dt, o);
						stats.alive += n;
						if (n == 0u || mDevice == nullptr || !mVbo.IsValid())
							return;
						// (24/12/2026) les INSTANCES, plus nombreuses que les particules quand un trait
						// est une chaîne (Pas) ; avant : n particules (égal tant que la forme était ignorée).
						// mDevice->WriteBuffer(mVbo, instances.Data(), n *
						// static_cast<uint32>(sizeof(renderer::NkParticleInstance))); stats.uploadBytes += n *
						// static_cast<uint32>(sizeof(renderer::NkParticleInstance));
						const uint32 bytes = static_cast<uint32>(instances.Size()) *
											 static_cast<uint32>(sizeof(renderer::NkParticleInstance));
						mDevice->WriteBuffer(mVbo, instances.Data(), bytes);
						stats.uploadBytes += bytes;
					}

					NkBufferHandle InstanceBuffer() const override {
						return mVbo;
					}

					/// Rien à tirer sans tampon (sans device : les bancs lisent `instances`).
					uint32 DrawCount() const override {
						return mVbo.IsValid() ? static_cast<uint32>(instances.Size()) : 0u;
					}

					/// (24/12/2026) les PARTICULES vivantes (avant : les instances, égales tant que la
					/// forme « trait » n'était pas une chaîne). DrawCount, lui, compte les instances à tirer.
					uint32 AliveCount() const override {
						return mAlive;
					}

					bool IsGPU() const override {
						return false;
					}

				private:
					NkIDevice *mDevice = nullptr;
					NkBufferHandle mVbo;
					uint32 mCapacity = 0u;
					uint32 mInstancesMax = 0u; ///< la taille du tampon d'instances (mCapacity, fois 8 avec un trait)
					uint32 mAlive = 0u;		   ///< les particules du dernier pas
			};
		} // namespace

		renderer::NkIParticleStore *NkVfxCreateEffectStore(const char *text, uint32 size, const NkVfxPlane &plane,
														   NkVfxEffectInfo *info) noexcept {
			NkVfxEffectInfo parsed;
			NkVfxSystem s;
			NkVfxFormatError error;
			if (text == nullptr || size == 0u || !NkVfxReadText(text, size, s, &error)) {
				parsed.errorLine = error.line;
				parsed.reason = error.reason != nullptr ? error.reason : "texte vide";
				if (info != nullptr)
					*info = parsed;
				return nullptr;
			}
			parsed.cap = s.cap;
			parsed.emitters = s.emitterCount;
			for (uint32 e = 0; e < s.emitterCount; ++e)
				parsed.additive = parsed.additive || s.emitters[e].additive;
			if (info != nullptr)
				*info = parsed;
			NkVfxEffectStore *st = memory::NkGetDefaultAllocator().New<NkVfxEffectStore>();
			if (st == nullptr)
				return nullptr;
			st->system = s;
			st->plane = plane;
			return st;
		}

		void NkVfxAdvanceEffect(renderer::NkIParticleStore *s, float32 dt) noexcept {
			if (s == nullptr)
				return;
			NkVfxEffectStore *e = static_cast<NkVfxEffectStore *>(s);
			(void)e->Simulate(dt, e->plane.origin);
		}

		const renderer::NkParticleInstance *NkVfxEffectInstances(const renderer::NkIParticleStore *s, uint32 &count,
																 uint32 *steps) noexcept {
			count = 0u;
			if (s == nullptr)
				return nullptr;
			const NkVfxEffectStore *e = static_cast<const NkVfxEffectStore *>(s);
			count = static_cast<uint32>(e->instances.Size());
			if (steps != nullptr)
				*steps = e->stepsDone;
			return e->instances.Data();
		}

	} // namespace vfx
} // namespace nkentseu
