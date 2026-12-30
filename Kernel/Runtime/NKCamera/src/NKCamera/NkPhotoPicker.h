/**
 * @file NkPhotoPicker.h
 * @brief NkPhotoPicker : ouvrir le sélecteur d'images du système, retrouver le choix même si l'application a été
 *        tuée entre-temps, et rendre des images neuves importées par NkPhotoImport.
 * @details « Choisir une image » par le sélecteur du SYSTÈME, sur toutes les plateformes.
 * @defgroup PhotoPicker Sélecteur d'images
 * @ingroup NKCamera
 *
 *          Le sélecteur du système ne demande AUCUNE permission : le joueur montre une image, l'application ne voit qu'elle.
 *            Android    : ACTION_PICK_IMAGES, repli ACTION_GET_CONTENT (NkNativeActivity.java)
 *            HarmonyOS  : photoAccessHelper.PhotoViewPicker (NkHarmonyBridge.ts)
 *            Windows, Linux, macOS : NkDialogs, filtré aux images
 *
 *          LE RÉSULTAT PASSE PAR UN FICHIER du dossier privé (<nom>.choix), jamais par un rappel : pendant le choix, Android
 *          peut tuer l'application pour libérer la mémoire. Le résultat est alors écrit par l'activité neuve et retrouvé par
 *          Recover() ; un rappel vers un processus mort, lui, serait perdu.
 *
 *          Rien n'attend : Open() rend tout de suite, Update() s'appelle une fois par image du jeu.
 * @note Le détail (fichiers .choix et .demande, reprise après la mort de l'application) :
 *       Docs/reference/fr/NKCamera/NkPhotoImportResult.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCAMERA_NKPHOTOPICKER_H__
#define __NKENTSEU_NKCAMERA_NKPHOTOPICKER_H__

#include "NKCamera/NkPhotoImport.h"
#include "NKMemory/NkUniquePtr.h"

namespace nkentseu {

	/**
	 * @enum NkPhotoPickState
	 * @brief L'état d'un choix d'images, avancé par NkPhotoPicker::Update.
	 * @ingroup PhotoPicker
	 */
	enum class NkPhotoPickState : uint32 {
		NK_PhotoPickState_Idle = 0,	 ///< rien en cours
		NK_PhotoPickState_Waiting,	 ///< le sélecteur est à l'écran
		NK_PhotoPickState_Chosen,	 ///< images prêtes : TakeResult()
		NK_PhotoPickState_Cancelled, ///< le joueur a refermé sans choisir : ce n'est PAS une erreur
		NK_PhotoPickState_Refused,	 ///< voir GetError()
	};

	/**
	 * @struct NkPhotoPickRequest
	 * @brief La demande d'un choix : son nom, la taille gardée, le nombre d'images, le titre et les corrections à
	 * appliquer.
	 * @ingroup PhotoPicker
	 */
	struct NkPhotoPickRequest {
			/** @brief Nom du choix, aussi nom de fichier : lettres, chiffres, tiret et souligné seulement. */
			NkString slot = "photo";
			uint32 maxSide = 1024;				  ///< grand côté des images gardées (NkPhotoImportOptions::maxSide)
			uint32 maxCount = 1;				  ///< ordinateur : toujours une à la fois
			NkString title = "Choisir une image"; ///< titre du sélecteur, là où la plateforme l'affiche
			/**
			 * @brief Les corrections, au choix du créateur : voir NkPhotoImportOptions. Par défaut : droite, réduite, sans
			 * métadonnées, et une photo abîmée est refusée.
			 */
			bool applyOrientation = true;
			NkPhotoDamaged damaged = NkPhotoDamaged::NK_PhotoDamaged_Refuse; ///< que faire d'une photo abîmée
			bool stripMetadata = true; ///< vrai : aucune donnée EXIF dans les images écrites
			bool keepOriginal = false; ///< garde aussi une copie des octets d'origine (NkPhotoPickResult::originals)
	};

	/**
	 * @struct NkPhotoPickResult
	 * @brief Le résultat d'un choix : les images neuves, les copies d'origine si demandées, et l'état d'une image
	 * abîmée.
	 * @ingroup PhotoPicker
	 */
	struct NkPhotoPickResult {
			NkString slot;				  ///< le nom du choix
			NkVector<NkString> files;	  ///< images neuves du dossier privé, corrigées selon la demande
			NkVector<NkString> originals; ///< copies exactes des fichiers choisis, si la demande les voulait
			bool damaged = false;		  ///< au moins une image est incomplète : rowsRead lignes lues sur rowsTotal
			uint32 rowsRead = 0;		  ///< lignes lues de l'image abîmée
			uint32 rowsTotal = 0;		  ///< lignes annoncées de l'image abîmée
	};

	/**
	 * @class NkIPhotoPickProvider
	 * @brief Ce qui ouvre vraiment le sélecteur. Remplaçable : un banc fournit le sien et n'ouvre aucune fenêtre.
	 * @ingroup PhotoPicker
	 */
	class NkIPhotoPickProvider {
		public:
			/// @brief Destructeur virtuel : un fournisseur se détruit par son interface.
			virtual ~NkIPhotoPickProvider() = default;
			/**
			 * @fn Launch
			 * @brief Ouvre le sélecteur ; la réponse sera écrite dans le dossier (NkPhotoPicker::ResultPath), jamais
			 * rendue ici.
			 * @param request la demande
			 * @param folder le dossier privé où écrire la réponse
			 * @return vrai si le sélecteur est ouvert
			 */
			virtual bool Launch(const NkPhotoPickRequest &request, const NkString &folder) = 0;
	};

	/**
	 * @class NkPhotoPicker
	 * @brief Le choix d'images par le sélecteur du système : Open, puis Update à chaque image du jeu, puis TakeResult.
	 * @ingroup PhotoPicker
	 */
	class NkPhotoPicker {
		public:
			/**
			 * @brief Prépare le sélecteur, sans rien ouvrir.
			 * @param provider nul : le sélecteur du système (créé par Open) ; sinon un fournisseur donné, non possédé
			 */
			explicit NkPhotoPicker(NkIPhotoPickProvider *provider = nullptr);
			/**
			 * @brief Libère le fournisseur créé par Open ; un fournisseur donné n'est pas touché.
			 */
			~NkPhotoPicker();

			/// @brief Copie interdite : le sélecteur libère à sa destruction le fournisseur créé par Open.
			NkPhotoPicker(const NkPhotoPicker &) = delete;
			/// @brief Affectation par copie interdite, pour la même raison.
			NkPhotoPicker &operator=(const NkPhotoPicker &) = delete;

			/**
			 * @fn SetFolder
			 * @brief Dossier privé où vivent les images. Obligatoire sur ordinateur ; sur téléphone, vide = celui du
			 * système.
			 * @param folder le dossier ; vide pour celui du système (téléphone)
			 */
			void SetFolder(const NkString &folder);

			/**
			 * @fn GetFolder
			 * @brief Le dossier où vivent les images.
			 * @return le dossier posé par SetFolder ; sinon <dossier privé>/nk_photo sur Android et HarmonyOS ; sinon
			 * une chaîne vide
			 */
			NkString GetFolder() const;

			/**
			 * @fn Open
			 * @brief Ouvre le sélecteur, après avoir effacé l'ancienne réponse de ce nom et écrit la demande à côté.
			 * @param request la demande
			 * @return vrai si le sélecteur est ouvert ; faux et GetError() : NK_PhotoError_Busy (choix en cours),
			 * NK_PhotoError_Write_Failed (nom invalide, dossier absent ou illisible) ou NK_PhotoError_No_Picker
			 */
			bool Open(const NkPhotoPickRequest &request);

			/**
			 * @fn Recover
			 * @brief Au démarrage du jeu : reprend un choix fait pendant que l'application était morte. Vrai s'il est
			 * déjà là. Sinon Update() le guette : le système rend la réponse APRÈS le démarrage, une fois l'image
			 * décodée, et même plus tard si le sélecteur est encore devant. L'état passe alors de IDLE à CHOSEN (ou
			 * REFUSED, CANCELLED) sans que le jeu ait rouvert le sélecteur ; le bouton du jeu reste utilisable
			 * entre-temps.
			 * @param slot le nom du choix (NkPhotoPickRequest::slot)
			 * @return vrai si une réponse est déjà là ; faux si l'état n'est pas IDLE, sans dossier, pour un nom
			 * invalide, ou si la réponse n'est pas encore écrite
			 */
			bool Recover(const NkString &slot);

			/**
			 * @fn Update
			 * @brief Guette la réponse pendant un choix (dix fois par seconde), ou après un Recover sans réponse (deux
			 * fois par seconde).
			 */
			void Update();

			/**
			 * @fn GetState
			 * @brief L'état du choix.
			 * @return l'état
			 */
			NkPhotoPickState GetState() const {
				return mState;
			}

			/**
			 * @fn GetError
			 * @brief La cause du refus.
			 * @return le code ; NK_PhotoError_None sans refus
			 */
			NkPhotoError GetError() const {
				return mError;
			}

			/**
			 * @fn GetRefusedInfo
			 * @brief Après un refus : l'image était-elle abîmée, et combien de lignes se lisaient (« 120 lignes sur 800
			 * ») ? Permet de prévenir le joueur, ou de lui proposer de la garder quand même.
			 * @return le résultat du choix refusé (damaged, rowsRead, rowsTotal)
			 */
			const NkPhotoPickResult &GetRefusedInfo() const {
				return mResult;
			}

			/**
			 * @fn TakeResult
			 * @brief Rend le résultat UNE fois et repasse à IDLE ; efface aussi les images remplacées du même nom.
			 * @param out reçoit le résultat
			 * @return vrai si un choix était prêt (état NK_PhotoPickState_Chosen)
			 */
			bool TakeResult(NkPhotoPickResult &out);

			/**
			 * @fn Reset
			 * @brief Revient à IDLE après un choix, une annulation ou un refus ; sans effet pendant que le sélecteur
			 * est ouvert.
			 */
			void Reset();

			/**
			 * @fn IsAvailable
			 * @brief Vrai si cette plateforme a un sélecteur.
			 * @return vrai sur Windows, Linux et macOS ; sur Android et HarmonyOS, si l'application porte le pont ;
			 * faux sur iOS et le Web
			 */
			static bool IsAvailable();

			// ── Le fichier de résultat, partagé avec Java et ArkTS ───────────────
			/**
			 * @fn ResultPath
			 * @brief Lignes d'une réponse : etat=choisie|annulee|refusee, raison=<jeton>, image=<chemin> (une par
			 * image), abimee=<lues>/<total>, origine=<chemin>, et brute=<chemin> : un fichier d'origine que le système
			 * du téléphone a seulement recopié ; Update() lui applique alors la demande (RequestPath).
			 * @param folder le dossier
			 * @param slot le nom du choix
			 * @return « <folder>/<slot>.choix »
			 */
			static NkString ResultPath(const NkString &folder, const NkString &slot);
			/**
			 * @fn RequestPath
			 * @brief La demande, écrite à côté par Open() : le pont du téléphone y voit qu'il doit recopier l'original,
			 * et elle survit à la mort de l'application pendant le choix.
			 * @param folder le dossier
			 * @param slot le nom du choix
			 * @return « <folder>/<slot>.demande »
			 */
			static NkString RequestPath(const NkString &folder, const NkString &slot);
			/**
			 * @fn WriteChosen
			 * @brief Écrit une réponse « choisie » avec ses images.
			 * @param folder le dossier
			 * @param slot le nom du choix
			 * @param files les chemins des images
			 * @return vrai si la réponse est écrite
			 */
			static bool WriteChosen(const NkString &folder, const NkString &slot, const NkVector<NkString> &files);
			/**
			 * @fn WriteCancelled
			 * @brief Écrit une réponse « annulée ».
			 * @param folder le dossier
			 * @param slot le nom du choix
			 * @return vrai si la réponse est écrite
			 */
			static bool WriteCancelled(const NkString &folder, const NkString &slot);
			/**
			 * @fn WriteRefused
			 * @brief Écrit une réponse « refusée » avec son jeton.
			 * @param folder le dossier
			 * @param slot le nom du choix
			 * @param error la cause du refus
			 * @return vrai si la réponse est écrite
			 */
			static bool WriteRefused(const NkString &folder, const NkString &slot, NkPhotoError error);
			/**
			 * @fn ImportInto
			 * @brief Importe une image du dehors et l'écrit neuve dans le dossier, puis pose le résultat.
			 * @param folder le dossier
			 * @param request la demande, qui donne le nom et les corrections
			 * @param source le chemin de l'image choisie
			 * @return vrai si la réponse (choisie ou refusée) est écrite
			 */
			static bool ImportInto(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source);

		private:
			bool ReadResult();

			memory::NkUniquePtr<NkIPhotoPickProvider> mOwned;
			NkIPhotoPickProvider *mProvider = nullptr;
			NkString mFolder;
			NkString mSlot;
			NkPhotoPickState mState = NkPhotoPickState::NK_PhotoPickState_Idle;
			NkPhotoError mError = NkPhotoError::NK_PhotoError_None;
			NkPhotoPickResult mResult;
			float64 mNextPoll = 0.0;
			bool mWatchLate = false; // Recover() n'a rien trouvé : la réponse peut encore arriver
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERA_NKPHOTOPICKER_H__
