#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoPicker.h — « Choisir une image », par le sélecteur du SYSTÈME, sur toutes les plateformes
//
// Le sélecteur du système ne demande AUCUNE permission : le joueur montre une image, l'application ne voit qu'elle.
//   Android    : ACTION_PICK_IMAGES, repli ACTION_GET_CONTENT (NkNativeActivity.java)
//   HarmonyOS  : photoAccessHelper.PhotoViewPicker (NkHarmonyBridge.ts)
//   Windows, Linux, macOS : NkDialogs, filtré aux images
//
// LE RÉSULTAT PASSE PAR UN FICHIER du dossier privé (<nom>.choix), jamais par un rappel : pendant le choix, Android
// peut tuer l'application pour libérer la mémoire. Le résultat est alors écrit par l'activité neuve et retrouvé par
// Recover() ; un rappel vers un processus mort, lui, serait perdu.
//
// Rien n'attend : Open() rend tout de suite, Update() s'appelle une fois par image du jeu.
// =============================================================================

#include "NKCamera/NkPhotoImport.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	enum class NkPhotoPickState : uint32 {
		NK_PHOTO_PICK_IDLE = 0,
		NK_PHOTO_PICK_WAITING,	 ///< le sélecteur est à l'écran
		NK_PHOTO_PICK_CHOSEN,	 ///< images prêtes : TakeResult()
		NK_PHOTO_PICK_CANCELLED, ///< le joueur a refermé sans choisir : ce n'est PAS une erreur
		NK_PHOTO_PICK_REFUSED,	 ///< voir GetError()
	};

	struct NkPhotoPickRequest {
			/// Nom du choix, aussi nom de fichier : lettres, chiffres, tiret et souligné seulement.
			NkString slot = "photo";
			uint32 maxSide = 1024;
			uint32 maxCount = 1; ///< ordinateur : toujours une à la fois
			NkString title = "Choisir une image";
			/// Les corrections, au choix du créateur : voir NkPhotoImportOptions. Par défaut : droite, réduite, sans
			/// métadonnées, et une photo abîmée est refusée.
			bool applyOrientation = true;
			NkPhotoDamaged damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE;
			bool stripMetadata = true;
			bool keepOriginal = false; ///< garde aussi une copie des octets d'origine (NkPhotoPickResult::originals)
	};

	struct NkPhotoPickResult {
			NkString slot;
			NkVector<NkString> files;	  ///< images neuves du dossier privé, corrigées selon la demande
			NkVector<NkString> originals; ///< copies exactes des fichiers choisis, si la demande les voulait
			bool damaged = false;		  ///< au moins une image est incomplète : rowsRead lignes lues sur rowsTotal
			uint32 rowsRead = 0;
			uint32 rowsTotal = 0;
	};

	/// Ce qui ouvre vraiment le sélecteur. Remplaçable : un banc fournit le sien et n'ouvre aucune fenêtre.
	class NkIPhotoPickProvider {
		public:
			virtual ~NkIPhotoPickProvider() = default;
			virtual bool Launch(const NkPhotoPickRequest &request, const NkString &folder) = 0;
	};

	class NkPhotoPicker {
		public:
			/// `provider` nul : le sélecteur du système. Sinon un fournisseur donné, non possédé.
			explicit NkPhotoPicker(NkIPhotoPickProvider *provider = nullptr);
			~NkPhotoPicker();

			NkPhotoPicker(const NkPhotoPicker &) = delete;
			NkPhotoPicker &operator=(const NkPhotoPicker &) = delete;

			/// Dossier privé où vivent les images. Obligatoire sur ordinateur ; sur téléphone, vide = celui du système.
			void SetFolder(const NkString &folder);

			NkString GetFolder() const;

			bool Open(const NkPhotoPickRequest &request);

			/// Au démarrage du jeu : reprend un choix fait pendant que l'application était morte. Vrai s'il est déjà là.
			/// Sinon Update() le guette : le système rend la réponse APRÈS le démarrage, une fois l'image décodée, et
			/// même plus tard si le sélecteur est encore devant. L'état passe alors de IDLE à CHOSEN (ou REFUSED,
			/// CANCELLED) sans que le jeu ait rouvert le sélecteur ; le bouton du jeu reste utilisable entre-temps.
			bool Recover(const NkString &slot);

			void Update();

			NkPhotoPickState GetState() const {
				return mState;
			}

			NkPhotoError GetError() const {
				return mError;
			}

			/// Après un refus : l'image était-elle abîmée, et combien de lignes se lisaient (« 120 lignes sur 800 ») ?
			/// Permet de prévenir le joueur, ou de lui proposer de la garder quand même.
			const NkPhotoPickResult &GetRefusedInfo() const {
				return mResult;
			}

			/// Rend le résultat UNE fois et repasse à IDLE ; efface aussi les images remplacées du même nom.
			bool TakeResult(NkPhotoPickResult &out);

			/// Revient à IDLE après une annulation ou un refus.
			void Reset();

			/// Vrai si cette plateforme a un sélecteur.
			static bool IsAvailable();

			// ── Le fichier de résultat, partagé avec Java et ArkTS ───────────────
			/// Lignes d'une réponse : etat=choisie|annulee|refusee, raison=<jeton>, image=<chemin> (une par image),
			/// abimee=<lues>/<total>, origine=<chemin>, et brute=<chemin> : un fichier d'origine que le système du
			/// téléphone a seulement recopié ; Update() lui applique alors la demande (RequestPath).
			static NkString ResultPath(const NkString &folder, const NkString &slot);
			/// La demande, écrite à côté par Open() : le pont du téléphone y voit qu'il doit recopier l'original, et elle
			/// survit à la mort de l'application pendant le choix.
			static NkString RequestPath(const NkString &folder, const NkString &slot);
			static bool WriteChosen(const NkString &folder, const NkString &slot, const NkVector<NkString> &files);
			static bool WriteCancelled(const NkString &folder, const NkString &slot);
			static bool WriteRefused(const NkString &folder, const NkString &slot, NkPhotoError error);
			/// Importe une image du dehors et l'écrit neuve dans le dossier, puis pose le résultat.
			static bool ImportInto(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source);

		private:
			bool ReadResult();

			memory::NkUniquePtr<NkIPhotoPickProvider> mOwned;
			NkIPhotoPickProvider *mProvider = nullptr;
			NkString mFolder;
			NkString mSlot;
			NkPhotoPickState mState = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
			NkPhotoError mError = NkPhotoError::NK_PHOTO_ERROR_NONE;
			NkPhotoPickResult mResult;
			float64 mNextPoll = 0.0;
			bool mWatchLate = false; // Recover() n'a rien trouvé : la réponse peut encore arriver
	};

} // namespace nkentseu
