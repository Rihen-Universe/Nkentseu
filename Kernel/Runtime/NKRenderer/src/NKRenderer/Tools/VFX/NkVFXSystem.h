/**
 * @file NkVFXSystem.h
 * @brief Les effets visuels : particules sur le processeur ou le GPU, traînées, décalques projetés et reflets
 *        d'objectif.
 * @details NKRenderer v4.0  (Tools/VFX/)
 *          Particules CPU/GPU, trails, decals projetés, lens flares.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVFXSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKVFXSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NkParticleStore.h"
#include "NkForceField.h"
#include "NkFluidVolumeStore.h" // les volumes de fluide eulerien (fumee/feu) -- CPU pur, aucun device
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Associative/NkHashMap.h"

namespace nkentseu {
	namespace renderer {

		class NkMeshSystem;
		class NkShaderLibrary;

		// =========================================================================
		// Descripteur d'émetteur
		// =========================================================================
		/// @brief La forme d'un émetteur de particules.
		enum class NkEmitterShape : uint8 {
			NK_EmitterShape_Point, ///< Un point.
			NK_EmitterShape_Sphere, ///< Une sphère.
			NK_EmitterShape_Box, ///< Une boîte.
			NK_EmitterShape_Cone, ///< Un cône.
			NK_EmitterShape_Disk, ///< Un disque.
			NK_EmitterShape_Edge, ///< Un segment.
		};
		/// @brief Cible de simulation PAR EMETTEUR (Rodolf, 04/09) : AUTO = GPU si le device a le
		/// compute, sinon CPU dit au journal. Remplace NkSimMode/simMode, declare le
		/// 10/05 et jamais lu ni ecrit par personne (grep : deux lignes, les siennes).
		/// Le stockage GPU n'est PAS livre (plan (B), DECISIONS) : GPU/AUTO-avec-compute
		/// retombent sur le CPU et le DISENT, une fois par emetteur.
		enum class NkSimTarget : uint8 { NK_SimTarget_Auto, NK_SimTarget_CPU, NK_SimTarget_GPU };

		/// @brief La description d'un émetteur de particules.
		struct NkEmitterDesc {
				NkEmitterShape shape = NkEmitterShape::NK_EmitterShape_Point; ///< Forme.
				NkVec3f position = {0, 0, 0}; ///< Position.
				float32 radius = 1.f; ///< Rayon.
				NkVec3f boxSize = {1, 1, 1}; ///< Dimensions de la boîte.
				float32 coneAngle = 25.f; ///< Ouverture du cône, en degrés.
				float32 ratePerSec = 20.f; ///< Particules par seconde.
				float32 burstCount = 0.f; ///< Particules par salve.
				float32 lifeMin = 1.f; ///< Vie minimale, en secondes.
				float32 lifeMax = 2.5f; ///< Vie maximale.
				float32 speedMin = 1.f; ///< Vitesse minimale.
				float32 speedMax = 4.f; ///< Vitesse maximale.
				float32 sizeStart = 0.15f; ///< Taille à la naissance.
				float32 sizeEnd = 0.f; ///< Taille à la mort.
				NkVec4f colorStart = {1, 1, 1, 1}; ///< Couleur à la naissance.
				NkVec4f colorEnd = {1, 1, 1, 0}; ///< Couleur à la mort.
				NkVec3f gravity = {0, -9.8f, 0}; ///< Gravité.
				NkVec3f velocityDir = {0, 1, 0}; ///< direction initiale
				float32 velocityRand = 1.f;		 ///< 0=précis, 1=aléatoire
				NkTexHandle texture; ///< Texture.
				NkBlendMode blend = NkBlendMode::NK_BlendMode_Additive; ///< Mélange.
				NkSimTarget simTarget = NkSimTarget::NK_SimTarget_Auto; ///< Où la simulation s'exécute.
				NkIParticleSolver *solver = nullptr; ///< nul = gravite ; sinon ses forces (SPH) sur le stockage CPU
				NkForceField field;					 ///< le VENT (newtons), lu par les quatre chemins (2026-09-05)
				float32 particleMass = 1.f; ///< kg, EXPLICITE : la force du vent est divisée par elle (le SPH ignore ce
											/// @brief champ : Mass() calibrée)
				uint32 maxParticles = 1000;
				bool worldSpace = true; ///< Vrai pour simuler dans le repère du monde.
				bool loop = true; ///< Vrai pour émettre en boucle.
				/// @brief (24/12/2026) UN STOCKAGE FOURNI PAR L'APPELANT : un effet .nkvfx (NKVFX/NkVfxEffect.h)
				/// tient lui-même ses particules (le producteur de NKVFXCore). Il doit venir de
				/// memory::NkGetDefaultAllocator() : CreateEmitter le prend (Init), et NkVFXSystem le DÉTRUIT avec
				/// l'émetteur ; refusé par Init, il est détruit aussitôt et l'émetteur reprend le stockage de
				/// simTarget,
				/// en le disant. Nul : comme avant.
				NkIParticleStore *store = nullptr;
		};

		/// @brief L'identifiant d'un émetteur.
		struct NkEmitterId {
				uint64 id = 0; ///< Valeur, zéro pour aucun.

				/// @brief Dit si l'identifiant désigne un émetteur.
				/// @return Vrai si oui.
				bool IsValid() const {
					return id != 0;
				}
		};

		// =========================================================================
		// Trail
		// =========================================================================
		/// @brief La description d'une traînée.
		struct NkTrailDesc {
				float32 width = 0.1f; ///< Largeur.
				float32 lifetime = 0.5f; ///< Durée de vie d'un point.
				uint32 maxPoints = 64; ///< Nombre maximal de points.
				NkVec4f colorStart = {1, 1, 1, 1}; ///< Couleur de tête.
				NkVec4f colorEnd = {1, 1, 1, 0}; ///< Couleur de queue.
				NkTexHandle texture; ///< Texture.
				NkBlendMode blend = NkBlendMode::NK_BlendMode_Additive; ///< Mélange.
				float32 minDistance = 0.05f; ///< distance min entre deux points
		};

		/// @brief L'identifiant d'une traînée.
		struct NkTrailId {
				uint64 id = 0; ///< Valeur, zéro pour aucune.

				/// @brief Dit si l'identifiant désigne une traînée.
				/// @return Vrai si oui.
				bool IsValid() const {
					return id != 0;
				}
		};

		// =========================================================================
		// Decal
		// =========================================================================
		/// @brief La description d'une décalcomanie.
		struct NkDecalDesc {
				NkMat4f transform; ///< position, orientation, taille
				NkTexHandle albedo; ///< Texture de couleur.
				NkTexHandle normal; ///< Carte de normales.
				float32 opacity = 1.f; ///< Opacité.
				float32 normalBlend = 0.5f; ///< Part des normales remplacées.
				float32 lifetime = -1.f; ///< -1 = permanent
				bool fadeOut = true; ///< Vrai pour disparaître en fondu.
				uint32 layerMask = 0xFFFFFFFF; ///< Calques qui reçoivent la décalcomanie.
		};

		/// @brief L'identifiant d'une décalcomanie.
		struct NkDecalId {
				uint64 id = 0; ///< Valeur, zéro pour aucune.

				/// @brief Dit si l'identifiant désigne une décalcomanie.
				/// @return Vrai si oui.
				bool IsValid() const {
					return id != 0;
				}
		};

		// =========================================================================
		// NkVFXSystem
		// =========================================================================
		/// @brief Le système des effets visuels : particules, traînées, décalcomanies et fluides.
		class NkVFXSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVFXSystem() = default;
				/// @brief Libère le système.
				~NkVFXSystem();

				/// @brief Initialise le système.
				/// @param device Périphérique.
				/// @param texLib Textures.
				/// @param mesh Système de maillages.
				/// @param shaderLib Bibliothèque de shaders.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkTextureLibrary *texLib, NkMeshSystem *mesh, NkShaderLibrary *shaderLib);
				/// @brief Libère les ressources.
				void Shutdown();

				// ── Émetteurs ─────────────────────────────────────────────────────────
				/// @brief Crée un émetteur.
				/// @param desc Description.
				/// @return Son identifiant.
				NkEmitterId CreateEmitter(const NkEmitterDesc &desc);
				/// @brief Détruit un émetteur.
				/// @param id Identifiant, remis à vide.
				void DestroyEmitter(NkEmitterId &id);
				/// @brief Déplace un émetteur.
				/// @param id Émetteur.
				/// @param pos Position.
				void SetEmitterPos(NkEmitterId id, NkVec3f pos);
				/// @brief Active ou coupe un émetteur.
				/// @param id Émetteur.
				/// @param on Vrai pour l'activer.
				void SetEmitterEnabled(NkEmitterId id, bool on);
				/// @brief Émet une salve.
				/// @param id Émetteur.
				/// @param count Nombre, zéro pour la salve de la description.
				void Burst(NkEmitterId id, uint32 count = 0);
				/// @brief Naissances decidees par l'appelant (reseau d'un bloc de fluide, temoins) :
				/// poussees tout de suite au stockage. Additif (2026-09-04).
				void SpawnBirths(NkEmitterId id, const NkParticleBirth *births, uint32 n);
				/// @brief La description d'un émetteur, modifiable.
				/// @param id Émetteur.
				/// @return La description, ou nul.
				NkEmitterDesc *GetEmitterDesc(NkEmitterId id);

				// ── Trails ────────────────────────────────────────────────────────────
				/// @brief Crée une traînée.
				/// @param desc Description.
				/// @return Son identifiant.
				NkTrailId CreateTrail(const NkTrailDesc &desc);
				/// @brief Détruit une traînée.
				/// @param id Identifiant.
				void DestroyTrail(NkTrailId &id);
				/// @brief Ajoute un point à une traînée.
				/// @param id Traînée.
				/// @param point Position.
				void AddTrailPoint(NkTrailId id, NkVec3f point);
				/// @brief Vide une traînée.
				/// @param id Traînée.
				void ClearTrail(NkTrailId id);

				// ── Decals ────────────────────────────────────────────────────────────
				/// @brief Pose une décalcomanie.
				/// @param desc Description.
				/// @return Son identifiant.
				NkDecalId SpawnDecal(const NkDecalDesc &desc);
				/// @brief Détruit une décalcomanie.
				/// @param id Identifiant.
				void DestroyDecal(NkDecalId &id);

				// ── Volumes de FLUIDE (fumee/feu, grille eulerienne) ─────────────────
				/// @brief Le systeme VFX POSSEDE le registre et l'avance dans son Update -- un
				/// seul appelant de StepAll par image. Le pont ECS (Noge) ne fait que
				/// DECLARER et POSITIONNER les volumes, comme NkParticleSystem laisse
				/// l'Update au renderer.
				/// ⚠️ Le registre est CPU PUR : il ne touche aucun device. C'est ce qui
				/// permet a un banc sans GPU d'eprouver StepAll, la fonction meme que
				/// l'Update ci-dessous appelle.
				NkFluidVolumeStore &FluidVolumes() {
					return mFluids;
				}

				/// @brief Le stockage des volumes de fluide.
				/// @return Le stockage.
				const NkFluidVolumeStore &FluidVolumes() const {
					return mFluids;
				}

				// ── Update & Render ───────────────────────────────────────────────────
				/// @brief Fait avancer les effets.
				/// @param dt Durée.
				/// @param cam Caméra.
				void Update(float32 dt, const NkCamera3DData &cam);
				/// @brief Dessine les effets.
				/// @param cmd Liste de commandes.
				/// @param cam Caméra.
				void Render(NkICommandBuffer *cmd, const NkCamera3DData &cam);
				/// @brief (24/12/2026, lot 6) LE MASQUE « RÉACTIF » POUR LE TAA : les mêmes instances que Render,
				/// dessinées dans la cible du mouvement (RGBA16F, passe « VfxReactif » de NkRendererImpl, `rp` sa passe
				/// de rendu) par le nuanceur ParticlesReactif, qui n'écrit que l'alpha, par MIN : moins la réactivité
				/// de chaque particule plus mince que deux pixels. pp_taa.frag.nksl y relève le poids de l'image
				/// courante. Faux : le nuanceur ou le pipeline manque (dit une fois) ; rien n'est dessiné, le TAA reste
				/// celui d'avant.
				bool RenderReactif(NkICommandBuffer *cmd, NkRenderPassHandle rp);

				// ── Stats ──────────────────────────────────────────────────────────────
				/// @brief LA MESURE (2026-09-04) : ou passent les millisecondes CPU d une image de
				/// particules -- naissance (recherche d un emplacement libre), integration
				/// (vie, vitesse, position, couleur), construction des sommets, envoi au GPU,
				/// emission des commandes. Quatre chiffres, pas une impression.
				struct NkVFXProfile {
						/// @brief Temps d'émission, de simulation, de construction, d'envoi et de dessin, en millisecondes.
						float32 spawnMs = 0.f, simMs = 0.f, buildMs = 0.f, uploadMs = 0.f, drawMs = 0.f;
						/// @brief Particules vivantes, émises et octets envoyés.
						uint32 alive = 0, spawned = 0, uploadBytes = 0;
				};

				/// @brief Les mesures de la dernière image.
				/// @return Les mesures.
				const NkVFXProfile &Profile() const {
					return mProfile;
				}

				/// @brief Le nombre de particules vivantes.
				/// @return Le compte.
				uint32 GetActiveParticleCount() const {
					return mTotalParticles;
				}

				/// @brief (24/12/2026, lot 6) vrai si un émetteur a des instances à tirer à cette image : le critère
				/// de Render (DrawCount), pas GetActiveParticleCount, qui n'est tenu que par Update (un stockage fourni
				/// par l'appelant, comme l'atelier des effets de Nogee, avance sans lui : mesuré, le compte restait à
				/// 0).
				bool HasInstancesToDraw() const;

				/// @brief Le nombre d'émetteurs actifs.
				/// @return Le compte.
				uint32 GetActiveEmitterCount() const {
					return (uint32)mEmitters.Size();
				}

			private:
				// ── Particule (CPU) ───────────────────────────────────────────────────
				struct Emitter {
						NkEmitterId id;
						NkEmitterDesc desc;
						float32 spawnAccum = 0.f;
						bool enabled = true;
						NkDescSetHandle texSet; // la texture de l'emetteur (ou le repli), binding 1 (2026-09-04)
						// L'ETAT vit derriere l'interface (2026-09-04, plan (B)) : CPU SoA aujourd'hui,
						// GPU SSBO quand il sera livre. Le dessin ne lit que InstanceBuffer()/DrawCount().
						NkIParticleStore *store = nullptr;
						NkSimTarget resolved = NkSimTarget::NK_SimTarget_CPU; // ce que AUTO a donne, dit une fois
						NkVector<NkParticleBirth> births; // les naissances de l'image, poussees d'un coup
				};

				struct TrailPoint {
						NkVec3f pos;
						float32 time;
				};

				struct Trail {
						NkTrailId id;
						NkTrailDesc desc;
						NkVector<TrailPoint> points;
						NkBufferHandle vbo;
				};

				struct Decal {
						NkDecalId id;
						NkDecalDesc desc;
						float32 age = 0.f;
				};

				NkIDevice *mDevice = nullptr;
				NkShaderLibrary *mShaderLib = nullptr; // shader des particules (2026-09-04)
				NkTextureLibrary *mTexLib = nullptr;
				NkMeshSystem *mMesh = nullptr;

				NkFluidVolumeStore mFluids; // les volumes de fumee/feu (2026-09-06)
				NkVector<Emitter *> mEmitters;
				NkVector<Trail *> mTrails;
				NkVector<Decal *> mDecals;
				uint64 mNextId = 1;
				uint32 mTotalParticles = 0;

				// Un pipeline par famille de melange (2026-09-04) : NkEmitterDesc::blend
				// etait declare et jamais lu -- tout partait en Additive. Trois familles
				// que NkBlendDesc sait fabriquer : [0] Additive, [1] Alpha, [2] Opaque.
				NkPipelineHandle mPipeParticle[3];
				// Borne 2 (2026-09-04) : NkEmitterDesc::texture etait declaree et jamais lue.
				// Un layout {binding 1 : image+sampler} partage par les trois pipelines, un
				// descripteur par emetteur, et un repli (disque doux blanc 32x32) DIT une fois.
				NkDescSetHandle mTexLayout;
				NkVFXProfile mProfile;
				NkBufferHandle mQuadVB; // les six coins du quad, statiques, binding 0 -- partages par tous les
										// emetteurs (2026-09-04)
				NkTexHandle mFallbackTex;
				NkPipelineHandle PipelineFor(NkBlendMode mode);
				bool mBlendFallbackReported[8] = {};
				NkPipelineHandle mPipeTrail;
				NkPipelineHandle mPipeDecal;
				// (24/12/2026, lot 6) le masque réactif (RenderReactif) : créés à la première demande
				NkPipelineHandle mPipeReactif;
				bool mReactifEssaye = false;

				void UpdateEmitter(Emitter *e, float32 dt, const NkCamera3DData &cam);
				void SpawnParticle(Emitter *e);
				void RenderEmitter(NkICommandBuffer *cmd, Emitter *e, const NkCamera3DData &cam);
				void UpdateTrail(Trail *t, float32 dt);
				void RenderTrail(NkICommandBuffer *cmd, Trail *t, const NkCamera3DData &cam);
				void RenderDecals(NkICommandBuffer *cmd);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVFXSYSTEM_H__
