// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
/**
 * NkHarmonyPhoto.ts
 * Choisir une image avec le sélecteur du système, et demander la caméra : ce que seul ArkTS sait faire.
 *
 * Le sélecteur ne demande AUCUNE permission : le joueur ne donne que l'image qu'il touche, jamais sa galerie. L'image
 * est décodée par le système (HEIC compris quand il le lit), redressée, réduite, puis écrite comme un PNG NEUF dans le
 * dossier privé : ni position GPS, ni date, ni modèle de téléphone ne suivent.
 *
 * La réponse est un petit fichier, <dossier>/<nom>.choix, écrit d'un coup (même forme que NkPhotoChoix.java) :
 *   NKPHOTO 1
 *   etat=choisie | annulee | refusee
 *   raison=<jeton de NkPhotoErrorToken>      (refus seulement)
 *   image=<chemin>                           (une ligne par image)
 *
 * Le natif (NKCamera, NkHarmonyPhotoBridge.cpp) reçoit les deux fonctions par nkPhotoInstaller. Une application qui
 * n'utilise pas NKCamera ne l'exporte pas : rien n'est posé, rien ne casse.
 */

import { abilityAccessCtrl, common, Permissions } from '@kit.AbilityKit';
import { fileIo } from '@kit.CoreFileKit';
import { image } from '@kit.ImageKit';
import { photoAccessHelper } from '@kit.MediaLibraryKit';

const PIXELS_MAX = 400 * 1000000; // au-delà, ce n'est plus une photo
const POIDS_MAX = 64 * 1024 * 1024; // celui de NkPhotoImportOptions::maxSourceBytes
const CAMERA: Permissions = 'ohos.permission.CAMERA';

// Les valeurs de NkCameraPermission (NkCameraTypes.h).
const ACCORDEE = 0;
const JAMAIS_DEMANDEE = 1;
const REFUSEE = 3;
const REFUSEE_POUR_DE_BON = 4;

// Les noms que le système donne aux huit orientations EXIF.
const ORIENTATIONS: string[] = ['top-left', 'top-right', 'bottom-right', 'bottom-left',
    'left-top', 'right-top', 'right-bottom', 'left-bottom'];

/** Un refus qui a un nom : un jeton de NkPhotoErrorToken. */
class Refus extends Error {
    constructor(readonly jeton: string, detail: string) {
        super(jeton + ' : ' + detail);
    }
}

/** Nomme `jeton` ce qui échoue dans `f`. */
async function nommer<T>(jeton: string, f: () => Promise<T>): Promise<T> {
    try {
        return await f();
    } catch (e) {
        throw new Refus(jeton, JSON.stringify(e));
    }
}

export class NkHarmonyPhoto {
    private static permission = JAMAIS_DEMANDEE;
    private static demandeEnCours = false;

    /** Au démarrage et à chaque retour devant : le joueur a pu changer la permission dans les réglages. */
    static relire(context: common.UIAbilityContext, natif: Record<string, Function>): void {
        if (NkHarmonyPhoto.demandeEnCours) {
            return;
        }
        try {
            const accordee = abilityAccessCtrl.createAtManager()
                .checkAccessTokenSync(context.applicationInfo.accessTokenId, CAMERA)
                === abilityAccessCtrl.GrantStatus.PERMISSION_GRANTED;
            if (accordee) {
                NkHarmonyPhoto.permission = ACCORDEE;
            } else if (NkHarmonyPhoto.permission === ACCORDEE) {
                NkHarmonyPhoto.permission = REFUSEE;
            }
        } catch (e) {
            console.error('[NkPhoto] permission illisible : ' + JSON.stringify(e));
        }
        natif.nkPhotoPermission?.(NkHarmonyPhoto.permission);
    }

    /** À appeler au démarrage, avant que le jeu ne pose une question. */
    static installer(context: common.UIAbilityContext, natif: Record<string, Function>): void {
        NkHarmonyPhoto.relire(context, natif);
        natif.nkPhotoInstaller?.(context.filesDir,
            (dossier: string, nom: string, grandCote: number, combien: number) => {
                NkHarmonyPhoto.choisir(dossier, nom, grandCote, combien);
            },
            () => {
                NkHarmonyPhoto.demanderCamera(context, natif);
            });
    }

    private static async demanderCamera(context: common.UIAbilityContext, natif: Record<string, Function>): Promise<void> {
        let etat = REFUSEE;
        NkHarmonyPhoto.demandeEnCours = true;
        try {
            const r = await abilityAccessCtrl.createAtManager().requestPermissionsFromUser(context, [CAMERA]);
            if (r.authResults[0] === 0) {
                etat = ACCORDEE;
            } else if (r.dialogShownResults && r.dialogShownResults[0] === false) {
                // Le système n'a rien montré : il ne reposera plus la question, seuls les réglages la rendent.
                etat = REFUSEE_POUR_DE_BON;
            }
        } catch (e) {
            console.error('[NkPhoto] permission : ' + JSON.stringify(e));
        }
        NkHarmonyPhoto.demandeEnCours = false;
        NkHarmonyPhoto.permission = etat;
        natif.nkPhotoPermission?.(etat);
    }

