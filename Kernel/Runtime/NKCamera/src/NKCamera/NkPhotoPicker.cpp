// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPhotoPicker.cpp : « Choisir une image » par le sélecteur du système ; la réponse passe par un fichier.

#include "NKCamera/NkPhotoPicker.h"

#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkPlatformDetect.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

#if defined(NKENTSEU_PLATFORM_ANDROID)
#include <android_native_app_glue.h>
#include <jni.h>
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
#include "NKCamera/Backend/NkHarmonyPhotoBridge.h"
#else
#include "NKWindow/Core/NkDialogs.h"
#endif

namespace nkentseu {

#if defined(NKENTSEU_PLATFORM_ANDROID)
	extern android_app *nk_android_global_app;
#endif

	namespace {

		const char *const kEntete = "NKPHOTO 1";

		// Le séparateur « @ » est interdit dans un nom de choix : « photo » ne peut donc pas effacer les images de
		// « photo_2 ».
		bool NomValide(const NkString &slot) noexcept {
			if (slot.Empty() || slot.Size() > 64)
				return false;
			for (usize i = 0; i < slot.Size(); ++i) {
				const char c = slot[i];
				const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
				if (!ok)
					return false;
			}
			return true;
		}

		// Le fichier paraît D'UN COUP : Update() ne doit jamais lire une moitié de résultat.
		bool PoserResultat(const NkString &folder, const NkString &slot, const NkString &corps) noexcept {
			if (!NomValide(slot))
				return false;
			if (!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr()))
				return false;
			const NkString final = NkPhotoPicker::ResultPath(folder, slot);
			const NkString provisoire = final + ".tmp";
			const NkString texte = NkString(kEntete) + "\n" + corps;
			if (!NkFile::WriteAllText(provisoire.CStr(), texte.CStr()))
				return false;
			if (NkFile::Exists(final.CStr()))
				NkFile::Delete(final.CStr());
			return NkFile::Move(provisoire.CStr(), final.CStr());
		}

		bool ParDefaut(const NkPhotoPickRequest &q) noexcept {
			return q.applyOrientation && q.damaged == NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE && q.stripMetadata &&
				   !q.keepOriginal;
		}

		// Le système d'un téléphone lit une photo abîmée sans rien en dire (données écrasées, milieu brouillé) : notre
		// lecture, elle, le sait. Rien n'est gardé de l'image.
		bool EstAbimee(const NkString &chemin) noexcept {
			NkPhotoImportOptions options;
			options.applyOrientation = false;
			options.maxSide = 64;
			NkPhotoImportResult image;
			NkPhotoImportFile(chemin, options, image);
			return image.damaged;
		}

		// La demande gardée sur le disque, une ligne par choix. Absente : la demande par défaut. Elle s'écrit toujours,
		// même par défaut : sans l'original recopié, personne ne pourrait dire au jeu que la photo est abîmée.
		bool PoserDemande(const NkString &chemin, const NkPhotoPickRequest &q) noexcept {
			if (NkFile::Exists(chemin.CStr()))
				NkFile::Delete(chemin.CStr());
			const NkString texte = NkFormat("{0}\ngrand_cote={1}\nredresser={2}\ngarder_abimee={3}\neffacer_exif={4}\norigine={5}\n",
											kEntete, q.maxSide, q.applyOrientation ? 1 : 0,
											q.damaged == NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP ? 1 : 0, q.stripMetadata ? 1 : 0,
											q.keepOriginal ? 1 : 0);
			return NkFile::WriteAllText(chemin.CStr(), texte.CStr());
		}

