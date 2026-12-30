/**
 * @file NkCommandPool.h
 * @brief Réserve de tampons de commandes réutilisés d'une image à l'autre, sans new ni delete.
 * @details Pool de command buffers : évite les new/delete à chaque frame.
 *
 *          Principe : Acquire() retourne un CB libre (ou en crée un nouveau),
 *          Release() le remet dans le pool libre, Reset() détruit tout.
 *
 *          Utilisation typique (par frame) :
 *            auto* cmd = mPool.Acquire();
 *            cmd->Begin();
 *            // ... record ...
 *            cmd->End();
 *            device->Submit(&cmd, 1, fence);
 *            // Après WaitFence :
 *            mPool.Release(cmd);
 *
 *          Thread-safety : Acquire/Release sont protégés par mutex.
 * @ingroup RHIModule
 * @note Commands/NkCommandPool.h et Core/NkCommandPool.h sont deux copies identiques ; NkRHI.h inclut celle de
 *       Commands/.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_COMMANDS_NKCOMMANDPOOL_H__
#define __NKENTSEU_NKRHI_COMMANDS_NKCOMMANDPOOL_H__
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKThreading/NkMutex.h"

namespace nkentseu {

	/**
	 * @class NkCommandPool
	 * @brief Réserve de tampons de commandes : Acquire en donne un libre (ou en crée un), Release le rend.
	 * @note Acquire, Release, ReleaseAll et Reset prennent un verrou ; la réserve se déplace mais ne se copie pas.
	 */
	class NkCommandPool {
		public:
			// ── Construction ──────────────────────────────────────────────────────────
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkCommandPool() = default;

			/// @brief Construit une réserve vide pour un device et un type de tampon de commandes.
			/// @param device Device qui crée et détruit les tampons ; doit vivre plus longtemps que la réserve.
			/// @param type Type des tampons servis.
			explicit NkCommandPool(NkIDevice *device,
								   NkCommandBufferType type = NkCommandBufferType::NK_CommandBufferType_Graphics)
				: mDevice(device), mType(type) {
			}

			/// @brief Rend tous les tampons au device (Reset).
			~NkCommandPool() {
				Reset();
			}

			/// @brief Non-copiable, déplaçable
			NkCommandPool(const NkCommandPool &) = delete;
			/// @brief Affectation par copie interdite.
			NkCommandPool &operator=(const NkCommandPool &) = delete;

			/// @brief Déplace une réserve : l'autre perd son device et ses tampons.
			/// @param o Réserve vidée.
			NkCommandPool(NkCommandPool &&o) noexcept
				: mDevice(o.mDevice), mType(o.mType), mFree(traits::NkMove(o.mFree)),
				  mInFlight(traits::NkMove(o.mInFlight)) {
				o.mDevice = nullptr;
			}

			// ── Init tardive (si construit par défaut) ─────────────────────────────
			/**
			 * @fn Init
			 * @brief Attache la réserve à un périphérique, quand elle a été construite par défaut.
			 * @param device Périphérique qui crée les tampons.
			 * @param type   Sorte des tampons créés.
			 */
			void Init(NkIDevice *device,
					  NkCommandBufferType type = NkCommandBufferType::NK_CommandBufferType_Graphics) {
				mDevice = device;
				mType = type;
			}

			// ── Acquire : obtenir un CB prêt à l'emploi (Reset() appelé dessus) ───
			/**
			 * @fn Acquire
			 * @brief Donne un tampon prêt à enregistrer : un libre remis à zéro, sinon un neuf.
			 * @return Le tampon, compté « en vol » jusqu'à Release.
			 */
			NkICommandBuffer *Acquire() {
				threading::NkScopedLockMutex lock(mMutex);
				NkICommandBuffer *cb = nullptr;
				if (!mFree.IsEmpty()) {
					cb = mFree.Back();
					mFree.PopBack();
					cb->Reset();
				} else {
					cb = mDevice->CreateCommandBuffer(mType);
				}
				mInFlight.PushBack(cb);
				return cb;
			}

			// ── Release : remettre un CB terminé dans le pool libre ───────────────
			/**
			 * @fn Release
			 * @brief Rend un tampon à la réserve, une fois que le GPU l'a exécuté (après WaitFence).
			 * @param cb Tampon obtenu par Acquire ; ignoré s'il n'est pas en vol.
			 */
			void Release(NkICommandBuffer *cb) {
				threading::NkScopedLockMutex lock(mMutex);
				for (usize i = 0; i < mInFlight.Size(); i++) {
					if (mInFlight[i] == cb) {
						mInFlight.Erase(mInFlight.Begin() + i);
						mFree.PushBack(cb);
						break;
					}
				}
			}

			// ── ReleaseAll : libérer tous les CBs en vol (après WaitIdle) ─────────
			/**
			 * @fn ReleaseAll
			 * @brief Rend à la réserve tous les tampons en vol (après un WaitIdle).
			 */
			void ReleaseAll() {
				threading::NkScopedLockMutex lock(mMutex);
				for (usize i = 0; i < mInFlight.Size(); i++)
					mFree.PushBack(mInFlight[i]);
				mInFlight.Clear();
			}

			// ── Reset : détruire tous les CBs (à l'arrêt du device) ──────────────
			/**
			 * @fn Reset
			 * @brief Détruit tous les tampons, libres et en vol (à l'arrêt du périphérique) ; appelé par le
			 * destructeur.
			 */
			void Reset() {
				if (!mDevice)
					return;
				threading::NkScopedLockMutex lock(mMutex);
				for (usize i = 0; i < mInFlight.Size(); i++)
					mDevice->DestroyCommandBuffer(mInFlight[i]);
				for (usize i = 0; i < mFree.Size(); i++)
					mDevice->DestroyCommandBuffer(mFree[i]);
				mInFlight.Clear();
				mFree.Clear();
			}

			// ── Stats ─────────────────────────────────────────────────────────────
			/**
			 * @fn FreeCount
			 * @brief Compte les tampons libres.
			 * @return Leur nombre.
			 */
			uint32 FreeCount() const {
				return (uint32)mFree.Size();
			}

			/**
			 * @fn InFlightCount
			 * @brief Compte les tampons en vol (acquis, pas encore rendus).
			 * @return Leur nombre.
			 */
			uint32 InFlightCount() const {
				return (uint32)mInFlight.Size();
			}

			/**
			 * @fn TotalCount
			 * @brief Compte tous les tampons de la réserve.
			 * @return Libres plus en vol.
			 */
			uint32 TotalCount() const {
				return FreeCount() + InFlightCount();
			}

		private:
			NkIDevice *mDevice = nullptr;
			NkCommandBufferType mType = NkCommandBufferType::NK_CommandBufferType_Graphics;
			mutable threading::NkMutex mMutex;
			NkVector<NkICommandBuffer *> mFree;
			NkVector<NkICommandBuffer *> mInFlight;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_COMMANDS_NKCOMMANDPOOL_H__