    private static async choisir(dossier: string, nom: string, grandCote: number, combien: number): Promise<void> {
        let corps = 'etat=annulee\n';
        try {
            const options = new photoAccessHelper.PhotoSelectOptions();
            options.MIMEType = photoAccessHelper.PhotoViewMIMETypes.IMAGE_TYPE;
            options.maxSelectNumber = combien;
            const choix = await nommer('sans_selecteur', () => new photoAccessHelper.PhotoViewPicker().select(options));
            if (choix.photoUris.length > 0) {
                corps = await NkHarmonyPhoto.importerTout(choix.photoUris, dossier, nom, grandCote);
            }
        } catch (e) {
            console.error('[NkPhoto] selecteur : ' + e);
            corps = 'etat=refusee\nraison=' + (e instanceof Refus ? e.jeton : 'illisible') + '\n';
        }
        NkHarmonyPhoto.ecrire(dossier, nom, corps);
    }

    private static async importerTout(uris: string[], dossier: string, nom: string, grandCote: number): Promise<string> {
        let corps = 'etat=choisie\n';
        let gardees = 0;
        let raison = 'illisible';
        const marque = Date.now();
        // Les corrections sont un CHOIX du créateur (décision de Rodolf, 15/12/2026). Quand sa demande n'est pas celle
        // par défaut, NkPhotoPicker::Open() la pose à côté : l'original est alors recopié tel quel, et c'est le C++, le
        // même que sur ordinateur, qui redresse, réduit ou garde. L'image tirée par le système reste écrite : elle sert
        // pour HEIC et AVIF, que lui seul sait lire.
        const recopier = fileIo.accessSync(dossier + '/' + nom + '.demande');
        let originaux = '';
        for (let i = 0; i < uris.length; i++) {
            const base = dossier + '/' + nom + '@' + (marque + i);
            const cible = base + '.png';
            let abimee = false;
            try {
                await NkHarmonyPhoto.importer(uris[i], cible, grandCote);
                corps += 'image=' + cible + '\n';
                gardees++;
            } catch (e) {
                console.error('[NkPhoto] image refusee : ' + e);
                raison = e instanceof Refus ? e.jeton : 'abimee';
                abimee = raison === 'abimee';
                NkHarmonyPhoto.effacer(cible);
            }
            // Abîmée : le système ne dit pas combien de lignes se lisaient. Le C++ le dira, et refusera de même.
            if ((recopier || abimee) && NkHarmonyPhoto.copier(uris[i], base + '.brute')) {
                originaux += 'brute=' + base + '.brute\n';
            }
        }
        return (gardees > 0 ? corps : 'etat=refusee\nraison=' + raison + '\n') + originaux;
    }

    /** Recopie l'original octet pour octet dans le dossier privé. Au-delà de POIDS_MAX, rien n'est gardé. */
    private static copier(uri: string, cible: string): boolean {
        let entree: fileIo.File | undefined;
        try {
            entree = fileIo.openSync(uri, fileIo.OpenMode.READ_ONLY);
            if (fileIo.statSync(entree.fd).size > POIDS_MAX) {
                return false;
            }
            fileIo.copyFileSync(entree.fd, cible);
            return true;
        } catch (e) {
            console.warn('[NkPhoto] copie de l\'original : ' + JSON.stringify(e));
            NkHarmonyPhoto.effacer(cible);
            return false;
        } finally {
            if (entree) {
                fileIo.closeSync(entree);
            }
        }
    }

    /** Décode, redresse, réduit et réécrit UNE image. Lève un Refus nommé. */
    private static async importer(uri: string, cible: string, grandCote: number): Promise<void> {
        const entree = await nommer('illisible', () => fileIo.open(uri, fileIo.OpenMode.READ_ONLY));
        let source: image.ImageSource | undefined;
        let pixels: image.PixelMap | undefined;
        try {
            source = image.createImageSource(entree.fd);
            const lue = source;
            if (!lue) {
                throw new Refus('pas_une_image', 'source');
            }
            const taille = (await nommer('pas_une_image', () => lue.getImageInfo(0))).size;
            if (taille.width <= 0 || taille.height <= 0) {
                throw new Refus('pas_une_image', 'taille');
            }
            if (taille.width * taille.height > PIXELS_MAX) {
                throw new Refus('trop_grande', taille.width + ' x ' + taille.height);
            }
            const orientation = await NkHarmonyPhoto.orientation(lue);
            const options: image.DecodingOptions = { desiredPixelFormat: image.PixelMapFormat.RGBA_8888, editable: true };
            const cote = Math.max(taille.width, taille.height);
            if (grandCote > 0 && cote > grandCote) {
                options.desiredSize = {
                    width: Math.max(1, Math.round(taille.width * grandCote / cote)),
                    height: Math.max(1, Math.round(taille.height * grandCote / cote))
                };
            }
            const carte = await nommer('abimee', () => lue.createPixelMap(options));
            pixels = carte;
            await nommer('abimee', () => NkHarmonyPhoto.redresser(carte, orientation));
            await nommer('ecriture', () => NkHarmonyPhoto.empaqueter(carte, cible));
        } finally {
            pixels?.release();
            source?.release();
            fileIo.closeSync(entree);
        }
    }

