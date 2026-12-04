// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkMachineMono : la machine C# commune, par Mono CHARGÉ À L'EXÉCUTION (01/12/2026, scripts-communs-2).
//
// Rien n'est lié : la bibliothèque de Mono (mono-2.0-sgen.dll) est ouverte au premier script C#, et ses fonctions
// lues par leur nom. Sans Mono sur la machine, le langage est refusé en le disant (Prete() faux, l'erreur nomme
// le dossier cherché) ; tout le reste marche. Le dossier : NK_MONO_DOSSIER, sinon
// %LOCALAPPDATA%\Programs\Mono\Mono, sinon C:\Program Files\Mono.
//
// Le C# se compile DANS le processus, par le compilateur de Mono (mcs.exe, Mono.CSharp.CompilerCallableEntryPoint),
// en une bibliothèque rangée dans le cache (NK_SCRIPTS_CACHE, sinon %TEMP%\nkscripting) :
//   - PoserNatives ÉCRIT le module des natives en C# (une classe statique `Unkeny`, une méthode par native, la
//     classe de base `Unkeny.Script`) et le compile ;
//   - Charger compile le script contre ce module :
//
//       public class Porte : Unkeny.Script {
//           public void WhenEnteringZone(long other, bool selfIsZone) {
//               if (selfIsZone && Unkeny.NameIs(other, "Joueur")) {
//                   var porte = Unkeny.FindByName("Porte");
//                   var p = Unkeny.GetPosition(porte);
//                   Unkeny.Teleport(porte, Unkeny.Vec2(p.x, p.y + 2));
//                   Unkeny.Print("La porte s'ouvre");
//               }
//           }
//       }
//
// Une native rend une `NkScripting.Valeur` (genre, x, y, entite, texte) qui se convertit seule en double, float,
// long, int, bool ou string. Une méthode est trouvée par son NOM ; ses paramètres reçoivent les valeurs du moteur
// converties à leur type (long ou int : une entité ; bool ; float ou double ; string ; Valeur).
// Une méthode qui lève une exception : NK_ERREUR, le message dans DerniereErreur. Un seul fil.
// Windows seulement pour l'instant (ailleurs : refusé en le disant).
// (02/12/2026, csharp-mobile-web-2) ANDROID aussi : le Mono officiel de .NET 10 (libmonosgen-2.0.so, MIT), en
// INTERPRÉTEUR SEUL (MONO_AOT_MODE_INTERP_ONLY : aucun code des scripts n'est produit en jeu ; Mono fabrique seulement
// quelques trampolines). Il n'y a pas de compilateur sur le téléphone : chaque bibliothèque (le module des natives, chaque
// script) est COMPILÉE À L'AVANCE par l'export, sous Windows, et rangée sous le nom de son EMPREINTE
// (« Base_EMPREINTE.dll », voir NkMonoPoserSortiePrecompilee) ; le joueur Android écrit le même texte, calcule la même
// empreinte et charge ce fichier. Absent : le script est refusé en le nommant (« script C# non précompilé »).
// Les autres plateformes (iOS, web, Linux...) : refusé en le disant.
// Notre code : aucun std::, zéro avertissement.
// =============================================================================
#pragma once

#include "NKScripting/NkMachineScript.h"

namespace nkentseu {
	namespace scripting {

		/// La machine (NkCreerMachine(« cs »)). Jamais nulle : sans Mono, Prete() est faux.
		NkMachineScript *NkCreerMachineMono() noexcept;

		// ── (02/12/2026, scripts-communs-8) LIVRER Mono avec un jeu ──────────────────────────────────────────────────
		// Règle de Rodolf (02/12/2026) : « Un jeu exporté n'emporte Mono QUE s'il contient au moins un script C#, et la
		// construction le dit au Journal. » La raison : le poids (Mono installé : 612 Mo). Ce qui est livré est le
		// sous-ensemble MESURÉ le 02/12/2026 (19 Mo) : avec lui, un script C# se compile et se joue ; sans System,
		// System.Core et System.Xml, le compilateur mcs ne se lance pas ; sans mcs.exe, le C# est refusé. Il demande
		// aussi VCRUNTIME140.dll (le redistribuable de Visual C++ 2015+, présent sur la plupart des Windows, non livré).

