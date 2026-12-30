/**
 * @file NkGuiImages.cpp
 * @brief Le cache d'images du monteur : un nom, un numero de texture, une seule
 *        fois -- et le compte de tout ce qui n'arrive pas.
 * @details ⚠️ AUCUN DECODAGE ICI, ET C'EST LE GRAPHE DE DEPENDANCES QUI LE VEUT : `NkImage.h`
 *          tire `NKStream/NkIResource.h`, hors des chemins d'inclusion de NKGui. Le
 *          chargeur vit dans `Integrations/NKGui/`. Voir l'en-tete de `NkGuiImages.h`.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/Doc/NkGuiImages.h"

namespace nkentseu {
	namespace nkgui {

		namespace {

			struct NkEntry {
					NkString name;
					uint32 texId = 0;
					NkVec2 size{0.f, 0.f};
					/// ⚠️ UN ECHEC SE MEMORISE AUSSI, et c'est le point le plus utile de
					///    cette structure. Sans ce drapeau, une image absente serait
					///    RELUE A CHAQUE IMAGE DE RENDU : soixante ouvertures d'un
					///    fichier qui n'existe pas par seconde, sur un chemin d'erreur
					///    que personne ne regarde. Un cache doit se souvenir de ce qui
					///    ne marche pas autant que de ce qui marche.
					bool failed = false;
			};

			struct NkRegistry {
					NkVector<NkEntry> entries;
					uint32 nextId = kNkGuiImageTexId0;
					NkGuiImageLoader fn = nullptr;
					void *user = nullptr;
					NkGuiImagesReport report;
			};

			NkRegistry &R() noexcept {
				static NkRegistry r;
				return r;
			}

			NkEntry *Find(NkRegistry &r, const char *name) noexcept {
				for (uint32 i = 0; i < (uint32)r.entries.Size(); ++i) {
					if (r.entries[i].name.Compare(name) == 0) {
						return &r.entries[i];
					}
				}

				return nullptr;
			}

		} // namespace

		void NkGuiSetImageLoader(NkGuiImageLoader fn, void *user) noexcept {
			NkRegistry &r = R();
			// ⚠️ CHANGER DE CHARGEUR VIDE LE CACHE. Un nouveau chargeur veut dire, en
			//    pratique, un nouveau dorsal : les numeros deja distribues ne
			//    designent plus rien chez lui. Les garder ferait dire au cache « deja
			//    chargee » pour des textures que personne ne connait, et les images
			//    disparaitraient sans une seule erreur -- la perte silencieuse ne se
			//    plaint pas.
			if (r.fn != fn || r.user != user) {
				r.entries.Clear();
				r.nextId = kNkGuiImageTexId0;
			}

			r.fn = fn;
			r.user = user;
		}

		bool NkGuiImageLoaderSet() noexcept {
			return R().fn != nullptr;
		}

		bool NkGuiResolveImage(const char *name, uint32 &texIdOut, NkVec2 &sizeOut) noexcept {
			NkRegistry &r = R();
			++r.report.requested;

			if (!name || !*name) {
				++r.report.missing;
				return false;
			}

			if (NkEntry *e = Find(r, name)) {
				if (e->failed) {
					++r.report.missing;
					return false;
				}

				texIdOut = e->texId;
				sizeOut = e->size;
				++r.report.served;
				++r.report.fromCache;
				return true;
			}

			// ⚠️ SANS CHARGEUR, ON NE MEMORISE RIEN. C'est le seul echec qui n'est PAS
			//    celui de l'image : l'hote n'a pas encore installe sa fonction (il
			//    l'installe apres la creation du dorsal). Marquer l'entree « echouee »
			//    condamnerait definitivement une image parfaitement valide, pour une
			//    question d'ordre de demarrage -- et le defaut ne se verrait qu'au
			//    premier ecran, des mois plus tard.
			if (!r.fn) {
				++r.report.noLoader;
				return false;
			}

			const uint32 id = r.nextId;
			NkVec2 size{0.f, 0.f};

			if (!r.fn(name, id, size, r.user) || size.x <= 0.f || size.y <= 0.f) {
				NkEntry e;
				e.name = NkString(name);
				e.failed = true;
				r.entries.PushBack(e);
				++r.report.missing;
				// LE NOM, pas seulement le compte : « il manque une image » sans dire
				// LAQUELLE renvoie chercher dans trente documents.
				if (r.report.firstMissing.Empty()) {
					r.report.firstMissing = NkString(name);
				}

				// ⚠️ LE NUMERO N'EST PAS CONSOMME. Le reprendre au prochain appel evite
				//    qu'une suite d'images manquantes ne creuse un trou dans la
				//    numerotation -- et un trou finirait par faire croire a une
				//    collision qui n'existe pas.
				return false;
			}

			++r.nextId;

			NkEntry e;
			e.name = NkString(name);
			e.texId = id;
			e.size = size;
			r.entries.PushBack(e);
			texIdOut = id;
			sizeOut = size;
			++r.report.served;
			return true;
		}

		const NkGuiImagesReport &NkGuiImagesSnapshot() noexcept {
			return R().report;
		}

		void NkGuiImagesResetToZero() noexcept {
			R().report = NkGuiImagesReport();
		}

		void NkGuiImagesForget() noexcept {
			NkRegistry &r = R();
			r.entries.Clear();
			r.nextId = kNkGuiImageTexId0;
			r.report = NkGuiImagesReport();
		}

	} // namespace nkgui
} // namespace nkentseu