    private static async orientation(source: image.ImageSource): Promise<number> {
        try {
            const texte = (await source.getImageProperty(image.PropertyKey.ORIENTATION)).trim().toLowerCase();
            const rang = ORIENTATIONS.indexOf(texte);
            const valeur = rang >= 0 ? rang + 1 : parseInt(texte);
            return valeur >= 1 && valeur <= 8 ? valeur : 1;
        } catch (_) {
            return 1; // pas d'étiquette : l'image est déjà droite
        }
    }

    private static async redresser(carte: image.PixelMap, orientation: number): Promise<void> {
        // 5 à 8 : un quart de tour vers la droite, puis le miroir qui manque. 8 est le quart de tour vers la gauche.
        if (orientation >= 5) {
            await carte.rotate(orientation === 8 ? 270 : 90);
        } else if (orientation === 3) {
            await carte.rotate(180);
        }
        if (orientation === 2 || orientation === 5) {
            await carte.flip(true, false);
        } else if (orientation === 4 || orientation === 7) {
            await carte.flip(false, true);
        }
    }

    private static async empaqueter(carte: image.PixelMap, cible: string): Promise<void> {
        const presse = image.createImagePacker();
        let png: ArrayBuffer;
        try {
            png = await presse.packing(carte, { format: 'image/png', quality: 100 });
        } finally {
            presse.release();
        }
        // (15/12/2026, vu sur l'émulateur) Le système garde l'EXIF de la source dans l'image décodée et le réécrit dans
        // le PNG : le lieu de la photo partait avec elle. Seuls les blocs qui font l'image sont écrits.
        const propre = NkHarmonyPhoto.sansMetadonnees(png);
        const sortie = await fileIo.open(cible, fileIo.OpenMode.CREATE | fileIo.OpenMode.TRUNC | fileIo.OpenMode.READ_WRITE);
        try {
            fileIo.writeSync(sortie.fd, propre);
        } finally {
            fileIo.closeSync(sortie);
        }
    }

    /** Le PNG réduit à ses blocs d'image : en-tête, palette, transparence, données, fin. */
    private static sansMetadonnees(png: ArrayBuffer): ArrayBuffer {
        const lu = new Uint8Array(png);
        const vue = new DataView(png);
        const ecrit = new Uint8Array(png.byteLength);
        ecrit.set(lu.subarray(0, 8));
        let taille = 8;
        for (let pos = 8; pos + 12 <= lu.length;) {
            const bloc = vue.getUint32(pos) + 12;
            const type = String.fromCharCode(lu[pos + 4], lu[pos + 5], lu[pos + 6], lu[pos + 7]);
            if (pos + bloc > lu.length) {
                throw new Error('png du systeme incomplet');
            }
            if (['IHDR', 'PLTE', 'tRNS', 'IDAT', 'IEND'].indexOf(type) >= 0) {
                ecrit.set(lu.subarray(pos, pos + bloc), taille);
                taille += bloc;
            }
            pos += bloc;
        }
        return ecrit.buffer.slice(0, taille);
    }

    private static effacer(chemin: string): void {
        try {
            fileIo.unlinkSync(chemin);
        } catch (_) {
            // elle n'avait pas été créée
        }
    }

    /** D'un coup : le natif ne lit jamais une réponse à moitié écrite. */
    private static ecrire(dossier: string, nom: string, corps: string): void {
        const definitif = dossier + '/' + nom + '.choix';
        try {
            if (!fileIo.accessSync(dossier)) {
                fileIo.mkdirSync(dossier, true);
            }
            const f = fileIo.openSync(definitif + '.tmp',
                fileIo.OpenMode.CREATE | fileIo.OpenMode.TRUNC | fileIo.OpenMode.READ_WRITE);
            try {
                fileIo.writeSync(f.fd, 'NKPHOTO 1\n' + corps);
            } finally {
                fileIo.closeSync(f);
            }
            fileIo.renameSync(definitif + '.tmp', definitif);
        } catch (e) {
            console.error('[NkPhoto] reponse non ecrite : ' + JSON.stringify(e));
        }
    }
}
