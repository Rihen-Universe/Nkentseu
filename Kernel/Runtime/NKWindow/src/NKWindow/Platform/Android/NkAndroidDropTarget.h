/**
 * @file NkAndroidDropTarget.h
 * @brief Façade Android de la cible de glisser-déposer.
 * @details Android drag and drop target facade
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKANDROIDDROPTARGET_H__
#define __NKENTSEU_NKWINDOW_NKANDROIDDROPTARGET_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)

#include "NKEvent/NkWindowId.h"
#include "NKEvent/NkDropEvent.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"

namespace nkentseu {

	/// @brief Cible de dépôt d'une fenêtre sur cette plateforme : reçoit les glisser-déposer du système et appelle les
	///        rappels de l'application.
	class NkAndroidDropTarget {
		public:
			/// @brief Rappel appelé quand des fichiers sont déposés.
			using DropFileCallback = NkFunction<void(const NkDropFileEvent &)>;
			/// @brief Rappel appelé quand un texte est déposé.
			using DropTextCallback = NkFunction<void(const NkDropTextEvent &)>;
			/// @brief Rappel appelé quand un glisser entre dans la fenêtre.
			using DropEnterCallback = NkFunction<void(const NkDropEnterEvent &)>;
			/// @brief Rappel appelé pendant qu'un glisser survole la fenêtre.
			using DropOverCallback = NkFunction<void(const NkDropOverEvent &)>;
			/// @brief Rappel appelé quand un glisser quitte la fenêtre.
			using DropLeaveCallback = NkFunction<void(const NkDropLeaveEvent &)>;

			/// @brief Construit la cible et l'inscrit pour une fenêtre.
			/// @param windowId Fenêtre servie ; NK_INVALID_WINDOW_ID : aucune pour l'instant.
			explicit NkAndroidDropTarget(NkWindowId windowId = NK_INVALID_WINDOW_ID) {
				BindWindow(windowId);
			}

			/// @brief Retire la cible du registre des fenêtres.
			~NkAndroidDropTarget() {
				UnbindWindow();
			}

			/// @brief Copie interdite.
			NkAndroidDropTarget(const NkAndroidDropTarget &) = delete;
			/// @brief Affectation par copie interdite.
			NkAndroidDropTarget &operator=(const NkAndroidDropTarget &) = delete;

			/// @brief Inscrit la cible pour une fenêtre, après l'avoir retirée de la précédente.
			/// @param windowId Fenêtre servie ; NK_INVALID_WINDOW_ID : la cible reste sans fenêtre.
			void BindWindow(NkWindowId windowId) {
				UnbindWindow();
				if (windowId == NK_INVALID_WINDOW_ID) {
					return;
				}

				NkScopedSpinLock lock(RegistryMutex());
				Registry()[windowId] = this;
				mWindowId = windowId;
			}

			/// @brief Retire la cible du registre des fenêtres.
			void UnbindWindow() {
				if (mWindowId == NK_INVALID_WINDOW_ID) {
					return;
				}

				NkScopedSpinLock lock(RegistryMutex());
				auto &map = Registry();
				auto *val = map.Find(mWindowId);
				if (val && *val == this) {
					map.Erase(mWindowId);
				}
				mWindowId = NK_INVALID_WINDOW_ID;
			}

			/// @brief Fenêtre servie par la cible.
			/// @return L'identifiant, ou NK_INVALID_WINDOW_ID.
			NkWindowId GetWindowId() const {
				return mWindowId;
			}

			/// @brief Pose le rappel des fichiers déposés.
			/// @param cb Rappel à appeler.
			void SetDropFileCallback(DropFileCallback cb) {
				mDropFile = traits::NkMove(cb);
			}

			/// @brief Pose le rappel du texte déposé.
			/// @param cb Rappel à appeler.
			void SetDropTextCallback(DropTextCallback cb) {
				mDropText = traits::NkMove(cb);
			}

			/// @brief Pose le rappel de l'entrée d'un glisser.
			/// @param cb Rappel à appeler.
			void SetDropEnterCallback(DropEnterCallback cb) {
				mDropEnter = traits::NkMove(cb);
			}

			/// @brief Pose le rappel du survol d'un glisser.
			/// @param cb Rappel à appeler.
			void SetDropOverCallback(DropOverCallback cb) {
				mDropOver = traits::NkMove(cb);
			}

			/// @brief Pose le rappel de la sortie d'un glisser.
			/// @param cb Rappel à appeler.
			void SetDropLeaveCallback(DropLeaveCallback cb) {
				mDropLeave = traits::NkMove(cb);
			}

			/// @brief Reçoit de la plateforme l'entrée d'un glisser et émet l'événement d'entrée.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @param numItems Nombre d'éléments glissés.
			/// @param hasText Vrai si le glisser porte du texte.
			/// @param hasImage Vrai si le glisser porte une image.
			void OnDragStarted(float x, float y, uint32 numItems, bool hasText, bool hasImage) {
				NkDropEnterData data{};
				data.x = static_cast<int32>(x);
				data.y = static_cast<int32>(y);
				data.numFiles = numItems;
				data.hasText = hasText;
				data.hasImage = hasImage;
				EmitDropEnter(data);
			}

			/// @brief Reçoit de la plateforme le survol d'un glisser et émet l'événement de survol.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			void OnDragLocation(float x, float y) {
				NkDropOverData data{};
				data.x = static_cast<int32>(x);
				data.y = static_cast<int32>(y);
				EmitDropOver(data);
			}

			/// @brief Reçoit de la plateforme la sortie d'un glisser et émet l'événement de sortie.
			void OnDragLeft() {
				EmitDropLeave();
			}

			/// @brief Reçoit de la plateforme des fichiers déposés et émet l'événement de dépôt.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @param paths Fichiers déposés.
			void OnDropFiles(float x, float y, const NkVector<NkString> &paths) {
				NkDropFileData data{};
				data.x = static_cast<int32>(x);
				data.y = static_cast<int32>(y);
				data.paths = paths;
				EmitDropFiles(data);
			}

			/// @brief Reçoit de la plateforme un texte déposé et émet l'événement de dépôt.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @param text Texte déposé.
			/// @param mimeType Type du texte.
			void OnDropText(float x, float y, const NkString &text, const NkString &mimeType = "text/plain") {
				NkDropTextData data{};
				data.x = static_cast<int32>(x);
				data.y = static_cast<int32>(y);
				data.text = text;
				data.mimeType = mimeType;
				EmitDropText(data);
			}

			/// @brief Retrouve la cible inscrite pour une fenêtre.
			/// @param windowId Fenêtre.
			/// @return La cible, ou nullptr si aucune n'est inscrite.
			static NkAndroidDropTarget *FindTarget(NkWindowId windowId) {
				if (windowId == NK_INVALID_WINDOW_ID) {
					return nullptr;
				}
				NkScopedSpinLock lock(RegistryMutex());
				auto &map = Registry();
				auto *val = map.Find(windowId);
				return val ? *val : nullptr;
			}

			/// @brief Transmet l'entrée d'un glisser à la cible de la fenêtre.
			/// @param windowId Fenêtre visée.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @param numItems Nombre d'éléments glissés.
			/// @param hasText Vrai si le glisser porte du texte.
			/// @param hasImage Vrai si le glisser porte une image.
			/// @return false si aucune cible n'est inscrite pour cette fenêtre.
			static bool DispatchDragEnter(NkWindowId windowId, float x, float y, uint32 numItems, bool hasText,
										  bool hasImage) {
				NkAndroidDropTarget *target = FindTarget(windowId);
				if (!target) {
					return false;
				}
				target->OnDragStarted(x, y, numItems, hasText, hasImage);
				return true;
			}

			/// @brief Transmet le survol d'un glisser à la cible de la fenêtre.
			/// @param windowId Fenêtre visée.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @return false si aucune cible n'est inscrite pour cette fenêtre.
			static bool DispatchDragOver(NkWindowId windowId, float x, float y) {
				NkAndroidDropTarget *target = FindTarget(windowId);
				if (!target) {
					return false;
				}
				target->OnDragLocation(x, y);
				return true;
			}

			/// @brief Transmet la sortie d'un glisser à la cible de la fenêtre.
			/// @param windowId Fenêtre visée.
			/// @return false si aucune cible n'est inscrite pour cette fenêtre.
			static bool DispatchDragLeave(NkWindowId windowId) {
				NkAndroidDropTarget *target = FindTarget(windowId);
				if (!target) {
					return false;
				}
				target->OnDragLeft();
				return true;
			}

			/// @brief Transmet un texte déposé à la cible de la fenêtre.
			/// @param windowId Fenêtre visée.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @param text Texte déposé.
			/// @param mimeType Type du texte.
			/// @return false si aucune cible n'est inscrite pour cette fenêtre.
			static bool DispatchDropText(NkWindowId windowId, float x, float y, const NkString &text,
										 const NkString &mimeType) {
				NkAndroidDropTarget *target = FindTarget(windowId);
				if (!target) {
					return false;
				}
				target->OnDropText(x, y, text, mimeType.Empty() ? "text/plain" : mimeType);
				return true;
			}

			/// @brief Transmet des fichiers déposés à la cible de la fenêtre.
			/// @param windowId Fenêtre visée.
			/// @param x Abscisse dans la fenêtre.
			/// @param y Ordonnée dans la fenêtre.
			/// @return false si aucune cible n'est inscrite pour cette fenêtre.
			static bool DispatchDropFiles(NkWindowId windowId, float x, float y, const NkVector<NkString> &paths) {
				NkAndroidDropTarget *target = FindTarget(windowId);
				if (!target) {
					return false;
				}
				target->OnDropFiles(x, y, paths);
				return true;
			}

		private:
			static NkUnorderedMap<NkWindowId, NkAndroidDropTarget *> &Registry() {
				static NkUnorderedMap<NkWindowId, NkAndroidDropTarget *> map;
				if (map.BucketCount() == 0) {
					map.Rehash(32);
				}
				return map;
			}

			static NkSpinLock &RegistryMutex() {
				static NkSpinLock mutex;
				return mutex;
			}

			void EmitDropEnter(const NkDropEnterData &data) {
				if (mDropEnter) {
					mDropEnter(NkDropEnterEvent(data));
				}
			}

			void EmitDropOver(const NkDropOverData &data) {
				if (mDropOver) {
					mDropOver(NkDropOverEvent(data));
				}
			}

			void EmitDropLeave() {
				if (mDropLeave) {
					mDropLeave(NkDropLeaveEvent());
				}
			}

			void EmitDropFiles(const NkDropFileData &data) {
				if (mDropFile) {
					mDropFile(NkDropFileEvent(data));
				}
			}

			void EmitDropText(const NkDropTextData &data) {
				if (mDropText) {
					mDropText(NkDropTextEvent(data));
				}
			}

			NkWindowId mWindowId = NK_INVALID_WINDOW_ID;

			DropFileCallback mDropFile;
			DropTextCallback mDropText;
			DropEnterCallback mDropEnter;
			DropOverCallback mDropOver;
			DropLeaveCallback mDropLeave;
	};

	/// @brief Nom commun de la cible de dépôt de cette plateforme.
	using NkAndroidDropImpl = NkAndroidDropTarget;

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_ANDROID

#endif // __NKENTSEU_NKWINDOW_NKANDROIDDROPTARGET_H__
