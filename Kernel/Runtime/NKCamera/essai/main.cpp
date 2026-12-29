// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// main.cpp
// =============================================================================
// Description :
//   NkPhotoEssai, l'application d'essai de « choisir une image » et de « l'appareil photo » sur un vrai
//   système.
//
//   Rien à l'écran : elle obéit à un fichier. Le banc (adb, hdc) pose <dossier privé>/nk_photo/essai.cmd, une commande
//   par ligne ; elle l'exécute, l'efface, et écrit ce qui arrive dans <dossier privé>/nk_photo/essai.txt et dans le
//   journal du système. Commandes :
//     choisir <nom> <grand côté> <combien>      synthetique | reelle     (quelle caméra)
//     ouvrir avant|arriere [largeur hauteur]    fermer | changer         photo <nom> | vue <nom>
//     pause | reprendre | etat | cameras | cycles <n> | quitter
//   « choisir » accepte aussi, à la suite : telle (ne pas redresser), garder (une photo abîmée), exif, origine.
//   Au démarrage, elle reprend un choix laissé par un lancement précédent (application tuée pendant le choix).
//
//   Construite seulement si NK_PHOTO_ESSAI=1 (voir NKCamera.jenga) : elle n'entre dans aucune construction ordinaire.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKWindow/NKWindow.h"
#include "NKWindow/NKMain.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKEvent/NkWindowEvent.h"

#include "NKCamera/Backend/NkSyntheticCameraBackend.h"
#include "NKCamera/NkCameraSystem.h"
#include "NKCamera/NkPhotoCamera.h"
#include "NKCamera/NkPhotoPicker.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkFormat.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;

NKENTSEU_DEFINE_APP_DATA(([]() {
	NkAppData d{};
	d.appName = "NkPhotoEssai";
	d.appVersion = "0.1.0";
	return d;
})());

namespace {

	const char *const kStates[] = {"fermee", "demande", "ouverture", "direct", "suspendue", "echec"};
	const char *const kPermissions[] = {"accordee", "jamais_demandee", "en_attente", "refusee", "refusee_pour_de_bon"};

	struct Trial {
			NkPhotoPicker picker;
			NkSyntheticCameraBackend synthetic;
			NkCameraBackend real;
			bool realReady = false;
			NkPhotoCamera realCamera{&real};
			NkPhotoCamera syntheticCamera{&synthetic};
			NkPhotoCamera *camera = &realCamera;
			NkString folder;
			NkPhotoPickState lastPickState = NkPhotoPickState::NK_PhotoPickState_Idle;
			uint32 lastState = 0;
			uint64 images = 0;
			bool finished = false;

			void Say(const NkString &line) {
				logger.Infof("[essai] %s", line.CStr());
				const NkString path = folder + "/essai.txt";
				NkFile::AppendAllText(path.CStr(), (line + "\n").CStr());
			}

			NKICameraBackend &ActiveBackend() {
				if (camera == &syntheticCamera)
					return synthetic;
				if (!realReady)
					realReady = real.Init();
				return real;
			}

			void Keep(const char *what, const NkImage &image, const NkString &name) {
				const NkString path = folder + "/" + name + ".png";
				const NkPhotoError e = NkPhotoSave(image, path);
				Say(NkFormat("{0} {1} {2}x{3} {4} coins {5}", what, name, image.Width(), image.Height(),
							 NkPhotoErrorToken(e), Corners(image)));
			}

			// Les quatre coins, en lettres : haut gauche, haut droit, bas gauche, bas droit. Les images du banc disent
			// RVBJ (rouge, vert, bleu, jaune) quand elles sont droites : jugé sans sortir le fichier du téléphone.
			static NkString Corners(const NkImage &image) {
				NkString s;
				const int32 w = image.Width();
				const int32 h = image.Height();
				for (int32 i = 0; i < 4 && w >= 16 && h >= 16 && image.Channels() == 4; ++i) {
					const uint8 *p =
						image.RowPtr(i < 2 ? h / 8 : h - 1 - h / 8) + usize((i & 1) ? w - 1 - w / 8 : w / 8) * 4;
					const bool r = p[0] > 128;
					const bool g = p[1] > 128;
					const bool b = p[2] > 128;
					s.Append(r && g && !b	 ? 'J'
							 : r && !g && !b ? 'R'
							 : g && !r && !b ? 'V'
							 : b && !r && !g ? 'B'
											 : '?');
				}
				return s;
			}

