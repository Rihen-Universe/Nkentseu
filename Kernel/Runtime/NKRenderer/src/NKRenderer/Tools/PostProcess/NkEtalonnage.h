// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
/**
 * @file NkEtalonnage.h
 * @brief L'étalonnage des couleurs appliqué après le rendu : exposition, balance des blancs, contraste,
 *        saturation, lift gamma gain, courbes et table de couleurs .cube.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkEtalonnage.h — (02/12/2026, temps-reel-realiste-24 ; Rodolf : « gere bien un etalonnage des couleurs dans NKCraft,
// applique apres le rendu ») L'ETALONNAGE DES COULEURS, comme celui des studios d'archviz (le cadre de V-Ray, celui de
// Corona) : exposition, balance des blancs (temperature, teinte), contraste, saturation et vibrance, releve / gamma /
// gain (lift, gamma, gain), courbe de tons et courbes par canal, puis une table de couleurs .cube chargee.
//
// UNE SEULE LOI, DEUX CHEMINS. Tout l'etalonnage se CUIT dans une table 3D (NkEtalonnageCuire) indexee par la couleur
// LINEAIRE apres le tonemap (celle que lit la table de pp_tonemap, NkPostProcessStack::SetColorGradingLUT) ; le temps
// reel la lit sur la carte (filtrage trilineaire), le traceur final la lit sur le processeur (NkEtalonnageLireTable,
// la meme interpolation). Neutre par defaut : NkEtalonnage::EstNeutre() et rien n'est applique (le rendu reste au bit).
//
// L'ORDRE (une couleur lineaire c, dans [0, 1]) :
//   1. exposition  : c x 2^ev (lumiere lineaire)
//   2. balance     : rouge x (1 + 0,2 t), bleu x (1 - 0,2 t) (t : temperature, -1 froid a +1 chaud) ; vert x (1 - 0,2 m)
//                    (m : teinte, -1 vert a +1 magenta)
//   3. contraste   : par canal, en logarithme autour du gris moyen 0,18 : 0,18 (c / 0,18)^k (la loi de NkFinitionImage)
//   4. saturation  : autour de la luminance Rec. 709 ; la VIBRANCE ajoute a la saturation des couleurs ternes
//                    (s x (1 + v (1 - sat)), sat = (max - min) / max)
//   5. encodage sRGB, borne a [0, 1] : la suite agit sur les valeurs AFFICHEES, comme les outils des studios
//   6. releve, gain, gamma (par canal) : gain (x + releve (1 - x)), puis puissance 1 / gamma
//   7. la courbe maitresse, puis celle de chaque canal (Hermite monotone, Fritsch-Carlson ; 2 a 8 points)
//   8. la table .cube (entree affichee, trilineaire), melangee par lutForce
//   9. decodage sRGB : la table rend une couleur lineaire, comme elle l'a recue.
// Le vignettage existe deja dans la pile (NkPostConfig::vignette) et la brume de profondeur aussi (le brouillard de
// pbr.frag, le groupe « Brouillard » de NKCraft) : NKCraft les relie a cote. (02/12/2026, trr25) CORRECTION : le grain
// (NkPostConfig::filmGrain) n'est lu par AUCUNE passe, et la nettete de sortie (E1, PP_Nettete) ne tourne qu'avec
// l'agrandissement (NK_AGRANDIR_NETTETE) : ni l'un ni l'autre n'est encore un reglage de la scene.
// (03/12/2026, archviz-photos-30 ; Rodolf : « on part sur le ciel clair avec un etalonnage qui eclaircit les ombres » ;
// « je veux un style cinema hollywoodien ») LE STYLE CINEMA, chaque element reglable et coupable (0 : coupe ; tous a 0,
// le defaut, l'etalonnage d'avant AU BIT) : dans la table, 3b le releve des ombres (lumiere lineaire, par la luminance,
// en diaphragmes), puis apres l'encodage 5b l'epaule filmique des lumieres, 5c la courbe en S, 5d l'accord chaud-froid
// (ambre dans les lumieres et la peau, bleu-vert dans les ombres) ; AU PIXEL, hors table (NkEtalonnagePixelAppliquer) :
// la vignette, le grain (fixe par pixel : stable d'une image a l'autre) et le cadre large (bandes noires, 2,39:1).
// Le preregle « cinema » les pose ensemble ; NkEtalonnageLireTexte lit « <preregle> cle=valeur ... » (NK_ETALONNAGE).
// Banc : NkEtalonnageBanc (NKCraft : NK_REALISTE=banc_etalonnage) ; contre-epreuve NK_ETALONNAGE_MUTATION=1.
// Aucune fonction de la bibliotheque standard ; sans etat global : appelable de plusieurs fils.
// =============================================================================
#pragma once
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Un point de courbe de tons : l'entree x et la sortie y, dans [0, 1], en valeurs affichees (sRGB).
		struct NkCourbePoint {
				float32 x = 0.f;
				float32 y = 0.f;
		};

		/// @brief Une courbe de tons de 2 a 8 points (x croissants), interpolee en Hermite monotone (Fritsch-Carlson :
		/// une courbe qui monte ne redescend jamais entre deux points). n = 0 (le defaut) : l'identite.
		struct NkCourbeTons {
				uint32 n = 0;
				NkCourbePoint p[8];
				/// @brief Vrai si la courbe ne change rien (aucun point, ou tous sur la diagonale).
				bool EstIdentite() const;
				/// @brief La sortie de la courbe pour l'entree x (bornee a [0, 1]). Moins de 2 points : x.
				float32 Evaluer(float32 x) const;
		};

		/// @brief Une table de couleurs 3D lue d'un fichier .cube (Adobe / Resolve) : taille^3 entrees rgb, le rouge
		/// variant le plus vite. Le domaine (DOMAIN_MIN / DOMAIN_MAX) est ramene a [0, 1] a la lecture.
		struct NkTableCube {
				uint32 taille = 0;			  ///< 0 : aucune table
				NkVector<float32> rgb;		  ///< taille^3 x 3 reels
				float32 domaineMin[3] = {0.f, 0.f, 0.f};
				float32 domaineMax[3] = {1.f, 1.f, 1.f};
				/// @brief La couleur de la table pour une entree dans [0, 1] (trilineaire). Sans table : l'entree.
				void Lire(const float32 entree[3], float32 sortie[3]) const;
		};

		/// @brief Les reglages de l'etalonnage. Les valeurs par defaut sont NEUTRES (EstNeutre).
		struct NkEtalonnage {
				float32 exposition = 0.f;  ///< en diaphragmes (EV) : la couleur x 2^ev
				float32 temperature = 0.f; ///< -1 (froid, bleu) a +1 (chaud, rouge)
				float32 teinte = 0.f;	   ///< -1 (vert) a +1 (magenta)
				float32 contraste = 1.f;   ///< 1 : inchange ; > 1 plus contraste (autour du gris moyen 0,18)
				float32 saturation = 1.f;  ///< 0 : gris ; 1 : inchangee
				float32 vibrance = 0.f;	   ///< -1 a +1 : la saturation des couleurs ternes seulement
				/// (02/12/2026, trr25) les gains de la balance par canal, en lumiere LINEAIRE (une balance mesuree ; les
				/// gains de l'argile de NKCraft s'y composent), appliques avec la temperature et la teinte (etape 2).
				float32 balance[3] = {1.f, 1.f, 1.f};
				float32 releve[3] = {0.f, 0.f, 0.f}; ///< lift, par canal (les ombres)
				float32 gamma[3] = {1.f, 1.f, 1.f};	 ///< gamma, par canal (les tons moyens)
				float32 gain[3] = {1.f, 1.f, 1.f};	 ///< gain, par canal (les lumieres)
				NkCourbeTons courbe;				 ///< la courbe maitresse (les trois canaux)
				NkCourbeTons courbeCanal[3];		 ///< les courbes du rouge, du vert, du bleu
				float32 lutForce = 0.f;				 ///< 0 a 1 : le melange de la table .cube (si elle est chargee)

				// (03/12/2026, archviz-photos-30) LE STYLE CINEMA (voir l'en-tete) : 0 coupe l'element.
				/// le releve des ombres, en diaphragmes (0 a 1,9) : la couleur lineaire x 2^(ombres w), w = 1 sous
				/// ombresSeuil / 8 et 0 au-dessus de ombresSeuil (lisse en logarithme : la courbe monte toujours)
				float32 ombres = 0.f;
				float32 ombresSeuil = 0.3f; ///< la luminance lineaire ou le releve s'eteint
				/// 0 a 1 : l'epaule filmique (valeurs affichees, au-dessus de 0,7 : k + t / (1 + 3,33 e t) ; le blanc
				/// descend a 0,7 + 0,3 / (1 + e) ; pente 1 au genou)
				float32 epaule = 0.f;
				float32 courbeS = 0.f;	  ///< 0 a 1 : la courbe en S (valeurs affichees, pivot 0,5 : x + s (lisse(x) - x))
				float32 chaudFroid = 0.f; ///< 0 a 1 : ambre dans les lumieres et la peau, bleu-vert dans les ombres
				// AU PIXEL, hors table (NkEtalonnagePixelAppliquer ; le traceur final, et le grain et la vignette du temps reel)
				float32 grain = 0.f;	///< 0 a 1 : le grain de NkGrainFilm (fixe par pixel)
				float32 vignette = 0.f; ///< 0 a 1 : la couleur x (1 - vignette d^3), d = 1 au coin, 0 au centre
				float32 cadre = 0.f;	///< 0 : aucun ; sinon le rapport du cadre (2,39) : bandes noires en haut et en bas

				/// @brief Vrai si l'etalonnage ne change rien : il n'est alors PAS applique (le rendu reste au bit).
				/// @param table la table .cube chargee (nullptr : aucune) ; une table sans force ne compte pas.
				/// (archviz-photos-30) la COULEUR seule (la table) : grain, vignette et cadre sont jugés par PixelNeutre.
				bool EstNeutre(const NkTableCube *table = nullptr) const;
				/// @brief (archviz-photos-30) Vrai si ni grain, ni vignette, ni cadre.
				bool PixelNeutre() const;
		};

		/// @brief (03/12/2026, archviz-photos-30) LA FINITION AU PIXEL du traceur final (apres la table, avant le sRGB) :
		/// la vignette, puis le grain (NkGrainFilm, la loi d'avant), puis le cadre. Tout a 0 : rien n'est fait.
		struct NkEtalonnagePixel {
				float32 grain = 0.f;
				float32 vignette = 0.f;
				float32 cadre = 0.f;
				bool Actif() const {
					return grain > 0.f || vignette > 0.f || cadre > 1.f;
				}
		};

		/// @brief La finition au pixel (px, py) d'une image L x H ; c, couleur LINEAIRE dans [0, 1], remplacee. Avec le
		/// grain seul : exactement NkGrainFilm(px, py, grain, c) (au bit).
		void NkEtalonnagePixelAppliquer(const NkEtalonnagePixel &f, float32 px, float32 py, uint32 L, uint32 H, float32 c[3]);

		/// @brief La finition au pixel du TRACEUR FINAL : le grain (NkEtalonnageTraceurGrain), la vignette et le cadre
		/// poses par NkEtalonnageTraceurPoser. Une copie, sous le verrou.
		NkEtalonnagePixel NkEtalonnageTraceurPixel();

		/// @brief (03/12/2026, archviz-photos-30) Lit « <preregle> [cle=valeur ...] » (NK_ETALONNAGE, une ligne de liste) :
		/// le preregle, puis chaque cle le corrige. Cles : exposition, temperature, teinte, contraste, saturation,
		/// vibrance, ombres, ombres_seuil, epaule, courbe_s, chaud_froid, grain, vignette, cadre (0 : coupe).
		/// @return faux pour un preregle ou une cle inconnus, ou une valeur illisible : `e` est alors neutre.
		bool NkEtalonnageLireTexte(const char *texte, NkEtalonnage &e, char *erreur = nullptr, usize nErreur = 0);

		/// @brief La couleur etalonnee d'une couleur LINEAIRE (dans [0, 1] apres le tonemap), dans l'ordre de l'en-tete.
		/// @param e les reglages ; @param table la table .cube (nullptr : aucune) ; @param c la couleur, remplacee.
		void NkEtalonnerCouleur(const NkEtalonnage &e, const NkTableCube *table, float32 c[3]);

		/// @brief La taille des tables que cuisent NKCraft et le traceur final (33^3 : celle des fichiers .cube courants).
		static constexpr uint32 kNkEtalonnageTaille = 33u;
		/// (15/12/2026, A1-bis) « gamma » = cette valeur : la VRAIE courbe sRGB par morceaux (celle du traceur), pas une
		/// puissance. Positive et sous 10 : p0.y = gamma + 10 x code de courbe (NkPostProcessStack) la garde entiere.
		static constexpr float32 kNkGammaSortieSrgb = 9.f;

		/// @brief CUIT l'etalonnage dans une table 3D de `taille`^3 texels RGBA (reels) : la disposition qu'attendent
		/// pp_tonemap (uColorLUT) et NkEtalonnageLireTable (le rouge varie le plus vite).
		/// (02/12/2026, trr25) L'ENCODAGE DE LA TABLE. Le noeud i vaut v = i / (taille - 1) ; la couleur qu'il represente
		/// est x = v^2 si `indexRacine` (l'index est la racine carree de la couleur : quatre fois plus de noeuds dans les
		/// ombres), sinon x = v ; la couleur lue est encodee x = lineaire^(1 / gammaCouleur) (1 : lineaire). La table
		/// rend la couleur etalonnee DANS LE MEME ENCODAGE. Pour pp_tonemap : gammaCouleur =
		/// NkPostProcessStack::GammaCouleurLUT(), indexRacine vrai SEULEMENT si gammaCouleur vaut 1 (la racine d'une
		/// couleur deja encodee espace trop les noeuds des lumieres), la meme valeur a SetColorGradingLUTReels ; pour le
		/// traceur : 1, vrai.
		/// @param sortie au moins taille^3 x 4 reels ; @param taille 2 a 64.
		/// @param gammaCouleur l'encodage de la couleur lue et rendue (1 : lineaire ; <= 0 compte pour 1).
		/// @param indexRacine vrai : l'index est la racine carree de la couleur (encodee).
		/// @return faux si la taille est hors bornes ou la sortie nulle (rien n'est ecrit).
		bool NkEtalonnageCuire(const NkEtalonnage &e, const NkTableCube *table, uint32 taille, float32 *sortie,
							   float32 gammaCouleur = 1.f, bool indexRacine = false);

		/// @brief Lit une table cuite (NkEtalonnageCuire) en trilineaire, comme la carte : le chemin du traceur final.
		/// @param c la couleur (dans l'encodage de la cuisson), bornee a [0, 1], remplacee par la couleur etalonnee.
		/// @param indexRacine la meme valeur qu'a la cuisson (vrai : la table est lue a la racine carree de c).
		void NkEtalonnageLireTable(const float32 *table, uint32 taille, float32 c[3], bool indexRacine = false);

		/// @brief (02/12/2026, trr25) Pose l'etalonnage du TRACEUR FINAL (NkTraceurChemins : l'image ecrite, apres l'ACES,
		/// avant l'encodage sRGB). Neutre (et sans `forcer`) : la table est retiree, l'image du traceur reste au bit.
		/// Sinon une table de kNkEtalonnageTaille^3 (couleur lineaire, index racine) est cuite et gardee sous un verrou :
		/// appelable de n'importe quel fil, pendant qu'une image se finit en tache de fond (elle garde sa copie).
		/// @param forcer vrai : la table est posee meme neutre (le banc d'identite).
		void NkEtalonnageTraceurPoser(const NkEtalonnage &e, const NkTableCube *table, bool forcer = false);

		/// @brief Copie la table du traceur final (sous le verrou), pour une image. @return faux si aucune (neutre) :
		/// `taille` vaut alors 0 et la table n'est pas touchee.
		bool NkEtalonnageTraceurCopier(NkVector<float32> &table, uint32 &taille);

		/// @brief Lit un fichier .cube deja charge en memoire (TITLE, LUT_3D_SIZE, DOMAIN_MIN, DOMAIN_MAX, commentaires #).
		/// Un texte mal forme (taille absente ou hors 2..65, nombres manquants ou illisibles, valeurs en trop) est REFUSE :
		/// la table reste vide et `erreur` dit pourquoi.
		/// @param texte le contenu ; @param n sa longueur en octets ; @param table la table lue (videe d'abord).
		/// @param erreur un tampon pour le message (peut etre nul) ; @param nErreur sa taille.
		/// @return vrai si la table est lue entiere.
		bool NkTableCubeLire(const char *texte, usize n, NkTableCube &table, char *erreur = nullptr, usize nErreur = 0);

		/// @brief Les preregles nommes : « neutre », « archviz_chaude », « crepuscule », (archviz-photos-30) « cinema ».
		/// @return faux pour un nom inconnu (les reglages ne changent pas).
		bool NkEtalonnagePreregle(const char *nom, NkEtalonnage &e);

		/// @brief Le nom du preregle numero i (0 a NkEtalonnageNbPreregles() - 1), nullptr au-dela.
		const char *NkEtalonnageNomPreregle(uint32 i);
		/// @brief Le nombre de preregles nommes.
		uint32 NkEtalonnageNbPreregles();

		/// @brief (02/12/2026, trr26) Le bruit du grain au pixel (px, py) : triangulaire dans ]-1, 1[, fixe par pixel. Le
		/// hachage sans trigonometrie de Dave Hoskins (« hash without sine », idee reprise, reecrite) deux fois, au pixel
		/// et au pixel + (57, 113) : la meme valeur que pp_tonemap, aux arrondis des reels pres.
		/// @param px la colonne ; @param py la ligne (des entiers, en reels).
		float32 NkGrainBruit(float32 px, float32 py);

		/// @brief (02/12/2026, trr26) LE GRAIN DE FILM d'une couleur LINEAIRE (dans [0, 1] apres le tonemap et la table) :
		/// c x (1 + 0,25 force n (1 - l)), n = NkGrainBruit(px, py), l la luminance Rec. 709 bornee a [0, 1] (moins de
		/// grain dans les lumieres, le noir reste noir), bornee a 0 en bas. La loi de pp_tonemap (NkPostConfig::filmGrain)
		/// et du traceur final. force <= 0 : la couleur ne change pas (au bit).
		/// @param px la colonne ; @param py la ligne ; @param force 0 a 1 ; @param c la couleur, remplacee.
		void NkGrainFilm(float32 px, float32 py, float32 force, float32 c[3]);

		/// @brief (02/12/2026, trr26) La force du grain du TRACEUR FINAL (0 a 1 ; 0 : aucun, l'image au bit), lue par
		/// NkTraceurChemins a l'ecriture de l'image (apres la table, avant l'encodage sRGB). Atomique : de n'importe quel fil.
		void NkEtalonnageTraceurGrain(float32 force);
		/// @brief La force du grain du traceur final (NkEtalonnageTraceurGrain).
		float32 NkEtalonnageTraceurGrainForce();

		/// @brief Le banc de l'etalonnage (processeur seul) : neutre par defaut, cuisson neutre = identite, table .cube
		/// d'identite = identite, valeurs connues calculees d'avance, textes .cube mal formes refuses, preregles.
		/// Contre-epreuve : NK_ETALONNAGE_MUTATION=1 (la saturation et la courbe ignorees) : le banc doit rougir.
		/// @return le nombre d'echecs (0 : vert).
		int32 NkEtalonnageBanc();

	} // namespace renderer
} // namespace nkentseu
