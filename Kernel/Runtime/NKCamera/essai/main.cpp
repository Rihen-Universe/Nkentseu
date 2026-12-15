// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkPhotoEssai — l'application d'essai de « choisir une image » et de « l'appareil photo » sur un vrai système.
//
// Rien à l'écran : elle obéit à un fichier. Le banc (adb, hdc) pose <dossier privé>/nk_photo/essai.cmd, une commande par
// ligne ; elle l'exécute, l'efface, et écrit ce qui arrive dans <dossier privé>/nk_photo/essai.txt et dans le journal du
// système. Commandes :
//   choisir <nom> <grand côté> <combien>      synthetique | reelle     (quelle caméra)
//   ouvrir avant|arriere [largeur hauteur]    fermer | changer         photo <nom> | vue <nom>
//   pause | reprendre | etat | cameras | cycles <n> | quitter
// « choisir » accepte aussi, à la suite : telle (ne pas redresser), garder (une photo abîmée), exif, origine.
// Au démarrage, elle reprend un choix laissé par un lancement précédent (application tuée pendant le choix).
//
// Construite seulement si NK_PHOTO_ESSAI=1 (voir NKCamera.jenga) : elle n'entre dans aucune construction ordinaire.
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

	const char *const kEtats[] = {"fermee", "demande", "ouverture", "direct", "suspendue", "echec"};
	const char *const kPermissions[] = {"accordee", "jamais_demandee", "en_attente", "refusee", "refusee_pour_de_bon"};

	struct Essai {
			NkPhotoPicker choix;
			NkSyntheticCameraBackend synthetique;
			NkCameraBackend reelle;
			bool reellePrete = false;
			NkPhotoCamera cameraReelle{&reelle};
			NkPhotoCamera cameraSynthetique{&synthetique};
			NkPhotoCamera *camera = &cameraReelle;
			NkString dossier;
			NkPhotoPickState dernierChoix = NkPhotoPickState::NK_PHOTO_PICK_IDLE;
			uint32 dernierEtat = 0;
			uint64 images = 0;
			bool fini = false;

			void Dire(const NkString &ligne) {
				logger.Infof("[essai] %s", ligne.CStr());
				const NkString chemin = dossier + "/essai.txt";
				NkFile::AppendAllText(chemin.CStr(), (ligne + "\n").CStr());
			}

			NKICameraBackend &Dorsal() {
				if (camera == &cameraSynthetique)
					return synthetique;
				if (!reellePrete)
					reellePrete = reelle.Init();
				return reelle;
			}

			void Garder(const char *quoi, const NkImage &image, const NkString &nom) {
				const NkString chemin = dossier + "/" + nom + ".png";
				const NkPhotoError e = NkPhotoSave(image, chemin);
				Dire(NkFormat("{0} {1} {2}x{3} {4} coins {5}", quoi, nom, image.Width(), image.Height(), NkPhotoErrorToken(e), Coins(image)));
			}

			/// Les quatre coins, en lettres : haut gauche, haut droit, bas gauche, bas droit. Les images du banc disent RVBJ
			/// (rouge, vert, bleu, jaune) quand elles sont droites : jugé sans sortir le fichier du téléphone.
			static NkString Coins(const NkImage &image) {
				NkString s;
				const int32 w = image.Width();
				const int32 h = image.Height();
				for (int32 i = 0; i < 4 && w >= 16 && h >= 16 && image.Channels() == 4; ++i) {
					const uint8 *p = image.RowPtr(i < 2 ? h / 8 : h - 1 - h / 8) + usize((i & 1) ? w - 1 - w / 8 : w / 8) * 4;
					const bool r = p[0] > 128;
					const bool v = p[1] > 128;
					const bool b = p[2] > 128;
					s.Append(r && v && !b ? 'J' : r && !v && !b ? 'R' : v && !r && !b ? 'V' : b && !r && !v ? 'B' : '?');
				}
				return s;
			}

			/// Le doigt, quand le banc ne peut pas écrire dans le dossier privé : l'écran est coupé en dix bandes.
			void Toucher(float32 y, uint32 hauteur) {
				const char *const bandes[10][4] = {{"etat"},	 {"cameras"},	  {"choisir", "photo", "1024", "1"}, {"ouvrir", "avant"},
												   {"vue", "v"}, {"photo", "p"}, {"changer"},						{"fermer"},
												   {"cycles", "10"}, {"synthetique"}};
				const int32 rang = hauteur > 0 ? int32(y * 10.f / float32(hauteur)) : -1;
				if (rang < 0 || rang > 9)
					return;
				NkVector<NkString> mots;
				for (int32 i = 0; i < 4 && bandes[rang][i]; ++i)
					mots.PushBack(bandes[rang][i]);
				Commande(mots);
			}

			void Commande(const NkVector<NkString> &m) {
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
							r.damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP;
						else if (m[i] == "exif")
							r.stripMetadata = false;
						else if (m[i] == "origine")
							r.keepOriginal = true;
					}
					Dire(NkFormat("choisir {0} : {1}", a, choix.Open(r) ? "parti" : NkPhotoErrorToken(choix.GetError())));
				}
				else if (c == "synthetique" || c == "reelle") {
					camera->Close();
					camera = c == "reelle" ? &cameraReelle : &cameraSynthetique;
				}
				else if (c == "cameras") {
					for (const NkCameraDevice &d : Dorsal().EnumerateDevices()) {
						Dire(NkFormat("camera {0} {1} capteur {2} modes {3}", d.id,
									  d.facing == NkCameraFacing::NK_CAMERA_FACING_FRONT  ? "avant"
									  : d.facing == NkCameraFacing::NK_CAMERA_FACING_BACK ? "arriere"
																						  : "autre",
									  d.sensorOrientation, d.modes.Size()));
					}
				}
				else if (c == "ouvrir") {
					NkPhotoCameraConfig config;
					config.facing = a == "arriere" ? NkCameraFacing::NK_CAMERA_FACING_BACK : NkCameraFacing::NK_CAMERA_FACING_FRONT;
					if (m.Size() > 3) {
						config.width = uint32(m[2].ToInt32(1280));
						config.height = uint32(m[3].ToInt32(720));
					}
					images = 0;
					const bool parti = camera->Open(config);
					Dire(NkFormat("ouvrir {0} : {1}", a, parti ? "parti" : NkPhotoCameraErrorToken(camera->GetError())));
				}
				else if (c == "fermer")
					camera->Close();
				else if (c == "pause")
					camera->OnPause();
				else if (c == "reprendre")
					camera->OnResume();
				else if (c == "changer")
					Dire(NkFormat("changer : {0}", camera->Switch() ? "oui" : "non"));
				else if (c == "photo") {
					NkImage image;
					if (camera->TakePhoto(image))
						Garder("photo", image, a);
					else
						Dire("photo : aucune image");
				}
				else if (c == "vue")
					Garder("vue", camera->GetPreview(), a);
				else if (c == "etat") {
					const uint32 p = uint32(Dorsal().GetPermission());
					Dire(NkFormat("etat {0} permission {1} selecteur {2} rotation {3} images {4} detail {5}",
								  kEtats[uint32(camera->GetState())], kPermissions[p < 5 ? p : 3],
								  NkPhotoPicker::IsAvailable() ? "oui" : "non", Dorsal().GetDisplayRotation(), images,
								  camera->GetErrorDetail()));
				}
				else if (c == "cycles") {
					// Ouvrir, voir une image, fermer, n fois de suite : ni blocage, ni caméra gardée, ni mémoire qui monte.
					const int32 n = m.Size() > 1 ? m[1].ToInt32(50) : 50;
					int32 vues = 0;
					float64 pire = 0.0;
					for (int32 i = 0; i < n; ++i) {
						const float64 t0 = NkChrono::Now().seconds;
						camera->Open({});
						while (NkChrono::Now().seconds - t0 < 10.0 && (camera->GetState() == NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING ||
																	   camera->GetState() == NkPhotoCameraState::NK_PHOTO_CAMERA_OPENING)) {
							camera->Update();
							NkChrono::SleepMilliseconds(5);
						}
						vues += camera->GetState() == NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE ? 1 : 0;
						camera->Close();
						const float64 d = NkChrono::Now().seconds - t0;
						pire = d > pire ? d : pire;
					}
					Dire(NkFormat("cycles {0} : {1} avec image, le plus long {2} ms", n, vues, int32(pire * 1000.0)));
				}
				else if (c == "quitter")
					fini = true;
				else
					Dire(NkString("commande inconnue : ") + c);
			}

			void LireCommandes() {
				const NkString chemin = dossier + "/essai.cmd";
				if (!NkFile::Exists(chemin.CStr()))
					return;
				const NkString texte = NkFile::ReadAllText(chemin.CStr());
				NkFile::Delete(chemin.CStr());
				NkVector<NkString> mots;
				NkString mot;
				for (usize i = 0; i <= texte.Size(); ++i) {
					const char c = i < texte.Size() ? texte[i] : '\n';
					if (c != ' ' && c != '\n' && c != '\r') {
						mot.Append(c);
						continue;
					}
					if (!mot.Empty())
						mots.PushBack(mot);
					mot.Clear();
					if (c == '\n' && !mots.Empty()) {
						Commande(mots);
						mots.Clear();
					}
				}
			}

			void Suivre() {
				choix.Update();
				if (choix.GetState() != dernierChoix) {
					dernierChoix = choix.GetState();
					if (dernierChoix == NkPhotoPickState::NK_PHOTO_PICK_CHOSEN) {
						NkPhotoPickResult r;
						choix.TakeResult(r);
						dernierChoix = choix.GetState();
						for (const NkString &f : r.files) {
							NkImage image;
							const bool lue = image.Load(f.CStr(), 4) && image.IsValid();
							Dire(NkFormat("choisie {0} {1}x{2} {3} coins {4}", r.slot, lue ? image.Width() : 0, lue ? image.Height() : 0, f,
										  lue ? Coins(image) : NkString()));
						}
						for (const NkString &f : r.originals)
							Dire(NkFormat("origine {0} {1} octets", f, NkFile::GetFileSize(f.CStr())));
						if (r.damaged)
							Dire(NkFormat("abimee {0} lignes sur {1}", r.rowsRead, r.rowsTotal));
					}
					else if (dernierChoix == NkPhotoPickState::NK_PHOTO_PICK_CANCELLED)
						Dire("choix annule");
					else if (dernierChoix == NkPhotoPickState::NK_PHOTO_PICK_REFUSED)
						Dire(NkFormat("choix refuse : {0}, abimee {1}, {2} lignes sur {3}", NkPhotoErrorToken(choix.GetError()),
									  choix.GetRefusedInfo().damaged ? "oui" : "non", choix.GetRefusedInfo().rowsRead,
									  choix.GetRefusedInfo().rowsTotal));
				}
				const uint64 avant = camera->GetPreviewVersion();
				camera->Update();
				images += camera->GetPreviewVersion() != avant ? 1 : 0;
				const uint32 etat = uint32(camera->GetState());
				if (etat != dernierEtat) {
					dernierEtat = etat;
					Dire(NkFormat("camera {0} {1} {2}x{3} {4}", kEtats[etat], NkPhotoCameraErrorToken(camera->GetError()),
								  camera->GetPreview().Width(), camera->GetPreview().Height(), camera->GetErrorDetail()));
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

	Essai essai;
	essai.dossier = essai.choix.GetFolder();
	if (essai.dossier.Empty())
		essai.dossier = "nk_photo_essai";
	if (!NkDirectory::Exists(essai.dossier.CStr()))
		NkDirectory::CreateRecursive(essai.dossier.CStr());
	essai.choix.SetFolder(essai.dossier);
	essai.Dire(NkFormat("depart selecteur {0} dossier {1}", NkPhotoPicker::IsAvailable() ? "oui" : "non", essai.dossier));
	if (essai.choix.Recover("photo"))
		essai.Dire("choix repris du lancement precedent");

	NkEventSystem &ev = NkEvents();
	ev.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) { window.Close(); });
	ev.AddEventCallback<NkTouchBeginEvent>([&](NkTouchBeginEvent *e) {
		if (e->GetNumTouches() > 0)
			essai.Toucher(e->GetTouch(0).clientY, window.GetSize().y);
	});
	while (window.IsOpen() && !essai.fini) {
		ev.PollEvents();
		essai.LireCommandes();
		essai.Suivre();
		NkChrono::SleepMilliseconds(15);
	}
	essai.camera->Close();
	essai.Dire("fin");
	return 0;
}