			// Le doigt, quand le banc ne peut pas écrire dans le dossier privé : l'écran est coupé en dix bandes.
			void Touch(float32 y, uint32 height) {
				const char *const bands[10][4] = {{"etat"},
												  {"cameras"},
												  {"choisir", "photo", "1024", "1"},
												  {"ouvrir", "avant"},
												  {"vue", "v"},
												  {"photo", "p"},
												  {"changer"},
												  {"fermer"},
												  {"cycles", "10"},
												  {"synthetique"}};
				const int32 index = height > 0 ? int32(y * 10.f / float32(height)) : -1;
				if (index < 0 || index > 9)
					return;
				NkVector<NkString> words;
				for (int32 i = 0; i < 4 && bands[index][i]; ++i)
					words.PushBack(bands[index][i]);
				Command(words);
			}

			void Command(const NkVector<NkString> &m) {
				const NkString &c = m[0];
				const NkString a = m.Size() > 1 ? m[1] : NkString("photo");
				if (c == "choisir") {
					NkPhotoPickRequest r;
					r.slot = a;
					r.maxSide = m.Size() > 2 ? uint32(m[2].ToInt32(1024)) : 1024u;
					r.maxCount = m.Size() > 3 ? uint32(m[3].ToInt32(1)) : 1u;
					for (usize i = 4; i < m.Size(); ++i) {
						if (m[i] == "telle")
							r.applyOrientation = false;
						else if (m[i] == "garder")
							r.damaged = NkPhotoDamaged::NK_PhotoDamaged_Keep;
						else if (m[i] == "exif")
							r.stripMetadata = false;
						else if (m[i] == "origine")
							r.keepOriginal = true;
					}
					Say(NkFormat("choisir {0} : {1}", a,
								 picker.Open(r) ? "parti" : NkPhotoErrorToken(picker.GetError())));
				} else if (c == "synthetique" || c == "reelle") {
					camera->Close();
					camera = c == "reelle" ? &realCamera : &syntheticCamera;
				} else if (c == "cameras") {
					for (const NkCameraDevice &d : ActiveBackend().EnumerateDevices()) {
						Say(NkFormat("camera {0} {1} capteur {2} modes {3}", d.id,
									 d.facing == NkCameraFacing::NK_CameraFacing_Front	? "avant"
									 : d.facing == NkCameraFacing::NK_CameraFacing_Back ? "arriere"
																						: "autre",
									 d.sensorOrientation, d.modes.Size()));
					}
				} else if (c == "ouvrir") {
					NkPhotoCameraConfig config;
					config.facing =
						a == "arriere" ? NkCameraFacing::NK_CameraFacing_Back : NkCameraFacing::NK_CameraFacing_Front;
					if (m.Size() > 3) {
						config.width = uint32(m[2].ToInt32(1280));
						config.height = uint32(m[3].ToInt32(720));
					}
					images = 0;
					const bool launched = camera->Open(config);
					Say(NkFormat("ouvrir {0} : {1}", a,
								 launched ? "parti" : NkPhotoCameraErrorToken(camera->GetError())));
				} else if (c == "fermer")
					camera->Close();
				else if (c == "pause")
					camera->OnPause();
				else if (c == "reprendre")
					camera->OnResume();
				else if (c == "changer")
					Say(NkFormat("changer : {0}", camera->Switch() ? "oui" : "non"));
				else if (c == "photo") {
					NkImage image;
					if (camera->TakePhoto(image))
						Keep("photo", image, a);
					else
						Say("photo : aucune image");
				} else if (c == "vue")
					Keep("vue", camera->GetPreview(), a);
				else if (c == "etat") {
					const uint32 p = uint32(ActiveBackend().GetPermission());
					Say(NkFormat("etat {0} permission {1} selecteur {2} rotation {3} images {4} detail {5}",
								 kStates[uint32(camera->GetState())], kPermissions[p < 5 ? p : 3],
								 NkPhotoPicker::IsAvailable() ? "oui" : "non", ActiveBackend().GetDisplayRotation(),
								 images, camera->GetErrorDetail()));
				} else if (c == "cycles") {
					// Ouvrir, voir une image, fermer, n fois de suite : ni blocage, ni caméra gardée, ni mémoire qui
					// monte.
					const int32 n = m.Size() > 1 ? m[1].ToInt32(50) : 50;
					int32 views = 0;
					float64 worst = 0.0;
					for (int32 i = 0; i < n; ++i) {
						const float64 t0 = NkChrono::Now().seconds;
						camera->Open({});
						while (NkChrono::Now().seconds - t0 < 10.0 &&
							   (camera->GetState() == NkPhotoCameraState::NK_PhotoCameraState_Asking ||
								camera->GetState() == NkPhotoCameraState::NK_PhotoCameraState_Opening)) {
							camera->Update();
							NkChrono::SleepMilliseconds(5);
						}
						views += camera->GetState() == NkPhotoCameraState::NK_PhotoCameraState_Live ? 1 : 0;
						camera->Close();
						const float64 d = NkChrono::Now().seconds - t0;
						worst = d > worst ? d : worst;
					}
					Say(NkFormat("cycles {0} : {1} avec image, le plus long {2} ms", n, views, int32(worst * 1000.0)));
				} else if (c == "quitter")
					finished = true;
				else
					Say(NkString("commande inconnue : ") + c);
			}