		/// @brief Le dossier de Mono que ce processus prend AVANT tout autre (avant NK_MONO_DOSSIER) : un jeu qui livre
		/// son Mono (« mono/ » dans ses données) le nomme au chargement, avant son premier script C#.
		/// @param dossier le dossier qui contient bin\mono-2.0-sgen.dll ; nul ou vide : la recherche ordinaire.
		/// @note Sans effet après l'initialisation de Mono (une seule fois par processus).
		void NkMonoPoserDossier(const char *dossier) noexcept;

		/// @brief Le dossier de Mono de ce processus, par la recherche de la machine C# : le dossier posé
		/// (NkMonoPoserDossier), puis NK_MONO_DOSSIER, %LOCALAPPDATA%\Programs\Mono\Mono, C:\Program Files\Mono.
		/// @param dossier reçoit le dossier trouvé (ou le dernier essayé).
		/// @param taille la taille de `dossier`.
		/// @return faux si aucun Mono n'y est (bin\mono-2.0-sgen.dll absent), ou hors de Windows.
		bool NkMonoTrouverDossier(char *dossier, uint32 taille) noexcept;

		/// @brief Le nombre de fichiers du sous-ensemble de Mono qu'un jeu livre.
		uint32 NkMonoNombreFichiersLivres() noexcept;
		/// @brief Le i-ème fichier livré, relatif au dossier de Mono, séparé par « / » (« bin/mono-2.0-sgen.dll »...).
		/// @return nul si `i` dépasse.
		const char *NkMonoFichierLivre(uint32 i) noexcept;

		/// @brief Copie le sous-ensemble livré du Mono de cette machine (NkMonoTrouverDossier) dans `destination`,
		/// créée au besoin, avec la même arborescence (bin/, lib/mono/4.5/, etc/mono/).
		/// @param destination le dossier « mono » du jeu.
		/// @param octets (facultatif) reçoit la taille copiée.
		/// @param erreur (facultatif) reçoit la raison d'un échec.
		/// @param taille la taille de `erreur`.
		/// @return faux si Mono est introuvable ou si un fichier ne se copie pas (rien n'est alors promis du dossier).
		bool NkMonoLivrer(const char *destination, uint64 *octets, char *erreur, uint32 taille) noexcept;

		// ── (02/12/2026, csharp-mobile-web-2) LIVRER le C# à ANDROID ─────────────────────────────────────────────────────
		// Le dossier « mono » d'un jeu Android (dans ses données cuites, donc dans les assets de l'APK) :
		//   mono/android/<abi>/  libmonosgen-2.0.so, libSystem.Native.so, System.Private.CoreLib.dll, mscorlib.dll,
		//                        System.Runtime.dll (le Mono officiel de .NET 10.0.15, une copie par ABI : ils diffèrent) ;
		//   mono/scripts/        NkPont_EMPREINTE.dll et Base_EMPREINTE.dll, compilés à l'avance (NkMonoPoserSortiePrecompilee).
		// Au premier script C#, le joueur copie ce qu'il lui faut des assets vers son dossier interne
		// (/data/data/<paquet>/files/nkmono ; Mono lit des fichiers), ouvre libmonosgen-2.0.so (par son nom s'il est dans
		// lib/<abi>/ de l'APK, sinon la copie), puis charge les bibliothèques précompilées.

		/// @brief Range désormais chaque bibliothèque C# que la machine de CE processus compile (le module des natives,
		/// chaque script) dans `dossier`, sous le nom de son empreinte : « Base_EMPREINTE.dll », dont l'assemblage porte le
		/// même nom. L'empreinte (FNV-1a 64, 16 chiffres hexadécimaux) couvre le texte compilé ET le nom des
		/// bibliothèques qu'il référence (le module, les classes parentes) : un parent changé change l'empreinte de ses
		/// héritiers. Un fichier déjà là sous ce nom est repris tel quel (rien n'est recompilé). C'est la précompilation
		/// d'un export pour une cible sans compilateur (Android) : le joueur y écrit le même texte et cherche le même nom.
		/// @param dossier le dossier de sortie (« .../assets/mono/scripts »), créé au besoin ; nul ou vide : retour au
		/// cache ordinaire (noms au numéro du processus).
		/// @note Windows seulement (sur Android, la machine CHERCHE ces fichiers, elle n'en écrit pas). À poser AVANT la
		/// création de la machine qui doit précompiler (son module des natives se compile à sa création).
		void NkMonoPoserSortiePrecompilee(const char *dossier) noexcept;

