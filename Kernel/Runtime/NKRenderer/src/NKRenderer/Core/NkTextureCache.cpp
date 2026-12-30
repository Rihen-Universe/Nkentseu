// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkTextureCache.cpp — cache d'actifs cuits, nomme par empreinte du CONTENU
// =============================================================================
#include "NkTextureCache.h"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"

#include <cstdlib>

namespace nkentseu {
	namespace renderer {

		namespace {

			nk_uint32 g_hits = 0u;
			nk_uint32 g_manques = 0u;
			nk_uint32 g_refusals = 0u;
			float64 g_readMs = 0.0;
			float64 g_msDecodage = 0.0;
			float64 g_msTeleversement = 0.0;
			nk_uint64 g_bytesRead = 0u;
			NkString g_decision;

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

		bool NkTextureCache::Existe(const NkString &path) noexcept {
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
				const nk_size barre = base.RFind('/');
				if (barre != NkString::npos)
					base = base.SubStr(barre + 1);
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
			NkVector<NkString> fichiers =
				NkDirectory::GetFiles(Root(), "*.nktex", NkSearchOption::NK_SearchOption_Top_Directory_Only);
			nk_uint32 n = 0u;
			for (nk_size i = 0; i < fichiers.Size(); ++i) {
				if (NkFile::Delete(fichiers[i].CStr()))
					++n;
			}
			// On le DIT : un geste qui efface des fichiers sans laisser de trace
			// se confond avec un geste qui n'a rien fait.
			logger.Info("[NkTextureCache] cache vide : {0} actif(s) supprime(s) sur {1} — ils seront recuits au "
						"prochain chargement\n",
						n, (unsigned long long)fichiers.Size());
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
			return g_hits;
		}

		nk_uint32 NkTextureCache::Manques() noexcept {
			return g_manques;
		}

		nk_uint32 NkTextureCache::Refusal() noexcept {
			return g_refusals;
		}

		void NkTextureCache::RemettreCompteursAZero() noexcept {
			g_hits = 0u;
			g_manques = 0u;
			g_refusals = 0u;
			g_readMs = 0.0;
			g_msDecodage = 0.0;
			g_msTeleversement = 0.0;
			g_bytesRead = 0u;
			g_decision = NkString();
		}

		float64 NkTextureCache::MsRead() noexcept {
			return g_readMs;
		}

		float64 NkTextureCache::MsDecodage() noexcept {
			return g_msDecodage;
		}

		float64 NkTextureCache::MsTeleversement() noexcept {
			return g_msTeleversement;
		}

		nk_uint64 NkTextureCache::BytesRead() noexcept {
			return g_bytesRead;
		}

		void NkTextureCache::AddReadMs(float64 ms, nk_uint64 bytes) noexcept {
			g_readMs += ms;
			g_bytesRead += bytes;
		}

		void NkTextureCache::AddDecodeMs(float64 ms) noexcept {
			g_msDecodage += ms;
		}

		void NkTextureCache::AddUploadMs(float64 ms) noexcept {
			g_msTeleversement += ms;
		}

		NkString NkTextureCache::Resume() noexcept {
			const nk_uint32 total = g_hits + g_manques + g_refusals;
			if (total == 0u)
				return NkString("aucune texture chargee par le cache");
			NkString s = NkString::Fmtf("%u texture(s) : %u depuis le cache", total, g_hits);
			if (g_bytesRead > 0u)
				s.Append(NkString::Fmtf(" (%.1f Mo lus)", double(g_bytesRead) / 1048576.0).View());
			s.Append(NkString::Fmtf(", %u cuite(s)", g_manques).View());
			if (g_refusals > 0u)
				s.Append(NkString::Fmtf(", %u non cuisinable(s)", g_refusals).View());
			if (!g_decision.Empty()) {
				s.Append(" — ");
				s.Append(g_decision.View());
			}
			if (!Active())
				s.Append("  [CACHE COUPE : NK_TEX_CACHE=0]");
			return s;
		}

		NkString NkTextureCache::LastDecision() noexcept {
			return g_decision;
		}

		void NkTextureCache::RecordDecision(const NkString &d) noexcept {
			if (!d.Empty())
				g_decision = d;
		}

		void NkTextureCache::CountHit() noexcept {
			++g_hits;
		}

		void NkTextureCache::CompterManque() noexcept {
			++g_manques;
		}

		void NkTextureCache::CountRefusal() noexcept {
			++g_refusals;
		}

	} // namespace renderer
} // namespace nkentseu
