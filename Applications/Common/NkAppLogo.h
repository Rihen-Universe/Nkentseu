/**
 * @file NkAppLogo.h
 * @brief Le logo d'une application, lu dans ses fichiers livrés (01/01/2027).
 * @details Chaque application pose son logo PAR FICHIERS dans son dossier Resources/logo : le médaillon
 *          `<nom>_icon_<côté>.png`, dessiné à part pour les petites tailles (16, 20, 24, 32). On ne
 *          redimensionne donc jamais : on prend la plus grande image livrée qui tient, et on la centre dans un
 *          carré transparent si la place est plus large. Changer de logo, c'est remplacer les fichiers sous les
 *          mêmes noms ; aucune couleur du logo n'est dans le code.
 *
 *          Contre-épreuve des bancs : NK_LOGO_MUTATION=ancien fait échouer le chargement, l'application peint
 *          alors ce qu'elle peignait avant.
 *
 *          En-tête seul : les applications ne changent pas le kit pour le partager.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_APPLICATIONS_COMMON_NKAPPLOGO_H__
#define __NKENTSEU_APPLICATIONS_COMMON_NKAPPLOGO_H__

#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKImage/NKImage.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace apps {

		/// @brief Le plus grand côté livré qui tient dans `maxSide` pixels.
		/// @param maxSide La place disponible, en pixels.
		/// @return Un côté livré ; 16 au moins.
		inline int32 NkAppLogoDeliveredSide(int32 maxSide) noexcept {
			static const int32 kSides[] = {1024, 512, 256, 128, 96, 64, 48, 40, 32, 24, 20, 16};
			for (int32 side : kSides) {
				if (side <= maxSide) {
					return side;
				}
			}
			return 16;
		}

		/// @brief Cherche un fichier du dépôt : depuis le dossier courant, puis en remontant depuis l'exécutable.
		/// @param relative Le chemin relatif à la racine du dépôt.
		/// @return Le chemin trouvé, vide si le fichier est absent.
		inline NkString NkAppLogoFind(const NkString &relative) {
			if (NkFile::Exists(relative.CStr())) {
				return relative;
			}
			NkPath folder = NkPath::GetExecutableDirectory();
			for (int32 depth = 0; depth < 8; ++depth) {
				const NkString base = folder.ToString();
				if (base.Empty()) {
					break;
				}
				NkString candidate = base;
				candidate.Append("/");
				candidate.Append(relative);
				if (NkFile::Exists(candidate.CStr())) {
					return candidate;
				}
				const NkPath parent = folder.GetParent();
				if (parent.ToString().Empty() || parent.ToString() == base) {
					break;
				}
				folder = parent;
			}
			return NkString();
		}

		/// @brief Les pixels du logo pour une place donnée, sans redimensionnement.
		/// @param folder Le dossier du logo, relatif à la racine du dépôt, terminé par une barre oblique.
		/// @param stem Le nom de l'outil dans les fichiers (`nkplan` pour `nkplan_icon_24.png`).
		/// @param maxSide Le côté le plus grand voulu pour la marque.
		/// @param canvasSide Le côté du carré rendu ; 0 : le côté de l'image choisie.
		/// @param output Reçoit l'image RGBA 8 bits.
		/// @return Faux si l'image manque, ne se lit pas, ou sous la contre-épreuve.
		inline bool NkAppLogoLoad(const char *folder, const char *stem, int32 maxSide, int32 canvasSide,
								  NkImage &output) {
			const char *mutation = env::GetEnvVar("NK_LOGO_MUTATION");
			if (mutation != nullptr && NkString(mutation) == NkString("ancien")) {
				logger.Info("[logo] {0} : contre-epreuve, l'ancien dessin est garde\n", stem);
				return false;
			}
			const int32 side = NkAppLogoDeliveredSide(maxSide);
			const NkString relative = NkString::Format("%s%s_icon_%d.png", folder, stem, static_cast<int>(side));
			const NkString path = NkAppLogoFind(relative);
			NkImage delivered;
			if (path.Empty() || !delivered.Load(path.CStr(), 4) || !delivered.IsValid() || delivered.Channels() != 4) {
				logger.Warn("[logo] image absente ou illisible : {0}\n", relative.CStr());
				return false;
			}
			const int32 canvas = canvasSide > side ? canvasSide : side;
			output = NkImage::Create(static_cast<uint32>(canvas), static_cast<uint32>(canvas), 4, 0u);
			if (!output.IsValid()) {
				return false;
			}
			output.Blit(delivered, (canvas - side) / 2, (canvas - side) / 2);
			logger.Info("[logo] {0} charge {1} cote={2} place={3}\n", stem, path.CStr(), side, canvas);
			return true;
		}

		/// @brief Envoie le logo au dorsal d'une coquille NKEditorKit, une fois par taille.
		/// @details La coquille ne sait pas libérer une texture : on garde chaque côté déjà envoyé, ce qui borne
		///          le nombre d'envois aux échelles d'écran rencontrées.
		struct NkAppLogoCache {
				static constexpr int32 kCapacity = 6;

				uint32 textures[kCapacity] = {};
				int32 sides[kCapacity] = {};
				int32 count = 0;

				/// @brief La texture du logo dans un carré de `canvasSide` pixels.
				/// @param shell La coquille (NkEditorShell), pour son UploadRGBA.
				/// @param folder Le dossier du logo.
				/// @param stem Le nom de l'outil dans les fichiers.
				/// @param maxSide Le côté le plus grand voulu pour la marque.
				/// @param canvasSide Le côté du carré ; 0 : le côté de l'image choisie.
				/// @param usedSide Reçoit le côté réellement téléversé.
				/// @return L'identifiant de texture, 0 si rien n'a pu être chargé.
				template <typename ShellType>
				uint32 Texture(ShellType &shell, const char *folder, const char *stem, int32 maxSide, int32 canvasSide,
							   int32 &usedSide) {
					const int32 wanted = canvasSide > 0 ? canvasSide : NkAppLogoDeliveredSide(maxSide);
					usedSide = wanted;
					for (int32 i = 0; i < count; ++i) {
						if (sides[i] == wanted) {
							return textures[i];
						}
					}
					if (count >= kCapacity) {
						return textures[count - 1];
					}
					NkImage image;
					uint32 texture = 0u;
					if (NkAppLogoLoad(folder, stem, maxSide, canvasSide, image)) {
						// NKImage aligne ses lignes sur 4 octets : en RGBA elles sont donc serrées.
						texture = shell.UploadRGBA(image.Pixels(), image.Width(), image.Height());
					}
					// Un échec se garde aussi : on ne relit pas le fichier à chaque image.
					sides[count] = wanted;
					textures[count] = texture;
					++count;
					return texture;
				}
		};

	} // namespace apps
} // namespace nkentseu

#endif // __NKENTSEU_APPLICATIONS_COMMON_NKAPPLOGO_H__