		NkPhotoPickRequest LireDemande(const NkString &chemin, const NkString &slot) noexcept {
			NkPhotoPickRequest q;
			q.slot = slot;
			const NkString texte = NkFile::Exists(chemin.CStr()) ? NkFile::ReadAllText(chemin.CStr()) : NkString();
			const auto valeur = [&texte](const char *nom, int32 defaut) {
				const NkString cle = NkString("\n") + nom + "=";
				const usize i = texte.Find(cle.CStr());
				int32 v = defaut;
				if (i == NkString::npos || i + cle.Size() >= texte.Size())
					return defaut;
				const usize d = i + cle.Size();
				const usize f = texte.Find('\n', d);
				const NkString mot = texte.SubStr(d, (f == NkString::npos ? texte.Size() : f) - d);
				return mot.ToInt(v) ? v : defaut;
			};
			const int32 cote = valeur("grand_cote", int32(q.maxSide));
			q.maxSide = cote >= 0 ? uint32(cote) : q.maxSide;
			q.applyOrientation = valeur("redresser", 1) != 0;
			q.damaged = valeur("garder_abimee", 0) != 0 ? NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP
														  : NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE;
			q.stripMetadata = valeur("effacer_exif", 1) != 0;
			q.keepOriginal = valeur("origine", 0) != 0;
			return q;
		}

		// Les premiers octets d'un fichier : assez pour reconnaître son format sans le lire en entier.
		NkVector<nk_uint8> LireDebut(const NkString &chemin) noexcept {
			NkVector<nk_uint8> tete;
			NkFile fichier;
			if (!fichier.Open(chemin.CStr()))
				return tete;
			tete.Resize(64);
			tete.Resize(fichier.Read(tete.Data(), 64));
			return tete;
		}

		// Importe UN fichier selon la demande et l'ajoute à `out`. L'état « abîmée » y est noté même après un refus. Le
		// fichier source n'est que lu.
		NkPhotoError Importer(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source,
							  NkPhotoPickResult &out) noexcept {
			NkPhotoImportOptions options;
			options.maxSide = request.maxSide;
			options.applyOrientation = request.applyOrientation;
			options.damaged = request.damaged;
			options.stripMetadata = request.stripMetadata;
			options.keepOriginal = request.keepOriginal;
			NkPhotoImportResult image;
			const bool lue = NkPhotoImportFile(source, options, image);
			if (image.damaged) {
				out.damaged = true;
				out.rowsRead = image.rowsRead;
				out.rowsTotal = image.rowsTotal;
			}
			if (!lue)
				return image.error;
			if (!NomValide(request.slot) ||
				(!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr())))
				return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
			NkString base;
			uint64 marque = uint64(NkChrono::Now().seconds * 1000.0);
			do {
				base = NkFormat("{0}/{1}@{2}", folder, request.slot, marque);
				++marque;
			} while (NkFile::Exists((base + ".png").CStr()) || NkFile::Exists((base + ".origine").CStr()) ||
					 NkFile::Exists((base + ".brute").CStr()));
			NkPhotoSaveOptions ecriture;
			ecriture.exif = image.exif; // vide si la demande efface les métadonnées
			const NkPhotoError ecrit = NkPhotoSave(image.image, base + ".png", ecriture);
			if (ecrit != NkPhotoError::NK_PHOTO_ERROR_NONE)
				return ecrit;
			if (request.keepOriginal) {
				if (!NkFile::WriteAllBytes((base + ".origine").CStr(), image.original)) {
					NkFile::Delete((base + ".png").CStr());
					return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
				}
				out.originals.PushBack(base + ".origine");
			}
			out.files.PushBack(base + ".png");
			return NkPhotoError::NK_PHOTO_ERROR_NONE;
		}

