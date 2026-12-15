// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoPicker.cpp — « Choisir une image », par le sélecteur du système
// =============================================================================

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

#if defined(NKENTSEU_PLATFORM_ANDROID)

		// Appelle NkNativeActivity.nkChoisirImage(String dossier, String nom, int grandCote, int combien).
		class NkSystemPickProvider : public NkIPhotoPickProvider {
			public:
				bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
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
					if (methode) {
						jstring dossier = env->NewStringUTF(folder.CStr());
						jstring nom = env->NewStringUTF(request.slot.CStr());
						parti = env->CallBooleanMethod(activite->clazz, methode, dossier, nom, jint(request.maxSide),
													   jint(request.maxCount)) == JNI_TRUE;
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

	NkPhotoPicker::NkPhotoPicker(NkIPhotoPickProvider *provider) : mProvider(provider) {
	}

	NkPhotoPicker::~NkPhotoPicker() = default;

	bool NkPhotoPicker::IsAvailable() {
		// (15/12/2026) Android et HarmonyOS attendent leur pont : NkNativeActivity.nkChoisirImage et NkHarmonyBridge.ts
		// ne sont pas encore écrits. On répond non tant que c'est vrai, pour qu'un jeu ne montre pas un bouton mort.
#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_LINUX) || defined(NKENTSEU_PLATFORM_WINDOWS)
		return true;
#else
		return false; // Android, HarmonyOS, iOS, Web
#endif
	}

	void NkPhotoPicker::SetFolder(const NkString &folder) {
		mFolder = folder;
	}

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

	NkString NkPhotoPicker::ResultPath(const NkString &folder, const NkString &slot) {
		return folder + "/" + slot + ".choix";
	}

	bool NkPhotoPicker::WriteChosen(const NkString &folder, const NkString &slot, const NkVector<NkString> &files) {
		NkString corps = "etat=choisie\n";
		for (const NkString &f : files)
			corps += NkString("image=") + f + "\n";
		return PoserResultat(folder, slot, corps);
	}

	bool NkPhotoPicker::WriteCancelled(const NkString &folder, const NkString &slot) {
		return PoserResultat(folder, slot, "etat=annulee\n");
	}

	bool NkPhotoPicker::WriteRefused(const NkString &folder, const NkString &slot, NkPhotoError error) {
		return PoserResultat(folder, slot, NkString("etat=refusee\nraison=") + NkPhotoErrorToken(error) + "\n");
	}

	bool NkPhotoPicker::ImportInto(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source) {
		NkPhotoImportOptions options;
		options.maxSide = request.maxSide;
		NkPhotoImportResult image;
		if (!NkPhotoImportFile(source, options, image))
			return WriteRefused(folder, request.slot, image.error);
		if (!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr()))
			return false;
		NkString cible;
		uint64 marque = uint64(NkChrono::Now().seconds * 1000.0);
		do {
			cible = NkFormat("{0}/{1}@{2}.png", folder, request.slot, marque);
			++marque;
		} while (NkFile::Exists(cible.CStr()));
		const NkPhotoError ecrit = NkPhotoSave(image.image, cible);
		if (ecrit != NkPhotoError::NK_PHOTO_ERROR_NONE)
			return WriteRefused(folder, request.slot, ecrit);
		NkVector<NkString> fichiers;
		fichiers.PushBack(cible);
		return WriteChosen(folder, request.slot, fichiers);
	}

	bool NkPhotoPicker::Open(const NkPhotoPickRequest &request) {
		if (mState == NkPhotoPickState::NK_PHOTO_PICK_WAITING) {
			mError = NkPhotoError::NK_PHOTO_ERROR_BUSY;
			return false;
		}
		const NkString dossier = GetFolder();
		mResult = NkPhotoPickResult{};
		mSlot = request.slot;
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

	bool NkPhotoPicker::Recover(const NkString &slot) {
		const NkString dossier = GetFolder();
		if (mState != NkPhotoPickState::NK_PHOTO_PICK_IDLE || dossier.Empty() || !NomValide(slot))
			return false;
		if (!NkFile::Exists(ResultPath(dossier, slot).CStr()))
			return false;
		mSlot = slot;
		mState = NkPhotoPickState::NK_PHOTO_PICK_WAITING;
		return ReadResult();
	}

	void NkPhotoPicker::Update() {
		if (mState != NkPhotoPickState::NK_PHOTO_PICK_WAITING)
			return;
		const float64 t = NkChrono::Now().seconds;
		if (t < mNextPoll)
			return;
		mNextPoll = t + 0.1; // dix regards par seconde suffisent à un choix humain
		ReadResult();
	}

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
			else if (ligne.StartsWith("image=")) {
				const NkString f = ligne.SubStr(6);
				// Une image rendue vit dans le dossier privé, ou elle n'est pas rendue.
				const NkString attendu = dossier + "/" + mSlot + "@";
				if (!f.StartsWith(attendu.CStr()) || f.Find("..") != NkString::npos)
					dehors = true;
				else if (NkFile::Exists(f.CStr()))
					mResult.files.PushBack(f);
			}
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

	bool NkPhotoPicker::TakeResult(NkPhotoPickResult &out) {
		if (mState != NkPhotoPickState::NK_PHOTO_PICK_CHOSEN)
			return false;
		out = mResult;
		const NkString motif = mSlot + "@*";
		const NkString dossier = GetFolder();
		for (const NkString &f : NkDirectory::GetFiles(dossier.CStr(), motif.CStr())) {
			bool garde = false;
			for (const NkString &g : mResult.files) {
				// GetFiles rend des séparateurs de la plateforme : on compare le nom, après le dernier séparateur.
				const usize a = f.RFind('@');
				const usize b = g.RFind('@');
				garde = garde || (a != NkString::npos && b != NkString::npos && f.SubStr(a) == g.SubStr(b));
			}
			if (!garde)
				NkFile::Delete(f.CStr());
		}
		mResult = NkPhotoPickResult{};
		mState = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
		return true;
	}

	void NkPhotoPicker::Reset() {
		if (mState == NkPhotoPickState::NK_PHOTO_PICK_WAITING)
			return;
		mResult = NkPhotoPickResult{};
		mError = NkPhotoError::NK_PHOTO_ERROR_NONE;
		mState = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
	}

} // namespace nkentseu
