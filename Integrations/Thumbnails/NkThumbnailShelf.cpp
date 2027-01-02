/**
 * @file NkThumbnailShelf.cpp
 * @brief Prête une texture à chaque vignette visible (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "Thumbnails/NkThumbnailShelf.h"

#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace thumbnails {

		void NkThumbnailShelf::Bind(NkThumbnailUpload upload, void *user, uint32 firstTexture, uint32 count) {
			mUpload = upload;
			mUser = user;
			mFirst = firstTexture;
			mCount = count;
		}

		void NkThumbnailShelf::Open(const char *folder, const char *cache) {
			mShown.Clear();
			for (usize i = 0; i < mSlots.Size(); ++i) {
				mSlots[i] = Slot();
			}
			mStore.Open(folder, cache);
		}

		void NkThumbnailShelf::Close() {
			mStore.Close();
			mShown.Clear();
			for (usize i = 0; i < mSlots.Size(); ++i) {
				mSlots[i] = Slot();
			}
		}

		int32 NkThumbnailShelf::FreeSlot() {
			for (usize i = 0; i < mSlots.Size(); ++i) {
				if (mSlots[i].rank < 0) {
					return static_cast<int32>(i);
				}
			}
			if (mSlots.Size() < mCount) {
				mSlots.PushBack(Slot());
				return static_cast<int32>(mSlots.Size()) - 1;
			}
			if (mSlots.Empty()) {
				return -1;
			}
			usize oldest = 0u;
			for (usize i = 1u; i < mSlots.Size(); ++i) {
				if (mSlots[i].order < mSlots[oldest].order) {
					oldest = i;
				}
			}
			mShown[static_cast<usize>(mSlots[oldest].rank)] = Shown(); // elle se redemandera si sa carte revient
			return static_cast<int32>(oldest);
		}

		void NkThumbnailShelf::Receive() {
			int32 rank = -1;
			NkThumbnailImage image;
			if (mUpload == nullptr || !mStore.Receive(rank, image)) {
				return;
			}
			while (static_cast<int32>(mShown.Size()) <= rank) {
				mShown.PushBack(Shown());
			}
			mShown[static_cast<usize>(rank)].isAsked = false;
			if (image.width == 0) { // le fichier n'a plus d'image : il reprend son icône
				if (mShown[static_cast<usize>(rank)].slot >= 0) {
					mSlots[static_cast<usize>(mShown[static_cast<usize>(rank)].slot)] = Slot();
				}
				mShown[static_cast<usize>(rank)] = Shown();
				mShown[static_cast<usize>(rank)].isAsked = true; // le magasin le refait seul si le fichier change
				return;
			}
			if (mShown[static_cast<usize>(rank)].slot < 0) {
				const int32 slot = FreeSlot();
				if (slot < 0) {
					return;
				}
				mSlots[static_cast<usize>(slot)].rank = rank;
				mShown[static_cast<usize>(rank)].slot = slot;
			}
			Shown &shown = mShown[static_cast<usize>(rank)];
			mSlots[static_cast<usize>(shown.slot)].order = ++mOrder;
			const NkElapsedTime start = NkChrono::Now();
			if (mUpload(mUser, mFirst + static_cast<uint32>(shown.slot), image.rgba.Data(), image.width,
						image.height)) {
				shown.width = image.width;
				shown.height = image.height;
			}
			const float64 spent = (NkChrono::Now() - start).ToMilliseconds();
			mWorst = spent > mWorst ? spent : mWorst;
		}

		bool NkThumbnailShelf::Show(const char *path, int32 side, NkThumbnailShown &out) {
			if (mUpload == nullptr) {
				return false;
			}
			const int32 rank = mStore.Want(path, side);
			if (rank < 0) {
				return false;
			}
			while (static_cast<int32>(mShown.Size()) <= rank) {
				mShown.PushBack(Shown());
			}
			Shown &shown = mShown[static_cast<usize>(rank)];
			if (shown.slot < 0 || shown.width <= 0) {
				if (!shown.isAsked) {
					shown.isAsked = true;
					mStore.Again(rank);
				}
				return false;
			}
			mSlots[static_cast<usize>(shown.slot)].order = ++mOrder;
			out.texture = mFirst + static_cast<uint32>(shown.slot);
			out.width = shown.width;
			out.height = shown.height;
			return true;
		}

		float64 NkThumbnailShelf::TakeWorstUpload() {
			const float64 worst = mWorst;
			mWorst = 0.0;
			return worst;
		}

	} // namespace thumbnails
} // namespace nkentseu
