// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkPhotoPicker.cpp
// =============================================================================
// Description :
//   « Choisir une image » par le sélecteur du système ; la réponse passe par un fichier.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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

		const char *const kHeader = "NKPHOTO 1";

		// Le séparateur « @ » est interdit dans un nom de choix : « photo » ne peut donc pas effacer les images de
		// « photo_2 ».
		bool ValidName(const NkString &slot) noexcept {
			if (slot.Empty() || slot.Size() > 64)
				return false;
			for (usize i = 0; i < slot.Size(); ++i) {
				const char c = slot[i];
				const bool ok =
					(c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
				if (!ok)
					return false;
			}
			return true;
		}

		// Le fichier paraît D'UN COUP : Update() ne doit jamais lire une moitié de résultat.
		bool WriteAnswer(const NkString &folder, const NkString &slot, const NkString &body) noexcept {
			if (!ValidName(slot))
				return false;
			if (!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr()))
				return false;
			const NkString final = NkPhotoPicker::ResultPath(folder, slot);
			const NkString temporary = final + ".tmp";
			const NkString text = NkString(kHeader) + "\n" + body;
			if (!NkFile::WriteAllText(temporary.CStr(), text.CStr()))
				return false;
			if (NkFile::Exists(final.CStr()))
				NkFile::Delete(final.CStr());
			return NkFile::Move(temporary.CStr(), final.CStr());
		}

		bool IsDefault(const NkPhotoPickRequest &q) noexcept {
			return q.applyOrientation && q.damaged == NkPhotoDamaged::NK_PhotoDamaged_Refuse && q.stripMetadata &&
				   !q.keepOriginal;
		}

		// Le système d'un téléphone lit une photo abîmée sans rien en dire (données écrasées, milieu brouillé) : notre
		// lecture, elle, le sait. Rien n'est gardé de l'image.
		bool IsDamaged(const NkString &path) noexcept {
			NkPhotoImportOptions options;
			options.applyOrientation = false;
			options.maxSide = 64;
			NkPhotoImportResult image;
			NkPhotoImportFile(path, options, image);
			return image.damaged;
		}

		// La demande gardée sur le disque, une ligne par choix. Absente : la demande par défaut. Elle s'écrit toujours,
		// même par défaut : sans l'original recopié, personne ne pourrait dire au jeu que la photo est abîmée.
		bool WriteRequest(const NkString &path, const NkPhotoPickRequest &q) noexcept {
			if (NkFile::Exists(path.CStr()))
				NkFile::Delete(path.CStr());
			const NkString text = NkFormat(
				"{0}\ngrand_cote={1}\nredresser={2}\ngarder_abimee={3}\neffacer_exif={4}\norigine={5}\n", kHeader,
				q.maxSide, q.applyOrientation ? 1 : 0, q.damaged == NkPhotoDamaged::NK_PhotoDamaged_Keep ? 1 : 0,
				q.stripMetadata ? 1 : 0, q.keepOriginal ? 1 : 0);
			return NkFile::WriteAllText(path.CStr(), text.CStr());
		}

		NkPhotoPickRequest ReadRequest(const NkString &path, const NkString &slot) noexcept {
			NkPhotoPickRequest q;
			q.slot = slot;
			const NkString text = NkFile::Exists(path.CStr()) ? NkFile::ReadAllText(path.CStr()) : NkString();
			const auto value = [&text](const char *name, int32 fallback) {
				const NkString key = NkString("\n") + name + "=";
				const usize i = text.Find(key.CStr());
				int32 v = fallback;
				if (i == NkString::npos || i + key.Size() >= text.Size())
					return fallback;
				const usize d = i + key.Size();
				const usize f = text.Find('\n', d);
				const NkString word = text.SubStr(d, (f == NkString::npos ? text.Size() : f) - d);
				return word.ToInt(v) ? v : fallback;
			};
			const int32 side = value("grand_cote", int32(q.maxSide));
			q.maxSide = side >= 0 ? uint32(side) : q.maxSide;
			q.applyOrientation = value("redresser", 1) != 0;
			q.damaged = value("garder_abimee", 0) != 0 ? NkPhotoDamaged::NK_PhotoDamaged_Keep
													   : NkPhotoDamaged::NK_PhotoDamaged_Refuse;
			q.stripMetadata = value("effacer_exif", 1) != 0;
			q.keepOriginal = value("origine", 0) != 0;
			return q;
		}

		// Les premiers octets d'un fichier : assez pour reconnaître son format sans le lire en entier.
		NkVector<nk_uint8> ReadStart(const NkString &path) noexcept {
			NkVector<nk_uint8> head;
			NkFile file;
			if (!file.Open(path.CStr()))
				return head;
			head.Resize(64);
			head.Resize(file.Read(head.Data(), 64));
			return head;
		}

		// Importe UN fichier selon la demande et l'ajoute à `out`. L'état « abîmée » y est noté même après un refus. Le
		// fichier source n'est que lu.
		NkPhotoError ImportOne(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source,
							   NkPhotoPickResult &out) noexcept {
			NkPhotoImportOptions options;
			options.maxSide = request.maxSide;
			options.applyOrientation = request.applyOrientation;
			options.damaged = request.damaged;
			options.stripMetadata = request.stripMetadata;
			options.keepOriginal = request.keepOriginal;
			NkPhotoImportResult image;
			const bool loaded = NkPhotoImportFile(source, options, image);
			if (image.damaged) {
				out.damaged = true;
				out.rowsRead = image.rowsRead;
				out.rowsTotal = image.rowsTotal;
			}
			if (!loaded)
				return image.error;
			if (!ValidName(request.slot) ||
				(!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr())))
				return NkPhotoError::NK_PhotoError_Write_Failed;
			NkString base;
			uint64 marker = uint64(NkChrono::Now().seconds * 1000.0);
			do {
				base = NkFormat("{0}/{1}@{2}", folder, request.slot, marker);
				++marker;
			} while (NkFile::Exists((base + ".png").CStr()) || NkFile::Exists((base + ".origine").CStr()) ||
					 NkFile::Exists((base + ".brute").CStr()));
			NkPhotoSaveOptions writing;
			writing.exif = image.exif; // vide si la demande efface les métadonnées
			const NkPhotoError written = NkPhotoSave(image.image, base + ".png", writing);
			if (written != NkPhotoError::NK_PhotoError_None)
				return written;
			if (request.keepOriginal) {
				if (!NkFile::WriteAllBytes((base + ".origine").CStr(), image.original)) {
					NkFile::Delete((base + ".png").CStr());
					return NkPhotoError::NK_PhotoError_Write_Failed;
				}
				out.originals.PushBack(base + ".origine");
			}
			out.files.PushBack(base + ".png");
			return NkPhotoError::NK_PhotoError_None;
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
					ANativeActivity *activity = nk_android_global_app->activity;
					JNIEnv *env = nullptr;
					bool attached = false;
					if (activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK) {
						if (activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env)
							return false;
						attached = true;
					}
					bool launched = false;
					jclass javaClass = env->GetObjectClass(activity->clazz);
					jmethodID method =
						env->GetMethodID(javaClass, "nkChoisirImage", "(Ljava/lang/String;Ljava/lang/String;II)Z");
					if (env->ExceptionCheck()) {
						// L'application n'utilise pas NkNativeActivity : pas de sélecteur, et on le dit.
						env->ExceptionClear();
						method = nullptr;
					}
					if (method && !request) {
						launched = true;
					} else if (method) {
						jstring jFolder = env->NewStringUTF(folder->CStr());
						jstring jName = env->NewStringUTF(request->slot.CStr());
						launched = env->CallBooleanMethod(activity->clazz, method, jFolder, jName,
														  jint(request->maxSide), jint(request->maxCount)) == JNI_TRUE;
						if (env->ExceptionCheck()) {
							env->ExceptionClear();
							launched = false;
						}
						env->DeleteLocalRef(jFolder);
						env->DeleteLocalRef(jName);
					}
					env->DeleteLocalRef(javaClass);
					if (attached)
						activity->vm->DetachCurrentThread();
					return launched;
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
					const NkPhotoPickRequest requestCopy = request;
					const NkString folderCopy = folder;
					auto choose = [requestCopy, folderCopy](void *) {
						const NkDialogResult r =
							NkDialogs::OpenFileDialog("*.png;*.jpg;*.jpeg;*.webp;*.bmp;*.gif", requestCopy.title);
						if (!r.confirmed || r.path.Empty())
							NkPhotoPicker::WriteCancelled(folderCopy, requestCopy.slot);
						else
							NkPhotoPicker::ImportInto(folderCopy, requestCopy, r.path);
					};
