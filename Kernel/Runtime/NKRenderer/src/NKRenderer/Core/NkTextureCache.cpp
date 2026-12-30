/**
 * @file NkTextureCache.cpp
 * @brief cache d'actifs cuits, nomme par empreinte du CONTENU
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkTextureCache.h"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"

#include <cstdlib>

namespace nkentseu {
	namespace renderer {

		namespace {

			nk_uint32 gHits = 0u;
			nk_uint32 gMisses = 0u;
			nk_uint32 gRefusals = 0u;
			float64 gReadMs = 0.0;
			float64 gDecodeMs = 0.0;
			float64 gUploadMs = 0.0;
			nk_uint64 gBytesRead = 0u;
			NkString gDecision;

			constexpr nk_uint64 kFnvBase = 14695981039346656037ULL;
			constexpr nk_uint64 kFnvPrime = 1099511628211ULL;

			inline nk_uint64 Blend(nk_uint64 h, const void *data, nk_size n) noexcept {
				const nk_uint8 *p = static_cast<const nk_uint8 *>(data);
				for (nk_size i = 0; i < n; ++i)
					h = (h ^ p[i]) * kFnvPrime;
				return h;
			}

		} // namespace

		bool NkTextureCache::Active() noexcept {
			// Lu UNE fois : un interrupteur qui change en cours d'execution
			// rendrait la mesure incomparable d'un chargement a l'autre.
			static const bool s_active = [] {
				const char *v = std::getenv("NK_TEX_CACHE");
				return !(v && v[0] == '0' && v[1] == '\0');
			}();
			return s_active;
		}

		// Un renvoi, et c'est le point : le four (`Tools/NkTexBake`) et le moteur
		// doivent calculer la MEME empreinte, sinon la pre-cuisson ne sert jamais
		// et rien ne le signale. La definition unique vit dans `NkTextureOven.h`.
		nk_uint64 NkTextureCache::Fingerprint(const char *sourcePath, const NkTexOvenSettings &settings) noexcept {
			return NkTexCacheNaming::Fingerprint(sourcePath, settings);
		}

		NkString NkTextureCache::Path(nk_uint64 fingerprint) noexcept {
			return NkTexCacheNaming::Path(fingerprint);
		}

		bool NkTextureCache::Exists(const NkString &path) noexcept {
			return NkFile::Exists(path.CStr());
		}

		bool NkTextureCache::Write(const NkString &path, const nk_uint8 *payload, nk_size size,
								   const NkString &sourcePath) noexcept {
			if (!payload || size == 0u)
				return false;

			if (!NkDirectory::Exists(Root()) && !NkDirectory::CreateRecursive(Root())) {
				logger.Warn("[NkTextureCache] impossible de creer {0} : les actifs seront recuits a chaque "
							"lancement\n",
							Root());
				return false;
			}

			NkString err;
			// Le chemin logique porte l'empreinte : deux sources differentes ne
			// peuvent pas partager d'identifiant d'actif.
			NkString logique = NkString("/Cache/");
			{
				NkString base(path);
				const nk_size bar = base.RFind('/');
				if (bar != NkString::npos)
					base = base.SubStr(bar + 1);
				logique.Append(base.View());
			}
			if (!NkWriteTextureAsset(payload, size, path.CStr(), logique.View(), sourcePath.View(), nullptr, &err)) {
				logger.Warn("[NkTextureCache] ecriture refusee ({0}) : {1}\n", err.CStr(), path.CStr());
				return false;
			}
			return true;
		}

		nk_uint32 NkTextureCache::Clear() noexcept {
			if (!NkDirectory::Exists(Root()))
				return 0u;
			NkVector<NkString> files =
				NkDirectory::GetFiles(Root(), "*.nktex", NkSearchOption::NK_SearchOption_Top_Directory_Only);
			nk_uint32 n = 0u;
			for (nk_size i = 0; i < files.Size(); ++i) {
				if (NkFile::Delete(files[i].CStr()))
					++n;
			}
			// On le DIT : un geste qui efface des fichiers sans laisser de trace
			// se confond avec un geste qui n'a rien fait.
			logger.Info("[NkTextureCache] cache vide : {0} actif(s) supprime(s) sur {1} — ils seront recuits au "
						"prochain chargement\n",
						n, (unsigned long long)files.Size());
			return n;
		}

		bool NkTextureCache::Invalider(const char *sourcePath, const NkTexOvenSettings &settings) noexcept {
			const nk_uint64 fingerprint = Fingerprint(sourcePath, settings);
			if (fingerprint == 0u)
				return false;
			const NkString path = Path(fingerprint);
			if (!NkFile::Exists(path.CStr()))
				return false;
			return NkFile::Delete(path.CStr());
		}

		nk_uint32 NkTextureCache::Hits() noexcept {
			return gHits;
		}

		nk_uint32 NkTextureCache::Manques() noexcept {
			return gMisses;
		}

		nk_uint32 NkTextureCache::Refusal() noexcept {
			return gRefusals;
		}

		void NkTextureCache::ResetCounters() noexcept {
			gHits = 0u;
			gMisses = 0u;
			gRefusals = 0u;
			gReadMs = 0.0;
			gDecodeMs = 0.0;
			gUploadMs = 0.0;
			gBytesRead = 0u;
			gDecision = NkString();
		}

		float64 NkTextureCache::MsRead() noexcept {
			return gReadMs;
		}

		float64 NkTextureCache::MsDecodage() noexcept {
			return gDecodeMs;
		}

		float64 NkTextureCache::MsTeleversement() noexcept {
			return gUploadMs;
		}

		nk_uint64 NkTextureCache::BytesRead() noexcept {
			return gBytesRead;
		}

		void NkTextureCache::AddReadMs(float64 ms, nk_uint64 bytes) noexcept {
			gReadMs += ms;
			gBytesRead += bytes;
		}

		void NkTextureCache::AddDecodeMs(float64 ms) noexcept {
			gDecodeMs += ms;
		}

		void NkTextureCache::AddUploadMs(float64 ms) noexcept {
			gUploadMs += ms;
		}

		NkString NkTextureCache::Resume() noexcept {
			const nk_uint32 total = gHits + gMisses + gRefusals;
			if (total == 0u)
				return NkString("aucune texture chargee par le cache");
			NkString s = NkString::Fmtf("%u texture(s) : %u depuis le cache", total, gHits);
			if (gBytesRead > 0u)
				s.Append(NkString::Fmtf(" (%.1f Mo lus)", double(gBytesRead) / 1048576.0).View());
			s.Append(NkString::Fmtf(", %u cuite(s)", gMisses).View());
			if (gRefusals > 0u)
				s.Append(NkString::Fmtf(", %u non cuisinable(s)", gRefusals).View());
			if (!gDecision.Empty()) {
				s.Append(" — ");
				s.Append(gDecision.View());
			}
			if (!Active())
				s.Append("  [CACHE COUPE : NK_TEX_CACHE=0]");
			return s;
		}

		NkString NkTextureCache::LastDecision() noexcept {
			return gDecision;
		}

		void NkTextureCache::RecordDecision(const NkString &d) noexcept {
			if (!d.Empty())
				gDecision = d;
		}

		void NkTextureCache::CountHit() noexcept {
			++gHits;
		}

		void NkTextureCache::CountMissing() noexcept {
			++gMisses;
		}

		void NkTextureCache::CountRefusal() noexcept {
			++gRefusals;
		}

	} // namespace renderer
} // namespace nkentseu
