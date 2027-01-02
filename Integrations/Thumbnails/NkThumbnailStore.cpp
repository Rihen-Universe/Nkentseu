/**
 * @file NkThumbnailStore.cpp
 * @brief Le magasin des vignettes : la file, le fil de travail, le dossier (voir l'en-tête).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2027 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "Thumbnails/NkThumbnailStore.h"

#include "NKContainers/Utilities/NkSort.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkFileSystem.h"
#include "NKImage/Core/NkImage.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKThreading/NkScopedLock.h"
#include "NKTime/NkChrono.h"
#include "Thumbnails/NkThumbnailStudio.h"

namespace nkentseu {
	namespace thumbnails {

		namespace {
			/// À augmenter quand le studio change de rendu : les vignettes gardées se refont.
			constexpr uint32 kVersion = 3u;
			constexpr uint32 kMagic = 0x474B564Eu; ///< « NVKG »
			constexpr int32 kKeptSide = 256;	   ///< le plus grand côté gardé
			constexpr int32 kSmallestSide = 16;
			constexpr int64 kCheckEach = 1000;	  ///< millisecondes entre deux vérifications d'un fichier
			constexpr uint32 kStillWanted = 400u; ///< demandes après lesquelles une carte n'est plus visible
			constexpr nk_int64 kHeaviest = 400ll * 1024 * 1024; ///< un fichier plus lourd garde son icône
			constexpr nk_int64 kFolderLimit = 256ll * 1024 * 1024;

			using Lock = threading::NkScopedLock<threading::NkMutex>;

			uint64 Mix(uint64 hash, uint64 value) {
				for (int32 i = 0; i < 8; ++i) {
					hash = (hash ^ ((value >> (i * 8)) & 255u)) * 1099511628211ull;
				}
				return hash;
			}

			uint64 KeyOf(const char *path) {
				uint64 hash = 14695981039346656037ull;
				for (const char *c = path; *c != '\0'; ++c) {
					const char letter = *c == '\\' ? '/' : *c; // le même fichier, écrit des deux façons
					hash = (hash ^ static_cast<uint8>(letter)) * 1099511628211ull;
				}
				return hash;
			}

			/// Les dates et les tailles d'un fichier et de ses sources, en un nombre.
			uint64 StampOf(const NkString &path, const NkVector<NkString> &sources) {
				uint64 hash = Mix(14695981039346656037ull, kVersion);
				if (NkThumbnailMutation("dates")) {
					return hash;
				}
				hash = Mix(hash, static_cast<uint64>(NkFileSystem::GetLastWriteTime(path.CStr())));
				hash = Mix(hash, static_cast<uint64>(NkFile::GetFileSize(path.CStr())));
				for (usize i = 0; i < sources.Size(); ++i) {
					hash = Mix(hash, static_cast<uint64>(NkFileSystem::GetLastWriteTime(sources[i].CStr())));
					hash = Mix(hash, static_cast<uint64>(NkFile::GetFileSize(sources[i].CStr())));
				}
				return hash;
			}

			int64 Milliseconds() {
				return static_cast<int64>(NkChrono::Now().ToMilliseconds());
			}

			/// Réduit une vignette à `side` de côté, sans assombrir ses bords transparents.
			NkThumbnailImage Reduced(const NkThumbnailImage &from, int32 side) {
				const int32 longest = from.width > from.height ? from.width : from.height;
				if (longest <= side) {
					return from;
				}
				NkThumbnailImage out;
				out.width = from.width * side / longest > 0 ? from.width * side / longest : 1;
				out.height = from.height * side / longest > 0 ? from.height * side / longest : 1;
				out.rgba.Resize(static_cast<usize>(out.width) * static_cast<usize>(out.height) * 4u);
				const float32 stepX = static_cast<float32>(from.width) / static_cast<float32>(out.width);
				const float32 stepY = static_cast<float32>(from.height) / static_cast<float32>(out.height);
				for (int32 y = 0; y < out.height; ++y) {
					const float32 y0 = static_cast<float32>(y) * stepY;
					const float32 y1 = y0 + stepY;
					for (int32 x = 0; x < out.width; ++x) {
						const float32 x0 = static_cast<float32>(x) * stepX;
						const float32 x1 = x0 + stepX;
						float32 sum[4] = {0.f, 0.f, 0.f, 0.f};
						float32 total = 0.f;
						for (int32 j = static_cast<int32>(y0); j < from.height && static_cast<float32>(j) < y1; ++j) {
							const float32 top = static_cast<float32>(j) > y0 ? static_cast<float32>(j) : y0;
							const float32 low = static_cast<float32>(j + 1) < y1 ? static_cast<float32>(j + 1) : y1;
							for (int32 i = static_cast<int32>(x0); i < from.width && static_cast<float32>(i) < x1;
								 ++i) {
								const float32 left = static_cast<float32>(i) > x0 ? static_cast<float32>(i) : x0;
								const float32 end = static_cast<float32>(i + 1) < x1 ? static_cast<float32>(i + 1) : x1;
								const float32 part = (low - top) * (end - left);
								const uint8 *p = from.rgba.Data() + static_cast<usize>(j * from.width + i) * 4u;
								const float32 alpha = part * static_cast<float32>(p[3]);
								sum[0] += alpha * static_cast<float32>(p[0]);
								sum[1] += alpha * static_cast<float32>(p[1]);
								sum[2] += alpha * static_cast<float32>(p[2]);
								sum[3] += alpha;
								total += part;
							}
						}
						uint8 *o = out.rgba.Data() + static_cast<usize>(y * out.width + x) * 4u;
						for (int32 k = 0; k < 3; ++k) {
							o[k] = sum[3] > 0.f ? static_cast<uint8>(sum[k] / sum[3] + 0.5f) : uint8(0);
						}
						o[3] = static_cast<uint8>(sum[3] / total + 0.5f);
					}
				}
				return out;
			}

			// ─── Le fichier gardé : des nombres de quatre octets, des textes, puis l'image en QOI ────

			void Put(NkVector<uint8> &to, uint32 value) {
				for (int32 i = 0; i < 4; ++i) {
					to.PushBack(static_cast<uint8>((value >> (i * 8)) & 255u));
				}
			}

			void Put(NkVector<uint8> &to, const NkString &text) {
				Put(to, static_cast<uint32>(text.Size()));
				for (usize i = 0; i < text.Size(); ++i) {
					to.PushBack(static_cast<uint8>(text[i]));
				}
			}

			/// Lit un fichier gardé morceau par morceau ; `isWhole` tombe à faux dès qu'il en manque.
			struct Cursor {
					const NkVector<uint8> &bytes;
					usize at = 0u;
					bool isWhole = true;

					uint32 Number() {
						if (at + 4u > bytes.Size()) {
							isWhole = false;
							return 0u;
						}
						uint32 value = 0u;
						for (usize i = 0; i < 4u; ++i) {
							value |= static_cast<uint32>(bytes[at + i]) << (i * 8u);
						}
						at += 4u;
						return value;
					}

					NkString Text() {
						const usize size = Number();
						if (size > bytes.Size() - at) {
							isWhole = false;
							return NkString();
						}
						const NkString text(reinterpret_cast<const char *>(bytes.Data() + at), size);
						at += size;
						return text;
					}
			};

		} // namespace

		NkThumbnailStore::~NkThumbnailStore() {
			Close();
		}

		void NkThumbnailStore::Open(const char *folder, const char *cache) {
			Close();
			mFolder = NkString(folder != nullptr ? folder : "");
			mCache = NkString(cache != nullptr ? cache : "");
			mStop.Store(false);
			mThread = memory::NkMakeUnique<threading::NkThread>([this](void *) { Work(); });
			if (mThread) {
				mThread->SetName("vignettes");
				mThread->SetPriority(-1); // l'interface passe d'abord
			}
		}

		void NkThumbnailStore::Close() {
			mStop.Store(true);
			if (mThread) {
				mThread->Join();
				mThread.Reset();
			}
			mEntries.Clear();
			mKnown.Clear();
			mCounts = NkThumbnailCounts();
			mOrder = 0u;
		}

		int32 NkThumbnailStore::Want(const char *path, int32 side) {
			if (!mThread || path == nullptr || NkThumbnailKindOf(path) == NkThumbnailKind::NK_ThumbnailKind_None) {
				return -1;
			}
			const uint64 key = KeyOf(path);
			side = side < kSmallestSide ? kSmallestSide : (side > kKeptSide ? kKeptSide : side);
			int32 rank = 0;
			while (rank < static_cast<int32>(mKnown.Size()) && mKnown[static_cast<usize>(rank)] != key) {
				++rank;
			}
			const bool isNew = rank == static_cast<int32>(mKnown.Size());
			if (!mMutex.TryLock()) {
				return isNew ? -1 : rank; // le fil de travail écrit : la demande repassera à l'image suivante
			}
			++mOrder;
			if (isNew) {
				Entry e;
				e.path = NkString(path);
				e.key = key;
				mEntries.PushBack(e);
				mKnown.PushBack(key);
			}
			Entry &e = mEntries[static_cast<usize>(rank)];
			e.wanted = mOrder;
			e.side = side;
			if (e.state == NkState::NK_State_Done && e.madeSide != side && !e.isEmpty) {
				e.state = NkState::NK_State_Waiting; // la carte a changé de taille
			}
			mMutex.Unlock();
			return rank;
		}

		bool NkThumbnailStore::Receive(int32 &rank, NkThumbnailImage &image) {
			if (!mMutex.TryLock()) {
				return false;
			}
			bool isFound = false;
			for (usize i = 0; i < mEntries.Size() && !isFound; ++i) {
				if (mEntries[i].hasDelivery) {
					mEntries[i].hasDelivery = false;
					rank = static_cast<int32>(i);
					image = traits::NkMove(mEntries[i].image);
					mEntries[i].image = NkThumbnailImage();
					isFound = true;
				}
			}
			mMutex.Unlock();
			return isFound;
		}

		void NkThumbnailStore::Again(int32 rank) {
			const Lock lock(mMutex);
			if (rank >= 0 && rank < static_cast<int32>(mEntries.Size())) {
				Entry &e = mEntries[static_cast<usize>(rank)];
				if (e.state == NkState::NK_State_Done) {
					e.state = NkState::NK_State_Waiting;
				}
			}
		}

		NkThumbnailCounts NkThumbnailStore::Counts() {
			const Lock lock(mMutex);
			NkThumbnailCounts counts = mCounts;
			for (usize i = 0; i < mEntries.Size(); ++i) {
				counts.waiting += mEntries[i].state != NkState::NK_State_Done || mEntries[i].hasDelivery ? 1u : 0u;
			}
			return counts;
		}

		void NkThumbnailStore::Work() {
			TrimFolder();
			while (!mStop.Load()) {
				bool isCheck = false;
				const int32 rank = Pick(isCheck);
				if (rank < 0) {
					NkChrono::SleepMilliseconds(30);
				} else if (isCheck) {
					Check(rank);
				} else {
					Make(rank);
				}
			}
		}

		int32 NkThumbnailStore::Pick(bool &isCheck) {
			const int64 now = Milliseconds();
			const Lock lock(mMutex);
			int32 next = -1;
			int32 old = -1;
			for (usize i = 0; i < mEntries.Size(); ++i) {
				const Entry &e = mEntries[i];
				if (e.state == NkState::NK_State_Waiting) {
					if (next < 0 || e.wanted > mEntries[static_cast<usize>(next)].wanted) {
						next = static_cast<int32>(i);
					}
				} else if (e.wanted + kStillWanted > mOrder && now - e.checked > kCheckEach &&
						   (old < 0 || e.checked < mEntries[static_cast<usize>(old)].checked)) {
					old = static_cast<int32>(i);
				}
			}
			isCheck = next < 0;
			if (next >= 0) {
				mEntries[static_cast<usize>(next)].state = NkState::NK_State_Working;
			}
			return next >= 0 ? next : old;
		}

		void NkThumbnailStore::Check(int32 rank) {
			NkString path;
			NkVector<NkString> sources;
			{
				const Lock lock(mMutex);
				path = mEntries[static_cast<usize>(rank)].path;
				sources = mEntries[static_cast<usize>(rank)].sources;
			}
			const uint64 stamp = StampOf(path, sources);
			const Lock lock(mMutex);
			Entry &e = mEntries[static_cast<usize>(rank)];
			e.checked = Milliseconds();
			if (e.stamp != stamp && e.state == NkState::NK_State_Done) {
				e.state = NkState::NK_State_Waiting;
			}
		}

		void NkThumbnailStore::Make(int32 rank) {
			NkString path;
			uint64 key = 0u;
			int32 side = 0;
			{
				const Lock lock(mMutex);
				const Entry &e = mEntries[static_cast<usize>(rank)];
				path = e.path;
				key = e.key;
				side = e.side;
			}
			Kept kept;
			const bool isKept = ReadKept(key, path, kept) && kept.stamp == StampOf(path, kept.sources);
			if (!isKept) {
				const NkVector<NkString> none;
				const uint64 before = StampOf(path, none);
				NkThumbnailResult made;
				if (NkFile::GetFileSize(path.CStr()) > kHeaviest) {
					made.reason = NkString("fichier trop lourd");
				} else {
					(void)NkThumbnailMake(path.CStr(), mFolder.CStr(), kKeptSide, &mStop, made);
				}
				if (mStop.Load()) {
					return;
				}
				kept.image = traits::NkMove(made.image);
				kept.sources = made.sources;
				kept.reason = made.reason;
				kept.stamp = StampOf(path, kept.sources);
				if (before == StampOf(path, none)) {
					WriteKept(key, path, kept);
				} else {
					kept.stamp = 0u; // écrit pendant la lecture : la prochaine vérification le refera
				}
				if (!kept.reason.Empty()) {
					// une information : ce n'est pas une panne, et certains éditeurs montrent les avertissements à
					// l'écran
					logger.Infof("[vignettes] pas de vignette pour « %s » : %s\n", path.CStr(), kept.reason.CStr());
				}
			}
			NkThumbnailImage image = kept.image.width > 0 ? Reduced(kept.image, side) : NkThumbnailImage();
			const Lock lock(mMutex);
			Entry &e = mEntries[static_cast<usize>(rank)];
			e.isEmpty = image.width == 0;
			e.image = traits::NkMove(image);
			e.sources = kept.sources;
			e.stamp = kept.stamp;
			e.checked = Milliseconds();
			e.madeSide = side;
			e.hasDelivery = true;
			e.state = NkState::NK_State_Done;
			if (isKept) {
				++mCounts.reread;
			} else if (e.isEmpty) {
				++mCounts.failed;
			} else {
				++mCounts.made;
			}
		}

		NkString NkThumbnailStore::FileOf(uint64 key) const {
			char name[32] = {};
			for (int32 i = 0; i < 16; ++i) {
				name[i] = "0123456789abcdef"[(key >> (60 - i * 4)) & 15u];
			}
			return mCache + "/" + name + ".nkvignette";
		}

		bool NkThumbnailStore::ReadKept(uint64 key, const NkString &path, Kept &out) const {
			const NkString file = mCache.Empty() ? NkString() : FileOf(key);
			if (file.Empty() || !NkFile::Exists(file.CStr()) || NkThumbnailMutation("dossier")) {
				return false;
			}
			const NkVector<uint8> bytes = NkFile::ReadAllBytes(file.CStr());
			Cursor c{bytes};
			if (c.Number() != kMagic || c.Number() != kVersion || !(c.Text() == path)) {
				return false; // un autre format, ou deux chemins de même clé
			}
			out.stamp = c.Number();
			out.stamp |= static_cast<uint64>(c.Number()) << 32u;
			out.reason = c.Text();
			const uint32 sources = c.Number();
			for (uint32 i = 0; i < sources && c.isWhole; ++i) {
				out.sources.PushBack(c.Text());
			}
			const usize size = c.Number();
			if (!c.isWhole || size != bytes.Size() - c.at) {
				return false; // écriture coupée
			}
			if (size == 0u) {
				return true; // un fichier sans image se garde aussi : il ne se relit pas à chaque ouverture
			}
			NkImage img;
			if (!img.LoadFromMemory(bytes.Data() + c.at, size, 4) || !img.IsValid()) {
				return false;
			}
			out.image.width = img.Width();
			out.image.height = img.Height();
			const usize line = static_cast<usize>(img.Width()) * 4u;
			out.image.rgba.Resize(line * static_cast<usize>(img.Height()));
			for (int32 y = 0; y < img.Height(); ++y) {
				const uint8 *row = img.Pixels() + static_cast<usize>(y) * static_cast<usize>(img.Stride());
				memory::NkCopy(out.image.rgba.Data() + static_cast<usize>(y) * line, row, line);
			}
			return true;
		}

		void NkThumbnailStore::WriteKept(uint64 key, const NkString &path, const Kept &kept) const {
			if (mCache.Empty() || !NkDirectory::CreateRecursive(mCache.CStr())) {
				return;
			}
			NkVector<uint8> bytes;
			Put(bytes, kMagic);
			Put(bytes, kVersion);
			Put(bytes, path);
			Put(bytes, static_cast<uint32>(kept.stamp & 0xFFFFFFFFu));
			Put(bytes, static_cast<uint32>(kept.stamp >> 32u));
			Put(bytes, kept.reason);
			Put(bytes, static_cast<uint32>(kept.sources.Size()));
			for (usize i = 0; i < kept.sources.Size(); ++i) {
				Put(bytes, kept.sources[i]);
			}
			uint8 *encoded = nullptr;
			usize size = 0u;
			if (kept.image.width > 0) {
				const NkImage img = NkImage::Wrap(const_cast<uint8 *>(kept.image.rgba.Data()), kept.image.width,
												  kept.image.height, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
				if (!img.EncodeQOI(encoded, size)) {
					return;
				}
			}
			Put(bytes, static_cast<uint32>(size));
			const usize head = bytes.Size();
			bytes.Resize(head + size);
			if (size > 0u) {
				memory::NkCopy(bytes.Data() + head, encoded, size);
				memory::NkFree(encoded);
			}
			(void)NkFile::WriteAllBytes(FileOf(key).CStr(), bytes);
		}

		void NkThumbnailStore::TrimFolder() const {
			if (mCache.Empty() || !NkDirectory::Exists(mCache.CStr())) {
				return;
			}
			NkVector<NkDirectoryEntry> files = NkDirectory::GetEntries(mCache.CStr());
			nk_int64 total = 0;
			for (usize i = 0; i < files.Size(); ++i) {
				total += files[i].Size;
			}
			if (total <= kFolderLimit) {
				return;
			}
			NkSort(files.Data(), files.Data() + files.Size(), [](const NkDirectoryEntry &a, const NkDirectoryEntry &b) {
				return a.ModificationTime < b.ModificationTime; // les plus vieilles d'abord
			});
			for (usize i = 0; i < files.Size() && total > kFolderLimit * 3 / 4; ++i) {
				if (files[i].IsFile && files[i].Name.EndsWith(".nkvignette") && NkFile::Delete(files[i].FullPath)) {
					total -= files[i].Size;
				}
			}
		}

	} // namespace thumbnails
} // namespace nkentseu