		/// @brief (03/12/2026, csharp-mobile-web-4) Pose le dossier de Mono pour Android LIVRÉ AVEC L'ÉDITEUR (Rodolf,
		/// 03/12 : « oui ») : <dépôt>/Applications/UnkenyEditor/data/mono-android/10.0.15. Lu après NK_MONO_ANDROID_DOSSIER
		/// et avant %LOCALAPPDATA% (NkMonoTrouverDossierAndroid).
		/// @param dossier le dossier qui contient un dossier par ABI ; nul ou vide : plus de dossier posé.
		void NkMonoPoserDossierAndroid(const char *dossier) noexcept;

		/// @brief Le dossier de Mono pour Android de CETTE machine de construction : NK_MONO_ANDROID_DOSSIER (s'il est
		/// défini, il est SEUL lu : un banc s'en sert pour simuler un Mono absent), sinon le dossier de l'éditeur
		/// (NkMonoPoserDossierAndroid), sinon %LOCALAPPDATA%\Nkentseu\mono-android\10.0.15. Il contient un dossier par ABI
		/// (« x86_64 », « arm64-v8a ») avec les fichiers de NkMonoFichierAndroid.
		/// @param dossier reçoit le dossier trouvé (ou le dernier essayé).
		/// @param taille la taille de `dossier`.
		/// @return faux si aucune ABI n'y est complète (la présence seule : l'empreinte est vérifiée à la livraison).
		bool NkMonoTrouverDossierAndroid(char *dossier, uint32 taille) noexcept;

		/// @brief (03/12/2026, csharp-mobile-web-4) Copie `de` vers `vers` si leur EMPREINTE diffère (avant : la taille
		/// seule ; un Mono neuf de même taille n'était pas recopié). C'est la copie du joueur Android (les données du jeu
		/// vers son dossier interne, que Mono lit), écrite pour toutes les plateformes pour qu'un banc la prouve.
		/// `vers` est gardé si sa taille est celle de `de` ET si son carnet (`vers`.fnv, écrit après chaque copie réussie)
		/// porte l'empreinte voulue ; sinon `de` est relu, son empreinte vérifiée, puis recopié.
		/// @param attendue l'empreinte FNV-1a 64 du contenu connue d'avance (un fichier de Mono, par sa table) ; 0 : celle
		/// de `de`, calculée.
		/// @param raison (facultatif) reçoit la raison d'un refus (absent, empreinte fausse, écriture impossible).
		/// @param taille la taille de `raison`.
		/// @return faux si `de` est absent ou vide, si son contenu n'a pas l'empreinte attendue, ou si l'écriture échoue.
		bool NkMonoCopierSiEmpreinteDiffere(const char *de, const char *vers, uint64 attendue, char *raison,
											uint32 taille) noexcept;

		/// @brief L'empreinte FNV-1a 64 attendue d'un fichier de Mono pour Android (`abi`, `fichier`) de la version livrée
		/// (10.0.15), et sa taille. @return 0 si ce fichier n'est pas dans la table.
		uint64 NkMonoEmpreinteAndroid(const char *abi, const char *fichier, uint64 *octets) noexcept;

		/// @brief Le nombre de fichiers de Mono qu'un jeu Android emporte PAR ABI (5).
		uint32 NkMonoNombreFichiersAndroid() noexcept;
		/// @brief Le i-ème fichier de Mono emporté par ABI (« libmonosgen-2.0.so »...). @return nul si `i` dépasse.
		const char *NkMonoFichierAndroid(uint32 i) noexcept;

		/// @brief Copie le Mono pour Android de cette machine (NkMonoTrouverDossierAndroid) dans `destination`/android/<abi>/,
		/// pour chaque ABI demandée. (03/12/2026, csharp-mobile-web-4) Chaque fichier lu doit avoir la taille et
		/// l'empreinte de la table (NkMonoEmpreinteAndroid) : un Mono altéré ou d'une autre version est refusé en le
		/// nommant ; la licence (LICENSE.TXT) part avec lui.
		/// @param destination le dossier « mono » du jeu cuit.
		/// @param abis les ABI (« x86_64 », « arm64-v8a ») ; nul : les deux.
		/// @param nombreAbis le nombre d'ABI de `abis`.
		/// @param octets (facultatif) reçoit la taille copiée.
		/// @param erreur (facultatif) reçoit la raison d'un échec (le fichier ou l'ABI qui manque).
		/// @param taille la taille de `erreur`.
		/// @return faux si un fichier manque ou ne se copie pas.
		bool NkMonoLivrerAndroid(const char *destination, const char *const *abis, uint32 nombreAbis, uint64 *octets,
								 char *erreur, uint32 taille) noexcept;

	} // namespace scripting
} // namespace nkentseu
