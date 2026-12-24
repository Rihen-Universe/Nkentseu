// =============================================================================
// NKMedia/Video/NkVideoReader.h
// -----------------------------------------------------------------------------
// LECTURE VIDÉO (démux + décodage frame par frame) — le pendant de NkVideoWriter.
// NKMedia savait ENCODER (AVI/MP4/MOV, H264/MJPEG/MPEG1) mais pas LIRE. Ce module
// ouvre un fichier vidéo et en sort les images décodées en RGBA8, une par une :
//   - Conteneur AVI  : chunks 'movi' -> MJPEG (décodé via NKImage) ou RGB brut.
//   - Conteneur MOV/MP4 (ISOBMFF) : piste vidéo -> MJPEG (mjpa/jpeg). H264 = à venir.
// (14/12/2026, unkeny-video) En-tête ancien : le lecteur lit aujourd'hui aussi H.264, HEVC, VP8, VP9, AV1,
// MPEG-2 et Theora (MP4, MOV, WebM, IVF, TS, FLV, Ogg) ; la couleur suit le flux pour H.264 et VP9 (V1).
//   - Séquence d'images : un DOSSIER de PNG/JPEG/BMP joué comme une vidéo.
// H264/AVC (MP4 courant) exige un décodeur complet (gros chantier séparé) : la
// lecture d'une piste avc1 renvoie une erreur claire tant que le décodeur n'existe pas.
// Zero-STL, namespace nkentseu::media. From-scratch.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace media {

		// Une image décodée : pixels RGBA8 (width*height*4, row-major, haut->bas).
		struct NkVideoFrame {
				NkVector<nk_uint8> rgba;
				int32 width = 0;
				int32 height = 0;
				int64 timestampMs = 0;
				int32 index = -1;
		};

		// Métadonnées de la vidéo ouverte.
		struct NkVideoReaderInfo {
				int32 width = 0;
				int32 height = 0;
				int32 frameCount = -1; // -1 = inconnu
				double fps = 0.0;
				NkString codec;		// "mjpeg" | "rawrgb" | "h264" | "image"
				NkString container; // "avi" | "mov" | "mp4" | "sequence"
				// (14/12/2026, unkeny-video, V1) LA COULEUR QUE DIT LE FLUX, et que suit la conversion en RGBA (H.264 :
				// VUI matrix_coefficients et video_full_range_flag ; VP9 : color_space et color_range ; les autres
				// codecs : BT.601 plage limitée, comme avant). Connue dès Open pour H.264 (avcC) et VP9.
				const char *matrice = "bt601"; ///< "bt601" (aussi un flux qui ne dit rien), "bt709", "bt2020", "smpte240"
				bool pleinePlage = false;		///< vrai : Y de 0 à 255 (JPEG, navigateur) ; faux : de 16 à 235 (télévision)
		};

		class NkVideoReader {
			public:
				NkVideoReader();
				~NkVideoReader();

				NkVideoReader(const NkVideoReader &) = delete;
				NkVideoReader &operator=(const NkVideoReader &) = delete;

				// Ouvre un fichier (.avi/.mov/.mp4) OU un dossier de séquence d'images.
				// Renvoie false si le format n'est pas (encore) lisible (ex. H264).
				bool Open(const char *path);

				bool IsOpen() const;
				const NkVideoReaderInfo &Info() const;

				// Lit la PROCHAINE image (séquentiel). false quand la vidéo est finie.
				bool ReadFrame(NkVideoFrame &out);

				// Positionne la lecture sur l'image `index` (conteneurs à index : AVI/MOV/séquence).
				bool SeekFrame(int32 index);

				int32 CurrentIndex() const;
				void Close();

				// Auto-test headless : écrit un petit AVI MJPEG (via NkVideoWriter) puis le relit
				// et vérifie dimensions + nombre d'images + plausibilité des pixels.
				static bool SelfTest();

				// (10/12/2026, unkeny-film-2) Aller-retour H.264 : NkH264Encoder écrit des mp4 à PLUSIEURS
				// tranches (aplat rouge plein cadre, carré rouge sur fond sombre, carré qui bouge ; gop 1 puis
				// 30), NkVideoReader les relit, chaque critère est vérifié. `dossier` : où écrire les mp4
				// (gardés pour un témoin externe ; nullptr = dossier courant). `rapport` reçoit une ligne par
				// critère. Renvoie le nombre de critères en échec (0 = vert).
				static int32 SelfTestH264(const char *dossier, NkString &rapport);

				// (14/12/2026, unkeny-video, V1) BANC DES COULEURS : relit les deux mires versionnées de `dossier`
				// (couleurs_bt709_vp9.webm, BT.709 pleine plage ; couleurs_bt709_h264.mp4, BT.709 plage limitée ; leur
				// origine est écrite dans NkVideoReader.cpp) : matrice et plage lues, images lues, centres des 8 cases
				// à 8 niveaux près. `rapport` reçoit une ligne par critère. Rend le nombre d'échecs (0 = vert).
				static int32 SelfTestCouleurs(const char *dossier, NkString &rapport);

				// (14/12/2026, unkeny-video, V1) Contre-épreuves du banc des couleurs : 0 aucune ; 1 « video-bt601 »
				// (la matrice du flux est ignorée : BT.601) ; 2 « video-plage-ignoree » (la plage du flux est
				// ignorée : limitée). Posée par le banc seulement.
				static int32 sMutationCouleurs;

			private:
				struct Impl;
				Impl *mImpl = nullptr;
		};

	} // namespace media
} // namespace nkentseu