#if defined(NKENTSEU_PLATFORM_MACOS)
					// AppKit n'ouvre un panneau que depuis le thread principal.
					choose(nullptr);
#else
					// La boîte du système est modale : dans son propre thread, le jeu continue de se dessiner derrière.
					// Le thread ne tient que des copies ; le sélecteur peut être détruit avant lui.
					threading::NkThread thread(choose);
					thread.Detach();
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
		if (nk_android_global_app && nk_android_global_app->activity &&
			nk_android_global_app->activity->internalDataPath)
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
		NkString body = "etat=choisie\n";
		for (const NkString &f : files)
			body += NkString("image=") + f + "\n";
		return WriteAnswer(folder, slot, body);
	}

	// Une réponse « annulée ».
	bool NkPhotoPicker::WriteCancelled(const NkString &folder, const NkString &slot) {
		return WriteAnswer(folder, slot, "etat=annulee\n");
	}

	// Une réponse « refusée », avec son jeton.
	bool NkPhotoPicker::WriteRefused(const NkString &folder, const NkString &slot, NkPhotoError error) {
		return WriteAnswer(folder, slot, NkString("etat=refusee\nraison=") + NkPhotoErrorToken(error) + "\n");
	}

	// Importe l'image, puis écrit la réponse qui en découle.
	bool NkPhotoPicker::ImportInto(const NkString &folder, const NkPhotoPickRequest &request, const NkString &source) {
		NkPhotoPickResult one;
		const NkPhotoError error = ImportOne(folder, request, source, one);
		NkString body = error == NkPhotoError::NK_PhotoError_None
							? NkString("etat=choisie\n")
							: NkString("etat=refusee\nraison=") + NkPhotoErrorToken(error) + "\n";
		for (const NkString &f : one.files)
			body += NkString("image=") + f + "\n";
		for (const NkString &f : one.originals)
			body += NkString("origine=") + f + "\n";
		if (one.damaged)
			body += NkFormat("abimee={0}/{1}\n", one.rowsRead, one.rowsTotal);
		return WriteAnswer(folder, request.slot, body);
	}

	// Le fichier de la demande.
	NkString NkPhotoPicker::RequestPath(const NkString &folder, const NkString &slot) {
		return folder + "/" + slot + ".demande";
	}

	// Efface l'ancienne réponse, écrit la demande, puis ouvre le sélecteur.
	bool NkPhotoPicker::Open(const NkPhotoPickRequest &request) {
		if (mState == NkPhotoPickState::NK_PhotoPickState_Waiting) {
			mError = NkPhotoError::NK_PhotoError_Busy;
			return false;
		}
		const NkString folder = GetFolder();
		mResult = NkPhotoPickResult{};
		mSlot = request.slot;
		mWatchLate = false;
		mError = NkPhotoError::NK_PhotoError_None;
		if (!ValidName(request.slot) || folder.Empty() ||
			(!NkDirectory::Exists(folder.CStr()) && !NkDirectory::CreateRecursive(folder.CStr()))) {
			mError = NkPhotoError::NK_PhotoError_Write_Failed;
			mState = NkPhotoPickState::NK_PhotoPickState_Refused;
			return false;
		}
		// Un résultat laissé par un choix précédent ne doit pas passer pour la réponse à celui-ci.
		const NkString previous = ResultPath(folder, mSlot);
		if (NkFile::Exists(previous.CStr()))
			NkFile::Delete(previous.CStr());
		if (!WriteRequest(RequestPath(folder, mSlot), request)) {
			mError = NkPhotoError::NK_PhotoError_Write_Failed;
			mState = NkPhotoPickState::NK_PhotoPickState_Refused;
			return false;
		}
		if (!mProvider) {
			mOwned = memory::NkMakeUnique<NkSystemPickProvider>();
			mProvider = mOwned.Get();
		}
		mState = NkPhotoPickState::NK_PhotoPickState_Waiting;
		mNextPoll = 0.0;
		if (!mProvider || !mProvider->Launch(request, folder)) {
			mError = NkPhotoError::NK_PhotoError_No_Picker;
			mState = NkPhotoPickState::NK_PhotoPickState_Refused;
			return false;
		}
		return true;
	}

	// Cherche une réponse laissée pendant que l'application était morte.
	bool NkPhotoPicker::Recover(const NkString &slot) {
		const NkString folder = GetFolder();
		if (mState != NkPhotoPickState::NK_PhotoPickState_Idle || folder.Empty() || !ValidName(slot))
			return false;
		mSlot = slot;
		mWatchLate = !ReadResult();
		return !mWatchLate;
	}

	// Guette la réponse, plus souvent pendant un choix qu'après un Recover.
	void NkPhotoPicker::Update() {
		const bool waiting = mState == NkPhotoPickState::NK_PhotoPickState_Waiting;
		if (!waiting && !(mWatchLate && mState == NkPhotoPickState::NK_PhotoPickState_Idle))
			return;
		const float64 t = NkChrono::Now().seconds;
		if (t < mNextPoll)
			return;
		mNextPoll = t + (waiting ? 0.1 : 0.5); // dix regards par seconde suffisent à un choix humain
		if (ReadResult())
			mWatchLate = false;
	}

	// Lit la réponse, importe les fichiers bruts, puis pose l'état.
	bool NkPhotoPicker::ReadResult() {
		const NkString folder = GetFolder();
		const NkString path = ResultPath(folder, mSlot);
		if (!NkFile::Exists(path.CStr()))
			return false;
		const NkString text = NkFile::ReadAllText(path.CStr());
		NkFile::Delete(path.CStr());
		mResult = NkPhotoPickResult{};
		mResult.slot = mSlot;
		NkString state;
		NkString reason;
		bool header = false;
		bool outside = false;
		NkVector<NkString> raws;
		usize start = 0;
		while (start < text.Size()) {
			usize end = text.Find('\n', start);
			if (end == NkString::npos)
				end = text.Size();
			NkString row = text.SubStr(start, end - start);
			start = end + 1;
			if (!row.Empty() && row[row.Size() - 1] == '\r')
				row = row.SubStr(0, row.Size() - 1);
			if (row == kHeader)
				header = true;
			else if (row.StartsWith("etat="))
				state = row.SubStr(5);
			else if (row.StartsWith("raison="))
				reason = row.SubStr(7);
			else if (row.StartsWith("image=") || row.StartsWith("origine=") || row.StartsWith("brute=")) {
				const bool image = row.StartsWith("image=");
				const bool original = row.StartsWith("origine=");
				const NkString f = row.SubStr(original ? 8 : 6);
				// Une image rendue vit dans le dossier privé, ou elle n'est pas rendue.
				const NkString expected = folder + "/" + mSlot + "@";
				if (!f.StartsWith(expected.CStr()) || f.Find("..") != NkString::npos)
					outside = true;
				else if (!NkFile::Exists(f.CStr()))
					continue;
				else if (image)
					mResult.files.PushBack(f);
				else if (original)
					mResult.originals.PushBack(f);
				else
					raws.PushBack(f);
			} else if (row.StartsWith("abimee=")) {
				const usize slash = row.Find('/');
				int32 rowsRead = 0;
				int32 total = 0;
				if (slash != NkString::npos && slash > 7) {
					row.SubStr(7, slash - 7).ToInt(rowsRead);
					row.SubStr(slash + 1).ToInt(total);
				}
				mResult.damaged = true;
				mResult.rowsRead = rowsRead > 0 ? uint32(rowsRead) : 0;
				mResult.rowsTotal = total > 0 ? uint32(total) : 0;
			}
		}
		// Le pont du téléphone a recopié l'original sans y toucher : c'est ici que la demande s'applique, par le même
		// code que sur ordinateur. HEIC et AVIF, que seul le système sait lire, gardent l'image qu'il a rendue.
		if (header && !outside && !raws.Empty()) {
			const NkPhotoPickRequest request = ReadRequest(RequestPath(folder, mSlot), mSlot);
			for (const NkString &raw : raws) {
				const NkVector<nk_uint8> head = ReadStart(raw);
				const NkPhotoFormat format = NkPhotoProbe(head.Data(), head.Size()).format;
				// L'image que le système a tirée du MÊME choix porte le même nom, avec une autre extension.
				const NkString base = raw.SubStr(0, raw.RFind('.') + 1);
				bool returned = false;
				for (const NkString &f : mResult.files)
					returned = returned || f.StartsWith(base.CStr());
				bool systemOne =
					format == NkPhotoFormat::NK_PhotoFormat_HEIF || format == NkPhotoFormat::NK_PhotoFormat_TIFF;
				// Demande par défaut : son image est déjà la bonne, sauf si le JPEG est abîmé et qu'il ne l'a pas dit.
				if (!systemOne && returned && IsDefault(request))
					systemOne = format != NkPhotoFormat::NK_PhotoFormat_JPEG || !IsDamaged(raw);
				NkPhotoError error = NkPhotoError::NK_PhotoError_None;
				if (!systemOne) {
					error = ImportOne(folder, request, raw, mResult);
					// Trop grande pour notre lecture entière, mais le système a su la réduire en lisant : on garde la
					// sienne.
					systemOne = returned && error == NkPhotoError::NK_PhotoError_Too_Large;
				}
				if (systemOne) {
					if (request.keepOriginal)
						mResult.originals.PushBack(raw);
					else
						NkFile::Delete(raw.CStr());
					continue;
				}
				NkVector<NkString> remaining;
				for (const NkString &f : mResult.files) {
					if (f.StartsWith(base.CStr()))
						NkFile::Delete(f.CStr());
					else
						remaining.PushBack(f);
				}
				mResult.files = remaining;
				NkFile::Delete(raw.CStr());
				if (error != NkPhotoError::NK_PhotoError_None)
					reason = NkPhotoErrorToken(error);
			}
			state = mResult.files.Empty() ? "refusee" : "choisie";
		}
		if (header && state == "annulee") {
			mState = NkPhotoPickState::NK_PhotoPickState_Cancelled;
			return true;
		}
		if (header && state == "choisie" && !outside && !mResult.files.Empty()) {
			mState = NkPhotoPickState::NK_PhotoPickState_Chosen;
			return true;
		}
		mResult.files.Clear();
		mError = state == "refusee" ? NkPhotoErrorFromToken(reason) : NkPhotoError::NK_PhotoError_Unreadable;
		mState = NkPhotoPickState::NK_PhotoPickState_Refused;
		logger.Warnf("[NkPhotoPicker] image refusee : %s", NkPhotoErrorToken(mError));
		return true;
	}

	// Rend le résultat une fois et efface les images remplacées du même nom.
	bool NkPhotoPicker::TakeResult(NkPhotoPickResult &out) {
		if (mState != NkPhotoPickState::NK_PhotoPickState_Chosen)
			return false;
		out = mResult;
		const NkString pattern = mSlot + "@*";
		const NkString folder = GetFolder();
		for (const NkString &f : NkDirectory::GetFiles(folder.CStr(), pattern.CStr())) {
			bool kept = false;
			const NkVector<NkString> *const lists[2] = {&mResult.files, &mResult.originals};
			for (const NkVector<NkString> *list : lists) {
				for (const NkString &g : *list) {
					// GetFiles rend des séparateurs de la plateforme : on compare le nom, après le dernier séparateur.
					const usize a = f.RFind('@');
					const usize b = g.RFind('@');
					kept = kept || (a != NkString::npos && b != NkString::npos && f.SubStr(a) == g.SubStr(b));
				}
			}
			if (!kept)
				NkFile::Delete(f.CStr());
		}
		mResult = NkPhotoPickResult{};
		mState = NkPhotoPickState::NK_PhotoPickState_Idle;
		return true;
	}

	// Revient au repos, sauf pendant un choix.
	void NkPhotoPicker::Reset() {
		if (mState == NkPhotoPickState::NK_PhotoPickState_Waiting)
			return;
		mResult = NkPhotoPickResult{};
		mError = NkPhotoError::NK_PhotoError_None;
		mState = NkPhotoPickState::NK_PhotoPickState_Idle;
	}

} // namespace nkentseu