#if defined(NKENTSEU_PLATFORM_ANDROID)

		// Appelle NkNativeActivity.nkChoisirImage(String dossier, String nom, int grandCote, int combien).
		class NkSystemPickProvider : public NkIPhotoPickProvider {
			public:
				bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
					return Appeler(&request, &folder);
				}

				// Sans demande : dit seulement si l'activité de l'application sait ouvrir le sélecteur.
				static bool Appeler(const NkPhotoPickRequest *request, const NkString *folder) {
					if (!nk_android_global_app || !nk_android_global_app->activity)
						return false;
					ANativeActivity *activite = nk_android_global_app->activity;
					JNIEnv *env = nullptr;
					bool attache = false;
					if (activite->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
						if (activite->vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
							return false;
						attache = true;
					}
					bool parti = false;
					jclass classe = env->GetObjectClass(activite->clazz);
					jmethodID methode = env->GetMethodID(classe, "nkChoisirImage", "(Ljava/lang/String;Ljava/lang/String;II)Z");
					if (env->ExceptionCheck()) {
						// L'application n'utilise pas NkNativeActivity : pas de sélecteur, et on le dit.
						env->ExceptionClear();
						methode = nullptr;
					}
					if (methode && !request) {
						parti = true;
					}
					else if (methode) {
						jstring dossier = env->NewStringUTF(folder->CStr());
						jstring nom = env->NewStringUTF(request->slot.CStr());
						parti = env->CallBooleanMethod(activite->clazz, methode, dossier, nom, jint(request->maxSide),
													   jint(request->maxCount)) == JNI_TRUE;
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							parti = false;
						}
						env->DeleteLocalRef(dossier);
						env->DeleteLocalRef(nom);
					}
					env->DeleteLocalRef(classe);
					if (attache)
						activite->vm->DetachCurrentThread();
					return parti;
				}
		};

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)

		class NkSystemPickProvider : public NkIPhotoPickProvider {
			public:
				bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
					return NkHarmonyPhotoPick(folder, request.slot, request.maxSide, request.maxCount);
				}
		};

#elif defined(NKENTSEU_PLATFORM_WINDOWS) || defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_MACOS)

		class NkSystemPickProvider : public NkIPhotoPickProvider {
			public:
				bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
					const NkPhotoPickRequest demande = request;
					const NkString dossier = folder;
					auto choisir = [demande, dossier](void *) {
						const NkDialogResult r =
							NkDialogs::OpenFileDialog("*.png;*.jpg;*.jpeg;*.webp;*.bmp;*.gif", demande.title);
						if (!r.confirmed || r.path.Empty())
							NkPhotoPicker::WriteCancelled(dossier, demande.slot);
						else
							NkPhotoPicker::ImportInto(dossier, demande, r.path);
					};
#if defined(NKENTSEU_PLATFORM_MACOS)
					// AppKit n'ouvre un panneau que depuis le thread principal.
					choisir(nullptr);
#else
					// La boîte du système est modale : dans son propre thread, le jeu continue de se dessiner derrière.
					// Le thread ne tient que des copies ; le sélecteur peut être détruit avant lui.
					threading::NkThread fil(choisir);
					fil.Detach();
#endif
					return true;
				}
		};

#else

		class NkSystemPickProvider : public NkIPhotoPickProvider {
			public:
				bool Launch(const NkPhotoPickRequest &, const NkString &) override {
					return false;
				}
		};