			void ReadCommands() {
				const NkString path = folder + "/essai.cmd";
				if (!NkFile::Exists(path.CStr()))
					return;
				const NkString text = NkFile::ReadAllText(path.CStr());
				NkFile::Delete(path.CStr());
				NkVector<NkString> words;
				NkString word;
				for (usize i = 0; i <= text.Size(); ++i) {
					const char c = i < text.Size() ? text[i] : '\n';
					if (c != ' ' && c != '\n' && c != '\r') {
						word.Append(c);
						continue;
					}
					if (!word.Empty())
						words.PushBack(word);
					word.Clear();
					if (c == '\n' && !words.Empty()) {
						Command(words);
						words.Clear();
					}
				}
			}

			void Follow() {
				picker.Update();
				if (picker.GetState() != lastPickState) {
					lastPickState = picker.GetState();
					if (lastPickState == NkPhotoPickState::NK_PhotoPickState_Chosen) {
						NkPhotoPickResult r;
						picker.TakeResult(r);
						lastPickState = picker.GetState();
						for (const NkString &f : r.files) {
							NkImage image;
							const bool loaded = image.Load(f.CStr(), 4) && image.IsValid();
							Say(NkFormat("choisie {0} {1}x{2} {3} coins {4}", r.slot, loaded ? image.Width() : 0,
										 loaded ? image.Height() : 0, f, loaded ? Corners(image) : NkString()));
						}
						for (const NkString &f : r.originals)
							Say(NkFormat("origine {0} {1} octets", f, NkFile::GetFileSize(f.CStr())));
						if (r.damaged)
							Say(NkFormat("abimee {0} lignes sur {1}", r.rowsRead, r.rowsTotal));
					} else if (lastPickState == NkPhotoPickState::NK_PhotoPickState_Cancelled)
						Say("choix annule");
					else if (lastPickState == NkPhotoPickState::NK_PhotoPickState_Refused)
						Say(NkFormat("choix refuse : {0}, abimee {1}, {2} lignes sur {3}",
									 NkPhotoErrorToken(picker.GetError()),
									 picker.GetRefusedInfo().damaged ? "oui" : "non", picker.GetRefusedInfo().rowsRead,
									 picker.GetRefusedInfo().rowsTotal));
				}
				const uint64 previousVersion = camera->GetPreviewVersion();
				camera->Update();
				images += camera->GetPreviewVersion() != previousVersion ? 1 : 0;
				const uint32 state = uint32(camera->GetState());
				if (state != lastState) {
					lastState = state;
					Say(NkFormat("camera {0} {1} {2}x{3} {4}", kStates[state],
								 NkPhotoCameraErrorToken(camera->GetError()), camera->GetPreview().Width(),
								 camera->GetPreview().Height(), camera->GetErrorDetail()));
				}
			}
	};

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;
	NkWindowConfig cfg;
	cfg.title = "NkPhotoEssai";
	NkWindow window;
	if (!window.Create(cfg))
		return -1;

	Trial trial;
	trial.folder = trial.picker.GetFolder();
	if (trial.folder.Empty())
		trial.folder = "nk_photo_essai";
	if (!NkDirectory::Exists(trial.folder.CStr()))
		NkDirectory::CreateRecursive(trial.folder.CStr());
	trial.picker.SetFolder(trial.folder);
	trial.Say(NkFormat("depart selecteur {0} dossier {1}", NkPhotoPicker::IsAvailable() ? "oui" : "non", trial.folder));
	if (trial.picker.Recover("photo"))
		trial.Say("choix repris du lancement precedent");

	NkEventSystem &ev = NkEvents();
	ev.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) {
		// La fermeture de la fenêtre est suivie.
		window.Close();
	});
	ev.AddEventCallback<NkTouchBeginEvent>([&](NkTouchBeginEvent *e) {
		if (e->GetNumTouches() > 0)
			trial.Touch(e->GetTouch(0).clientY, window.GetSize().y);
	});
	while (window.IsOpen() && !trial.finished) {
		ev.PollEvents();
		trial.ReadCommands();
		trial.Follow();
		NkChrono::SleepMilliseconds(15);
	}
	trial.camera->Close();
	trial.Say("fin");
	return 0;
}
