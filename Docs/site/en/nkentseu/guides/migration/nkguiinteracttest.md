---
titre: Migrating NKGuiInteractTest: former and new names
resume: The former names of NKGuiInteractTest and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nkguiinteracttest
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `Fichier` | `File` | struct |
| `ObsFrappe` | `ObsTyping` | struct |
| `Recepteur` | `Receiver` | struct |
| `ArmerFocus` | `ArmFocus` | function |
| `BoiteCouleur` | `ColorBox` | function |
| `CasBandeFixe` | `CaseFixedBand` | function |
| `CasBarreMenus` | `CaseMenuBar` | function |
| `CasConteneursFreres` | `CaseSiblingContainers` | function |
| `CasCourbe` | `CaseCurve` | function |
| `CasDefilementFondMouvant` | `CaseScrollMovingBackground` | function |
| `CasDockable` | `CaseDockable` | function |
| `CasFocusPanneau` | `CasePanelFocus` | function |
| `CasHoteDansMenu` | `CaseHostInMenu` | function |
| `CasMenuContextuel` | `CaseContextMenu` | function |
| `CasOngletsVerticaux` | `CaseVerticalTabs` | function |
| `CasPastillesOnglets` | `CaseTabBadges` | function |
| `CasPlateformes` | `CasePlatforms` | function |
| `CasQuatreConteneurs` | `CaseFourContainers` | function |
| `CasQuatreConteneursDePlus` | `CaseFourMoreContainers` | function |
| `CasRacineNommee` | `CaseNamedRoot` | function |
| `CasTableRappels` | `CaseCallbackTable` | function |
| `ComptePixelsAutres` | `CountOtherPixels` | function |
| `ComptePixelsCouleur` | `CountColorPixels` | function |
| `ComptePixelsPeints` | `CountPaintedPixels` | function |
| `ComptePlusProchesDe` | `CountClosestTo` | function |
| `EcrirePng` | `WritePng` | function |
| `Empaquete` | `Pack` | function |
| `Empreinte` | `Fingerprint` | function |
| `FocusApresClicBarreTitre` | `FocusAfterTitleBarClick` | function |
| `FocusApresClicDroit` | `FocusAfterRightClick` | function |
| `FocusApresClicSousModale` | `FocusAfterClickUnderModal` | function |
| `FocusApresClicVide` | `FocusAfterEmptyClick` | function |
| `FocusApresSurface50` | `FocusAfterSurface50` | function |
| `FocusObsFrappe` | `FocusObsTyping` | function |
| `Joindre` | `Join` | function |
| `Liberer` | `Release` | function |
| `Lire` | `Read` | function |
| `MemeMot` | `SameWord` | function |
| `NkcbmCompterDansLePuits` | `NkcbmCountInWell` | function |
| `NkcbmMesurerBande` | `NkcbmMeasureBand` | function |
| `NkDefinirVariable` | `NkDefineVariable` | function |
| `NomFocus` | `FocusName` | function |
| `SurCallback` | `OnCallback` | function |
| `Scene::ImageRacine` | `Scene::RootImage` | method |
| `Scene::PoserEtStabiliser` | `Scene::PlaceAndSettle` | method |
| `Scene::RectTout` | `Scene::WholeRect` | method |
| `Fichier::taille` | `File::size` | field |
| `ObsAB::apresA` | `ObsAB::afterA` | field |
| `ObsAB::apresB` | `ObsAB::afterB` | field |
| `ObsAB::clavierAApresA` | `ObsAB::keyboardAAfterA` | field |
| `ObsAB::clavierAApresB` | `ObsAB::keyboardAAfterB` | field |
| `ObsAB::clavierBApresA` | `ObsAB::keyboardBAfterA` | field |
| `ObsAB::clavierBApresB` | `ObsAB::keyboardBAfterB` | field |
| `ObsFrappe::champDansAClavierA` | `ObsTyping::fieldInAKeyboardA` | field |
| `ObsFrappe::champDansAClavierB` | `ObsTyping::fieldInAKeyboardB` | field |
| `ObsFrappe::champDansAFocus` | `ObsTyping::fieldInAFocus` | field |
| `ObsFrappe::champHorsClavierA` | `ObsTyping::fieldOutsideKeyboardA` | field |
| `ObsFrappe::champHorsFocusA` | `ObsTyping::fieldOutsideFocusA` | field |
| `ObsFrappe::kitAClavierA` | `ObsTyping::kitAKeyboardA` | field |
| `ObsFrappe::kitBFini` | `ObsTyping::kitBDone` | field |
| `ObsFrappe::kitHorsClavierA` | `ObsTyping::kitOutsideKeyboardA` | field |
| `ObsMenu::apresItem` | `ObsMenu::afterItem` | field |
| `ObsMenu::apresRelache` | `ObsMenu::afterRelease` | field |
| `ObsMenu::apresTitre` | `ObsMenu::afterTitle` | field |
| `ObsMenu::clavierBMenuFerme` | `ObsMenu::keyboardBMenuClosed` | field |
| `ObsMenu::clavierBMenuOuvert` | `ObsMenu::keyboardBMenuOpen` | field |
| `ObsMenu::itemSurA` | `ObsMenu::itemOverA` | field |
| `ObsMenu::ouvert` | `ObsMenu::open` | field |
| `Recepteur::appels` | `Receiver::calls` | field |
| `Recepteur::dernierArg` | `Receiver::lastArg` | field |
| `Recepteur::dernierArgEstJeton` | `Receiver::lastArgIsToken` | field |
| `Recepteur::dernierNbArgs` | `Receiver::lastArgCount` | field |
| `Recepteur::dernierNom` | `Receiver::lastName` | field |
| `Scene::etat` | `Scene::state` | field |
| `SceneFocus::champA` | `SceneFocus::fieldA` | field |
| `SceneFocus::champARect` | `SceneFocus::fieldARect` | field |
| `SceneFocus::champDansA` | `SceneFocus::fieldInA` | field |
| `SceneFocus::clavierA` | `SceneFocus::keyboardA` | field |
| `SceneFocus::clavierB` | `SceneFocus::keyboardB` | field |
| `SceneFocus::frappeKitA` | `SceneFocus::kitTypingA` | field |
| `SceneFocus::frappeKitB` | `SceneFocus::kitTypingB` | field |
| `SceneFocus::frappeKitHors` | `SceneFocus::kitTypingOutside` | field |
| `SceneFocus::menuOuvert` | `SceneFocus::menuOpen` | field |
| `g_focusExterne` | `g_externalFocus` | variable |
| `gRefSansBande` | `gRefWithoutBand` | variable |
| `kFond` | `kBackground` | variable |
| `kNkcbmPuits` | `kNkcbmWell` | variable |
| `NKCBM_DIX_MENUS` | `NKCBM_TEN_MENUS` | macro |

## The renamed headers

| Former path | New path |
|---|---|
| `Applications/NKGuiInteractTest/src/CasBandeFixe.h` | `Applications/NKGuiInteractTest/src/CaseFixedBand.h` |
| `Applications/NKGuiInteractTest/src/CasBarreMenus.h` | `Applications/NKGuiInteractTest/src/CaseMenuBar.h` |
| `Applications/NKGuiInteractTest/src/CasDefilementFondMouvant.h` | `Applications/NKGuiInteractTest/src/CaseScrollMovingBackground.h` |
| `Applications/NKGuiInteractTest/src/CasFocusPanneau.h` | `Applications/NKGuiInteractTest/src/CasePanelFocus.h` |
| `Applications/NKGuiInteractTest/src/CasHoteDansMenu.h` | `Applications/NKGuiInteractTest/src/CaseHostInMenu.h` |
| `Applications/NKGuiInteractTest/src/CasOngletsVerticaux.h` | `Applications/NKGuiInteractTest/src/CaseVerticalTabs.h` |
| `Applications/NKGuiInteractTest/src/CasPastillesOnglets.h` | `Applications/NKGuiInteractTest/src/CaseTabBadges.h` |