#endif

	} // namespace

	// Le fournisseur donné n'est pas possédé ; sans lui, Open crée celui du système.
	NkPhotoPicker::NkPhotoPicker(NkIPhotoPickProvider *provider) : mProvider(provider) {
	}

	NkPhotoPicker::~NkPhotoPicker() = default;

	// Oui seulement là où un sélecteur existe.
	bool NkPhotoPicker::IsAvailable() {
		// On répond non là où le sélecteur manque, pour qu'un jeu ne montre pas un bouton mort. Android : oui si
		// l'activité de l'application est NkNativeActivity (ou une fille), elle seule porte nkChoisirImage.
#if defined(NKENTSEU_PLATFORM_ANDROID)
		return NkSystemPickProvider::Appeler(nullptr, nullptr);
#elif defined(NKENTSEU_PLATFORM_HARMONYOS) // avant Linux, que HarmonyOS définit aussi
		return NkHarmonyPhotoReady(); // non si l'application n'embarque pas NkHarmonyBridge.ts
#elif defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_WINDOWS)
		return true;
#else
		return false; // iOS, Web
#endif
	}

	// Le dossier privé des images.
	void NkPhotoPicker::SetFolder(const NkString &folder) {
		mFolder = folder;
	}

	// Le dossier posé, sinon celui du système sur téléphone, sinon rien.
	NkString NkPhotoPicker::GetFolder() const {
		if (!mFolder.Empty())
			return mFolder;
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (nk_android_global_app && nk_android_global_app->activity && nk_android_global_app->activity->internalDataPath)
			return NkString(nk_android_global_app->activity->internalDataPath) + "/nk_photo";
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		const NkString prive = NkHarmonyPhotoFilesDir();
		if (!prive.Empty())
			return prive + "/nk_photo";
#endif
		return NkString();
	}

	// Le fichier de la réponse.
	NkString NkPhotoPicker::ResultPath(const NkString &folder, const NkString &slot) {
		return folder + "/" + slot + ".choix";
	}

	// Une réponse « choisie », une ligne par image.
	bool NkPhotoPicker::WriteChosen(const NkString &folder, const NkString &slot, const NkVector<NkString> &files) {
		NkString corps = "etat=choisie\n";
		for (const NkString &f : files)
			corps += NkString("image=") + f + "\n";
		return PoserResultat(folder, slot, corps);
	}

	// Une réponse « annulée ».
	bool NkPhotoPicker::WriteCancelled(const NkString &folder, const NkString &slot) {
		return PoserResultat(folder, slot, "etat=annulee\n");
	}

	// Une réponse « refusée », avec son jeton.
	bool NkPhotoPicker::WriteRefused(const NkString &folder, const NkString &slot, NkPhotoError error) {
		return PoserResultat(folder, slot, NkString("etat=refusee\nraison=") + NkPhotoErrorToken(error) + "\n");
	}

	// Importe l'image, puis écrit la réponse qui en découle.
	bool NkPhotoPicker::ImportInto(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source) {
		NkPhotoPickResult une;
		const NkPhotoError erreur = Importer(folder, request, source, une);
		NkString corps = erreur == NkPhotoError::NK_PHOTO_ERROR_NONE
							 ? NkString("etat=choisie\n")
							 : NkString("etat=refusee\nraison=") + NkPhotoErrorToken(erreur) + "\n";
		for (const NkString &f : une.files)
			corps += NkString("image=") + f + "\n";
		for (const NkString &f : une.originals)
			corps += NkString("origine=") + f + "\n";
		if (une.damaged)
			corps += NkFormat("abimee={0}/{1}\n", une.rowsRead, une.rowsTotal);
		return PoserResultat(folder, request.slot, corps);
	}

	// Le fichier de la demande.
	NkString NkPhotoPicker::RequestPath(const NkString &folder, const NkString &slot) {
		return folder + "/" + slot + ".demande";
	}

	// Efface l'ancienne réponse, écrit la demande, puis ouvre le sélecteur.
	bool NkPhotoPicker::Open(const NkPhotoPickRequest &request) {
		if (mState == NkPhotoPickState::NK_PHOTO_PICK_WAITING) {
			mError = NkPhotoError::NK_PHOTO_ERROR_BUSY;
			return false;
		}
		const NkString dossier = GetFolder();
		mResult = NkPhotoPickResult{};
		mSlot = request.slot;
		mWatchLate = false;
		mError = NkPhotoError::NK_PHOTO_ERROR_NONE;
		if (!NomValide(request.slot) || dossier.Empty() ||
			(!NkDirectory::Exists(dossier.CStr()) && !NkDirectory::CreateRecursive(dossier.CStr()))) {
			mError = NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
			mState = NkPhotoPickState::NK_PHOTO_PICK_REFUSED;
			return false;
		}
		// Un résultat laissé par un choix précédent ne doit pas passer pour la réponse à celui-ci.
		const NkString ancien = ResultPath(dossier, mSlot);
		if (NkFile::Exists(ancien.CStr()))
			NkFile::Delete(ancien.CStr());
		if (!PoserDemande(RequestPath(dossier, mSlot), request)) {
			mError = NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
			mState = NkPhotoPickState::NK_PHOTO_PICK_REFUSED;
			return false;
		}
		if (!mProvider) {
			mOwned = memory::NkMakeUnique<NkSystemPickProvider>();
			mProvider = mOwned.Get();
		}
		mState = NkPhotoPickState::NK_PHOTO_PICK_WAITING;
		mNextPoll = 0.0;
		if (!mProvider || !mProvider->Launch(request, dossier)) {
			mError = NkPhotoError::NK_PHOTO_ERROR_NO_PICKER;
			mState = NkPhotoPickState::NK_PHOTO_PICK_REFUSED;
			return false;
		}
		return true;
	}

	// Cherche une réponse laissée pendant que l'application était morte.
	bool NkPhotoPicker::Recover(const NkString &slot) {
		const NkString dossier = GetFolder();
		if (mState != NkPhotoPickState::NK_PHOTO_PICK_IDLE || dossier.Empty() || !NomValide(slot))
			return false;
		mSlot = slot;
		mWatchLate = !ReadResult();
		return !mWatchLate;
	}

	// Guette la réponse, plus souvent pendant un choix qu'après un Recover.
	void NkPhotoPicker::Update() {
		const bool attend = mState == NkPhotoPickState::NK_PHOTO_PICK_WAITING;
		if (!attend && !(mWatchLate && mState == NkPhotoPickState::NK_PHOTO_PICK_IDLE))
			return;
		const float64 t = NkChrono::Now().seconds;
		if (t < mNextPoll)
			return;
		mNextPoll = t + (attend ? 0.1 : 0.5); // dix regards par seconde suffisent à un choix humain
		if (ReadResult())
			mWatchLate = false;
	}

	// Lit la réponse, importe les fichiers bruts, puis pose l'état.
	bool NkPhotoPicker::ReadResult() {
		const NkString dossier = GetFolder();
		const NkString chemin = ResultPath(dossier, mSlot);
		if (!NkFile::Exists(chemin.CStr()))
			return false;
		const NkString texte = NkFile::ReadAllText(chemin.CStr());
		NkFile::Delete(chemin.CStr());
		mResult = NkPhotoPickResult{};
		mResult.slot = mSlot;
		NkString etat;
		NkString raison;
		bool entete = false;
		bool dehors = false;
		NkVector<NkString> brutes;
		usize debut = 0;
		while (debut < texte.Size()) {
			usize fin = texte.Find('\n', debut);
			if (fin == NkString::npos)
				fin = texte.Size();
			NkString ligne = texte.SubStr(debut, fin - debut);
			debut = fin + 1;
			if (!ligne.Empty() && ligne[ligne.Size() - 1] == '\r')
				ligne = ligne.SubStr(0, ligne.Size() - 1);
			if (ligne == kEntete)
				entete = true;
			else if (ligne.StartsWith("etat="))
				etat = ligne.SubStr(5);
			else if (ligne.StartsWith("raison="))
				raison = ligne.SubStr(7);
			else if (ligne.StartsWith("image=") || ligne.StartsWith("origine=") || ligne.StartsWith("brute=")) {
				const bool image = ligne.StartsWith("image=");
				const bool origine = ligne.StartsWith("origine=");
				const NkString f = ligne.SubStr(origine ? 8 : 6);
				// Une image rendue vit dans le dossier privé, ou elle n'est pas rendue.
				const NkString attendu = dossier + "/" + mSlot + "@";
				if (!f.StartsWith(attendu.CStr()) || f.Find("..") != NkString::npos)
					dehors = true;
				else if (!NkFile::Exists(f.CStr()))
					continue;
				else if (image)
					mResult.files.PushBack(f);
				else if (origine)
					mResult.originals.PushBack(f);
				else
					brutes.PushBack(f);
			}
			else if (ligne.StartsWith("abimee=")) {
				const usize barre = ligne.Find('/');
				int32 lues = 0;
				int32 total = 0;
				if (barre != NkString::npos && barre > 7) {
					ligne.SubStr(7, barre - 7).ToInt(lues);
					ligne.SubStr(barre + 1).ToInt(total);
				}
				mResult.damaged = true;
				mResult.rowsRead = lues > 0 ? uint32(lues) : 0;
				mResult.rowsTotal = total > 0 ? uint32(total) : 0;
			}
		}
		// Le pont du téléphone a recopié l'original sans y toucher : c'est ici que la demande s'applique, par le même
		// code que sur ordinateur. HEIC et AVIF, que seul le système sait lire, gardent l'image qu'il a rendue.
		if (entete && !dehors && !brutes.Empty()) {
			const NkPhotoPickRequest demande = LireDemande(RequestPath(dossier, mSlot), mSlot);
			for (const NkString &brute : brutes) {
				const NkVector<nk_uint8> tete = LireDebut(brute);
				const NkPhotoFormat format = NkPhotoProbe(tete.Data(), tete.Size()).format;
				// L'image que le système a tirée du MÊME choix porte le même nom, avec une autre extension.
				const NkString base = brute.SubStr(0, brute.RFind('.') + 1);
				bool rendue = false;
				for (const NkString &f : mResult.files)
					rendue = rendue || f.StartsWith(base.CStr());
				bool celleDuSysteme =
					format == NkPhotoFormat::NK_PHOTO_FORMAT_HEIF || format == NkPhotoFormat::NK_PHOTO_FORMAT_TIFF;
				// Demande par défaut : son image est déjà la bonne, sauf si le JPEG est abîmé et qu'il ne l'a pas dit.
				if (!celleDuSysteme && rendue && ParDefaut(demande))
					celleDuSysteme = format != NkPhotoFormat::NK_PHOTO_FORMAT_JPEG || !EstAbimee(brute);
				NkPhotoError erreur = NkPhotoError::NK_PHOTO_ERROR_NONE;
				if (!celleDuSysteme) {
					erreur = Importer(dossier, demande, brute, mResult);
					// Trop grande pour notre lecture entière, mais le système a su la réduire en lisant : on garde la sienne.
					celleDuSysteme = rendue && erreur == NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
				}
				if (celleDuSysteme) {
					if (demande.keepOriginal)
						mResult.originals.PushBack(brute);
					else
						NkFile::Delete(brute.CStr());
					continue;
				}
				NkVector<NkString> restent;
				for (const NkString &f : mResult.files) {
					if (f.StartsWith(base.CStr()))
						NkFile::Delete(f.CStr());
					else
						restent.PushBack(f);
				}
				mResult.files = restent;
				NkFile::Delete(brute.CStr());
				if (erreur != NkPhotoError::NK_PHOTO_ERROR_NONE)
					raison = NkPhotoErrorToken(erreur);
			}
			etat = mResult.files.Empty() ? "refusee" : "choisie";
		}
		if (entete && etat == "annulee") {
			mState = NkPhotoPickState::NK_PHOTO_PICK_CANCELLED;
			return true;
		}
		if (entete && etat == "choisie" && !dehors && !mResult.files.Empty()) {
			mState = NkPhotoPickState::NK_PHOTO_PICK_CHOSEN;
			return true;
		}
		mResult.files.Clear();
		mError = etat == "refusee" ? NkPhotoErrorFromToken(raison) : NkPhotoError::NK_PHOTO_ERROR_UNREADABLE;
		mState = NkPhotoPickState::NK_PHOTO_PICK_REFUSED;
		logger.Warnf("[NkPhotoPicker] image refusee : %s", NkPhotoErrorToken(mError));
		return true;
	}

	// Rend le résultat une fois et efface les images remplacées du même nom.
	bool NkPhotoPicker::TakeResult(NkPhotoPickResult &out) {
		if (mState != NkPhotoPickState::NK_PHOTO_PICK_CHOSEN)
			return false;
		out = mResult;
		const NkString motif = mSlot + "@*";
		const NkString dossier = GetFolder();
		for (const NkString &f : NkDirectory::GetFiles(dossier.CStr(), motif.CStr())) {
			bool garde = false;
			const NkVector<NkString> *const listes[2] = {&mResult.files, &mResult.originals};
			for (const NkVector<NkString> *liste : listes) {
				for (const NkString &g : *liste) {
					// GetFiles rend des séparateurs de la plateforme : on compare le nom, après le dernier séparateur.
					const usize a = f.RFind('@');
					const usize b = g.RFind('@');
					garde = garde || (a != NkString::npos && b != NkString::npos && f.SubStr(a) == g.SubStr(b));
				}
			}
			if (!garde)
				NkFile::Delete(f.CStr());
		}
		mResult = NkPhotoPickResult{};
		mState = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
		return true;
	}

	// Revient au repos, sauf pendant un choix.
	void NkPhotoPicker::Reset() {
		if (mState == NkPhotoPickState::NK_PHOTO_PICK_WAITING)
			return;
		mResult = NkPhotoPickResult{};
		mError = NkPhotoError::NK_PHOTO_ERROR_NONE;
		mState = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
	}

} // namespace nkentseu
