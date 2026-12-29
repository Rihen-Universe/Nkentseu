---
titre: Migration de NKGuiInteractTest : anciens et nouveaux noms
resume: Les anciens noms de NKGuiInteractTest et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkguiinteracttest
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `Fichier` | `File` | structure |
| `ObsFrappe` | `ObsTyping` | structure |
| `Recepteur` | `Receiver` | structure |
| `ArmerFocus` | `ArmFocus` | fonction |
| `BoiteCouleur` | `ColorBox` | fonction |
| `CasBandeFixe` | `CaseFixedBand` | fonction |
| `CasBarreMenus` | `CaseMenuBar` | fonction |
| `CasConteneursFreres` | `CaseSiblingContainers` | fonction |
| `CasCourbe` | `CaseCurve` | fonction |
| `CasDefilementFondMouvant` | `CaseScrollMovingBackground` | fonction |
| `CasDockable` | `CaseDockable` | fonction |
| `CasFocusPanneau` | `CasePanelFocus` | fonction |
| `CasHoteDansMenu` | `CaseHostInMenu` | fonction |
| `CasMenuContextuel` | `CaseContextMenu` | fonction |
| `CasOngletsVerticaux` | `CaseVerticalTabs` | fonction |
| `CasPastillesOnglets` | `CaseTabBadges` | fonction |
| `CasPlateformes` | `CasePlatforms` | fonction |
| `CasQuatreConteneurs` | `CaseFourContainers` | fonction |
| `CasQuatreConteneursDePlus` | `CaseFourMoreContainers` | fonction |
| `CasRacineNommee` | `CaseNamedRoot` | fonction |
| `CasTableRappels` | `CaseCallbackTable` | fonction |
| `ComptePixelsAutres` | `CountOtherPixels` | fonction |
| `ComptePixelsCouleur` | `CountColorPixels` | fonction |
| `ComptePixelsPeints` | `CountPaintedPixels` | fonction |
| `ComptePlusProchesDe` | `CountClosestTo` | fonction |
| `EcrirePng` | `WritePng` | fonction |
| `Empaquete` | `Pack` | fonction |
| `Empreinte` | `Fingerprint` | fonction |
| `FocusApresClicBarreTitre` | `FocusAfterTitleBarClick` | fonction |
| `FocusApresClicDroit` | `FocusAfterRightClick` | fonction |
| `FocusApresClicSousModale` | `FocusAfterClickUnderModal` | fonction |
| `FocusApresClicVide` | `FocusAfterEmptyClick` | fonction |
| `FocusApresSurface50` | `FocusAfterSurface50` | fonction |
| `FocusObsFrappe` | `FocusObsTyping` | fonction |
| `Joindre` | `Join` | fonction |
| `Liberer` | `Release` | fonction |
| `Lire` | `Read` | fonction |
| `MemeMot` | `SameWord` | fonction |
| `NkcbmCompterDansLePuits` | `NkcbmCountInWell` | fonction |
| `NkcbmMesurerBande` | `NkcbmMeasureBand` | fonction |
| `NkDefinirVariable` | `NkDefineVariable` | fonction |
| `NomFocus` | `FocusName` | fonction |
| `SurCallback` | `OnCallback` | fonction |
| `Scene::ImageRacine` | `Scene::RootImage` | méthode |
| `Scene::PoserEtStabiliser` | `Scene::PlaceAndSettle` | méthode |
| `Scene::RectTout` | `Scene::WholeRect` | méthode |
| `Fichier::taille` | `File::size` | champ |
| `ObsAB::apresA` | `ObsAB::afterA` | champ |
| `ObsAB::apresB` | `ObsAB::afterB` | champ |
| `ObsAB::clavierAApresA` | `ObsAB::keyboardAAfterA` | champ |
| `ObsAB::clavierAApresB` | `ObsAB::keyboardAAfterB` | champ |
| `ObsAB::clavierBApresA` | `ObsAB::keyboardBAfterA` | champ |
| `ObsAB::clavierBApresB` | `ObsAB::keyboardBAfterB` | champ |
| `ObsFrappe::champDansAClavierA` | `ObsTyping::fieldInAKeyboardA` | champ |
| `ObsFrappe::champDansAClavierB` | `ObsTyping::fieldInAKeyboardB` | champ |
| `ObsFrappe::champDansAFocus` | `ObsTyping::fieldInAFocus` | champ |
| `ObsFrappe::champHorsClavierA` | `ObsTyping::fieldOutsideKeyboardA` | champ |
| `ObsFrappe::champHorsFocusA` | `ObsTyping::fieldOutsideFocusA` | champ |
| `ObsFrappe::kitAClavierA` | `ObsTyping::kitAKeyboardA` | champ |
| `ObsFrappe::kitBFini` | `ObsTyping::kitBDone` | champ |
| `ObsFrappe::kitHorsClavierA` | `ObsTyping::kitOutsideKeyboardA` | champ |
| `ObsMenu::apresItem` | `ObsMenu::afterItem` | champ |
| `ObsMenu::apresRelache` | `ObsMenu::afterRelease` | champ |
| `ObsMenu::apresTitre` | `ObsMenu::afterTitle` | champ |
| `ObsMenu::clavierBMenuFerme` | `ObsMenu::keyboardBMenuClosed` | champ |
| `ObsMenu::clavierBMenuOuvert` | `ObsMenu::keyboardBMenuOpen` | champ |
| `ObsMenu::itemSurA` | `ObsMenu::itemOverA` | champ |
| `ObsMenu::ouvert` | `ObsMenu::open` | champ |
| `Recepteur::appels` | `Receiver::calls` | champ |
| `Recepteur::dernierArg` | `Receiver::lastArg` | champ |
| `Recepteur::dernierArgEstJeton` | `Receiver::lastArgIsToken` | champ |
| `Recepteur::dernierNbArgs` | `Receiver::lastArgCount` | champ |
| `Recepteur::dernierNom` | `Receiver::lastName` | champ |
| `Scene::etat` | `Scene::state` | champ |
| `SceneFocus::champA` | `SceneFocus::fieldA` | champ |
| `SceneFocus::champARect` | `SceneFocus::fieldARect` | champ |
| `SceneFocus::champDansA` | `SceneFocus::fieldInA` | champ |
| `SceneFocus::clavierA` | `SceneFocus::keyboardA` | champ |
| `SceneFocus::clavierB` | `SceneFocus::keyboardB` | champ |
| `SceneFocus::frappeKitA` | `SceneFocus::kitTypingA` | champ |
| `SceneFocus::frappeKitB` | `SceneFocus::kitTypingB` | champ |
| `SceneFocus::frappeKitHors` | `SceneFocus::kitTypingOutside` | champ |
| `SceneFocus::menuOuvert` | `SceneFocus::menuOpen` | champ |
| `g_focusExterne` | `g_externalFocus` | variable |
| `gRefSansBande` | `gRefWithoutBand` | variable |
| `kFond` | `kBackground` | variable |
| `kNkcbmPuits` | `kNkcbmWell` | variable |
| `NKCBM_DIX_MENUS` | `NKCBM_TEN_MENUS` | macro |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Applications/NKGuiInteractTest/src/CasBandeFixe.h` | `Applications/NKGuiInteractTest/src/CaseFixedBand.h` |
| `Applications/NKGuiInteractTest/src/CasBarreMenus.h` | `Applications/NKGuiInteractTest/src/CaseMenuBar.h` |
| `Applications/NKGuiInteractTest/src/CasDefilementFondMouvant.h` | `Applications/NKGuiInteractTest/src/CaseScrollMovingBackground.h` |
| `Applications/NKGuiInteractTest/src/CasFocusPanneau.h` | `Applications/NKGuiInteractTest/src/CasePanelFocus.h` |
| `Applications/NKGuiInteractTest/src/CasHoteDansMenu.h` | `Applications/NKGuiInteractTest/src/CaseHostInMenu.h` |
| `Applications/NKGuiInteractTest/src/CasOngletsVerticaux.h` | `Applications/NKGuiInteractTest/src/CaseVerticalTabs.h` |
| `Applications/NKGuiInteractTest/src/CasPastillesOnglets.h` | `Applications/NKGuiInteractTest/src/CaseTabBadges.h` |
