/**
 * @file NkUIDrawList.h
 * @brief Liste de commandes de dessin : le cœur du rendu NkUI.
 * @design NkUIDrawList est une liste de commandes de dessin qui peuvent être
 *         envoyées à n'importe quel backend (CPU NkImage, OpenGL, Vulkan, DX11).
 *         Elle offre :
 *           - des chemins (lignes, arcs, Bézier) remplis ou tracés
 *           - un dégradé à quatre couleurs (AddRectFilledMultiColor)
 *           - une pile de rectangles de découpe (32 niveaux)
 *           - des images texturées
 *           - des coins arrondis au choix (AddRectFilledCorners)
 *         Le texte des widgets passe par NkUIFont::RenderText ; AddText et AddTextWrapped
 *         le dessinent aussi, avec une police du gestionnaire pointé par fonts.
 *
 *         Mémoire : sommets et indices alloués par memory::NkAlloc dans Init, puis
 *         agrandis par NkRealloc quand ils sont pleins ; les commandes ont une
 *         capacité fixe. Reset vide tout à chaque image sans rien libérer.
 *
 *         Architecture :
 *           DrawCmd  : une commande (type + données)
 *           DrawList : tableau de DrawCmd + vertex/index buffers
 *           La sérialisation pour le GPU est faite par le backend.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIDRAWLIST_H__
#define __NKENTSEU_NKUI_NKUIDRAWLIST_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Draw command stream and primitive emission contract.
 * Main data: Vertices, indices, draw commands, clip stack definitions.
 * Change this file when: Renderer command model or primitive format changes.
 */
#include "NKUI/NkUIExport.h"

namespace nkentseu {
	namespace nkui {

		struct NkUIFontManager; // NkUIFont.h inclut cet en-tête : déclaration avancée pour AddText

		// ─────────────────────────────────────────────────────────────────────────────
		//  Vertex : structure minimale pour le GPU
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIVertex
		 * @brief Un sommet : position à l'écran en pixels, coordonnées de texture et couleur empaquetée
		 *        (NkColor::ToU32, r dans l'octet bas).
		 */
		struct NkUIVertex {
				NkVec2 pos; ///< position à l'écran, en pixels
				NkVec2 uv;	///< [0,1] ; NkUIDrawList écrit (-1, -1) pour une primitive pleine, sans texture
				uint32 col; ///< NkColor::ToU32 : r dans l'octet bas, a dans l'octet haut
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  Commandes de dessin
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @enum NkUIDrawCmdType
		 * @brief Le genre d'une commande de dessin.
		 */
		enum class NkUIDrawCmdType : uint8 {
			NK_UIDrawCmdType_Triangles,		///< liste de triangles (vertex + index)
			NK_UIDrawCmdType_Textured_Tris, ///< triangles avec texture
			NK_UIDrawCmdType_Clip_Rect,		///< push/pop clip rect
			NK_UIDrawCmdType_Set_Font,		///< change de police
		};

		/**
		 * @struct NkUIDrawCmd
		 * @brief Une commande : une plage d'indices à dessiner avec une texture et un rectangle de découpe.
		 */
		struct NKUI_API NkUIDrawCmd {
				NkUIDrawCmdType type = NkUIDrawCmdType::NK_UIDrawCmdType_Triangles; ///< genre de la commande
				uint32 idxOffset = 0; ///< premier indice de la plage
				uint32 idxCount = 0; ///< nombre d'indices de la plage
				uint32 texId = 0; ///< handle texture (atlas font ou image)
				NkRect clipRect = {}; ///< rectangle de découpe en vigueur
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUIDrawList
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIDrawList
		 * @brief La liste de dessin d'une image : tampons de sommets et d'indices, commandes, pile de découpe et tampon
		 *        de chemin.
		 */
		struct NKUI_API NkUIDrawList {
				/// @brief Buffers de géométrie
				NkUIVertex *vtx = nullptr;
				uint32 *idx = nullptr; ///< tampon des indices
				uint32 vtxCount = 0; ///< nombre de sommets écrits
				uint32 idxCount = 0; ///< nombre d'indices écrits
				uint32 vtxCap = 0; ///< capacité du tampon des sommets
				uint32 idxCap = 0; ///< capacité du tampon des indices

				/// @brief Commandes
				NkUIDrawCmd *cmds = nullptr;
				uint32 cmdCount = 0; ///< nombre de commandes écrites
				uint32 cmdCap = 0; ///< capacité du tableau des commandes

				/// @brief Pile de clip rects (max 32)
				NkRect clipStack[32] = {};
				int32 clipDepth = 0; ///< nombre de niveaux de découpe empilés
				int32 clipOverflow = 0; ///< Push au-delà du 32e niveau, non empilés : leurs Pop ne dépilent rien

				/// @brief Rects opaques déjà dessinés (pour l'occlusion : reset par Reset())
				NkRect opaqueRects[64] = {};
				int32 opaqueCount = 0; ///< nombre de rectangles opaques retenus

				/// @brief Style courant
				NkColor fillColor = NkColor::White;
				NkColor strokeColor = NkColor::Black; ///< couleur courante des traits
				float32 strokeWidth = 1.f; ///< épaisseur courante des traits, en pixels
				float32 cornerRadius = 4.f; ///< rayon courant des coins, en pixels
				uint32 fontId = 0; ///< police courante

				/// @brief Polices où AddText et AddTextWrapped prennent la leur ; nullptr : ces deux-là ne dessinent
				///        rien.
				/// NkUIContext::Init le pose sur ses quatre calques ; une liste créée à part le reçoit de son
				/// propriétaire.
				NkUIFontManager *fonts = nullptr;

				// ── Initialisation / Reset ────────────────────────────────────────────────
				/**
				 * @fn Init
				 * @brief Alloue les tampons par memory::NkAlloc, puis vide la liste.
				 * @param maxVtx Nombre de sommets au départ (le tampon grandit ensuite seul).
				 * @param maxIdx Nombre d'indices au départ (le tampon grandit ensuite seul).
				 * @param maxCmds Nombre maximal de commandes ; ce tampon ne grandit pas : au-delà, aucune commande
				 *                neuve n'est ouverte et le dessin qui suit garde la découpe de la dernière.
				 * @return Vrai si les trois allocations ont réussi ; sinon tout est libéré et la fonction rend faux.
				 */
				bool Init(uint32 maxVtx = 65536, uint32 maxIdx = 196608, uint32 maxCmds = 512) noexcept;
				/**
				 * @fn Destroy
				 * @brief Libère les tampons et remet les capacités à zéro ; Init peut être rappelé ensuite.
				 */
				void Destroy() noexcept;
				/**
				 * @fn Reset
				 * @brief Vide la liste au début de chaque image : sommets, indices, commandes, pile de découpe, chemin,
				 *        et rétablit les couleurs et l'épaisseur par défaut.
				 */
				void Reset() noexcept; // chaque début de frame

				// ── Clip rect ─────────────────────────────────────────────────────────────
				/**
				 * @fn PushClipRect
				 * @brief Empile un rectangle de découpe (32 niveaux au plus ; au-delà, le Push est compté mais rien
				 *        n'est empilé) et ouvre une commande NK_UIDrawCmdType_Clip_Rect.
				 * @param r Rectangle en pixels.
				 * @param intersect Vrai pour le couper par le rectangle courant ; faux pour le prendre tel quel.
				 */
				void PushClipRect(NkRect r, bool intersect = true) noexcept;
				/**
				 * @fn PopClipRect
				 * @brief Dépile le rectangle courant et ouvre une commande NK_UIDrawCmdType_Clip_Rect avec celui d'en
				 *        dessous. Le Pop qui répond à un Push non empilé (au-delà du 32e) ne dépile rien ; sur une pile
				 *        vide, rien non plus.
				 */
				void PopClipRect() noexcept;

				/**
				 * @fn GetClipRect
				 * @brief Le rectangle de découpe courant.
				 * @return Le sommet de la pile, ou un rectangle immense (0, 0, 1e9, 1e9) si la pile est vide.
				 */
				NkRect GetClipRect() const noexcept {
					return clipDepth > 0 ? clipStack[clipDepth - 1] : NkRect{0, 0, 1e9f, 1e9f};
				}

				// ── Primitives basse couche ───────────────────────────────────────────────
				/**
				 * @fn AddTriangle
				 * @brief Contour d'un triangle : trois segments de l'épaisseur courante strokeWidth.
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param col Couleur du trait.
				 */
				void AddTriangle(NkVec2 a, NkVec2 b, NkVec2 c, NkColor col) noexcept;
				/**
				 * @fn AddTriangleFilled
				 * @brief Triangle plein, sans texture.
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 * @param col Couleur de remplissage.
				 */
				void AddTriangleFilled(NkVec2 a, NkVec2 b, NkVec2 c, NkColor col) noexcept;
				/**
				 * @fn AddLine
				 * @brief Segment épais, dessiné comme un quadrilatère ; un segment de moins de 0,001 pixel n'est pas
				 *        dessiné.
				 * @param a Départ.
				 * @param b Arrivée.
				 * @param col Couleur.
				 * @param thickness Épaisseur en pixels.
				 */
				void AddLine(NkVec2 a, NkVec2 b, NkColor col, float32 thickness = 1.f) noexcept;
				/**
				 * @fn AddPolyline
				 * @brief Ligne brisée : un segment par paire de points voisins.
				 * @param pts Tableau des points.
				 * @param n Nombre de points ; moins de 2 ne dessine rien.
				 * @param col Couleur.
				 * @param thickness Épaisseur en pixels.
				 * @param closed Vrai pour relier aussi le dernier point au premier.
				 */
				void AddPolyline(const NkVec2 *pts, int32 n, NkColor col, float32 thickness = 1.f,
								 bool closed = false) noexcept;
				/**
				 * @fn AddConvexPolyFilled
				 * @brief Polygone convexe plein, découpé en éventail depuis le premier point.
				 * @param pts Tableau des points, dans l'ordre du contour.
				 * @param n Nombre de points ; moins de 3 ne dessine rien.
				 * @param col Couleur de remplissage.
				 */
				void AddConvexPolyFilled(const NkVec2 *pts, int32 n, NkColor col) noexcept;

				// ── Rectangles ────────────────────────────────────────────────────────────
				// Un seul rayon par rectangle ; AddRectFilledCorners choisit les coins par cornerMask
				/**
				 * @fn AddRect
				 * @brief Contour d'un rectangle, aux coins vifs ou arrondis.
				 * @param r Rectangle en pixels ; vide ou hors découpe, rien n'est dessiné.
				 * @param col Couleur ; un alpha de 1 ou moins ne dessine rien.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param rx Rayon des coins ; si rx et ry valent 0, les coins sont vifs.
				 * @param ry Rayon pris seulement si rx vaut 0 : un seul rayon sert aux quatre coins.
				 */
				void AddRect(NkRect r, NkColor col, float32 thickness = 1.f, float32 rx = 0, float32 ry = 0) noexcept;
				/**
				 * @fn AddRectFilled
				 * @brief Rectangle plein, aux coins vifs ou arrondis.
				 * @param r Rectangle en pixels ; vide ou hors découpe, rien n'est dessiné.
				 * @param col Couleur ; un alpha de 1 ou moins ne dessine rien.
				 * @param rx Rayon des coins ; si rx et ry valent 0, les coins sont vifs.
				 * @param ry Rayon pris seulement si rx vaut 0 : un seul rayon sert aux quatre coins.
				 */
				void AddRectFilled(NkRect r, NkColor col, float32 rx = 0, float32 ry = 0) noexcept;
				/**
				 * @fn AddRectFilledMultiColor
				 * @brief Rectangle plein en dégradé : une couleur par coin, mélangée entre les sommets.
				 * @param r Rectangle en pixels.
				 * @param colTL Couleur du coin haut gauche.
				 * @param colTR Couleur du coin haut droit.
				 * @param colBR Couleur du coin bas droit.
				 * @param colBL Couleur du coin bas gauche.
				 */
				void AddRectFilledMultiColor(NkRect r, NkColor colTL, NkColor colTR, NkColor colBR,
											 NkColor colBL) noexcept;
				// Coins individuels : masque = TL|TR|BR|BL (bits 0-3)
				/**
				 * @fn AddRectFilledCorners
				 * @brief Rectangle plein dont seuls les coins choisis sont arrondis.
				 * @param r Rectangle en pixels.
				 * @param col Couleur de remplissage.
				 * @param radius Rayon, borné à la moitié de la largeur et de la hauteur ; 0 donne un rectangle vif.
				 * @param cornerMask Coins arrondis : 1 haut gauche, 2 haut droit, 4 bas droit, 8 bas gauche (0xF : les
				 *                   quatre).
				 */
				void AddRectFilledCorners(NkRect r, NkColor col, float32 radius, uint8 cornerMask = 0xF) noexcept;

				// ── Cercles / Ellipses ────────────────────────────────────────────────────
				/**
				 * @fn AddCircle
				 * @brief Contour d'un cercle.
				 * @param c Centre.
				 * @param r Rayon en pixels ; 0 ou moins ne dessine rien.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon (de 8 à 128).
				 */
				void AddCircle(NkVec2 c, float32 r, NkColor col, float32 thickness = 1.f, int32 segs = 0) noexcept;
				/**
				 * @fn AddCircleFilled
				 * @brief Disque plein.
				 * @param c Centre.
				 * @param r Rayon en pixels ; 0 ou moins ne dessine rien.
				 * @param col Couleur de remplissage.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon (de 8 à 128).
				 */
				void AddCircleFilled(NkVec2 c, float32 r, NkColor col, int32 segs = 0) noexcept;
				/**
				 * @fn AddEllipseFilled
				 * @brief Ellipse pleine, aux axes alignés sur l'écran.
				 * @param c Centre.
				 * @param rx Demi-axe horizontal en pixels.
				 * @param ry Demi-axe vertical en pixels.
				 * @param col Couleur de remplissage.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon moyen (de 8 à 128).
				 */
				void AddEllipseFilled(NkVec2 c, float32 rx, float32 ry, NkColor col, int32 segs = 0) noexcept;
				/**
				 * @fn AddEllipse
				 * @brief Contour d'une ellipse, aux axes alignés sur l'écran.
				 * @param center Centre.
				 * @param rx Demi-axe horizontal en pixels.
				 * @param ry Demi-axe vertical en pixels.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon moyen (128 au plus). Borné à 255 : les
				 *             255 + 1 points tiennent dans le tableau local de 256.
				 */
				void AddEllipse(NkVec2 center, float32 rx, float32 ry, NkColor col, float32 thickness = 1.f,
								int32 segs = 0) noexcept;

				// ── Arcs ──────────────────────────────────────────────────────────────────
				/**
				 * @fn AddArc
				 * @brief Arc de cercle ouvert, du premier angle au second.
				 * @param c Centre.
				 * @param r Rayon en pixels.
				 * @param a0 Angle de départ en radians (0 : à droite, pi/2 : en bas, l'axe y descend).
				 * @param a1 Angle d'arrivée en radians.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon (de 8 à 128).
				 */
				void AddArc(NkVec2 c, float32 r, float32 a0, float32 a1, NkColor col, float32 thickness = 1.f,
							int32 segs = 0) noexcept;
				/**
				 * @fn AddArcFilled
				 * @brief Secteur plein (part de tarte) entre deux angles.
				 * @param c Centre.
				 * @param r Rayon en pixels.
				 * @param a0 Angle de départ en radians (0 : à droite, pi/2 : en bas).
				 * @param a1 Angle d'arrivée en radians.
				 * @param col Couleur de remplissage.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon (de 8 à 128).
				 */
				void AddArcFilled(NkVec2 c, float32 r, float32 a0, float32 a1, NkColor col, int32 segs = 0) noexcept;

				// ── Bezier ────────────────────────────────────────────────────────────────
				/**
				 * @fn AddBezierCubic
				 * @brief Courbe de Bézier cubique, en trait.
				 * @param p0 Point de départ.
				 * @param p1 Premier point de contrôle.
				 * @param p2 Second point de contrôle.
				 * @param p3 Point d'arrivée.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param segs Nombre de segments ; 0 en prend 32.
				 */
				void AddBezierCubic(NkVec2 p0, NkVec2 p1, NkVec2 p2, NkVec2 p3, NkColor col, float32 thickness = 1.f,
									int32 segs = 0) noexcept;
				/**
				 * @fn AddBezierQuadratic
				 * @brief Courbe de Bézier quadratique, en trait.
				 * @param p0 Point de départ.
				 * @param p1 Point de contrôle.
				 * @param p2 Point d'arrivée.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param segs Nombre de segments ; 0 en prend 24.
				 */
				void AddBezierQuadratic(NkVec2 p0, NkVec2 p1, NkVec2 p2, NkColor col, float32 thickness = 1.f,
										int32 segs = 0) noexcept;

				// ── Texte ─────────────────────────────────────────────────────────────────
				/**
				 * @fn AddText
				 * @brief Dessine un texte sur une ligne avec une police de fonts (rien si fonts est nullptr).
				 * @param pos Coin haut gauche du texte, en pixels (la ligne de base est plus bas, d'un ascendant).
				 * @param text Texte UTF-8 ; nullptr ou vide : rien.
				 * @param col Couleur.
				 * @param size Taille voulue : sans fontId, la police chargée de taille la plus proche (pas de mise à
				 *             l'échelle) ; 0 prend la police par défaut.
				 * @param fontId Indice de la police dans fonts ; 0 laisse choisir par la taille.
				 */
				void AddText(NkVec2 pos, const char *text, NkColor col, float32 size = 0.f, uint32 fontId = 0) noexcept;
				/**
				 * @fn AddTextWrapped
				 * @brief Dessine un texte renvoyé à la ligne dans bounds, par NkUIFont::RenderTextWrapped, avec une
				 *        police de fonts (rien si fonts est nullptr).
				 * @param bounds Rectangle du texte ; les lignes qui n'y tiennent plus ne sont pas dessinées.
				 * @param text Texte UTF-8 ; nullptr ou vide : rien.
				 * @param col Couleur.
				 * @param size Taille voulue, choisie comme pour AddText.
				 * @param fontId Indice de la police dans fonts ; 0 laisse choisir par la taille.
				 */
				void AddTextWrapped(NkRect bounds, const char *text, NkColor col, float32 size = 0.f,
									uint32 fontId = 0) noexcept;

				// ── Images / Textures ─────────────────────────────────────────────────────
				/**
				 * @fn AddImage
				 * @brief Image texturée dans un rectangle ; deux images de suite avec la même texture et la même
				 *        découpe partagent une commande.
				 * @param texId Identifiant de texture, propre au dorsal de rendu.
				 * @param dst Rectangle de destination en pixels ; vide ou hors découpe, rien n'est dessiné.
				 * @param uvMin Coordonnées de texture du coin haut gauche.
				 * @param uvMax Coordonnées de texture du coin bas droit.
				 * @param tint Teinte multipliée ; un alpha de 1 ou moins ne dessine rien.
				 */
				void AddImage(uint32 texId, NkRect dst, NkVec2 uvMin = {0, 0}, NkVec2 uvMax = {1, 1},
							  NkColor tint = NkColor::White) noexcept;
				/**
				 * @fn AddImageRounded
				 * @brief Image texturée aux coins arrondis : un éventail de triangles qui suit le rectangle arrondi,
				 *        chaque sommet prenant la coordonnée de texture de sa position (toute l'image, de 0 à 1).
				 * @param texId Identifiant de texture, propre au dorsal de rendu.
				 * @param dst Rectangle de destination en pixels ; vide ou hors découpe, rien n'est dessiné.
				 * @param radius Rayon des coins en pixels, borné à la moitié du petit côté ; 0,5 ou moins revient à
				 *               AddImage.
				 * @param tint Teinte multipliée ; un alpha de 1 ou moins ne dessine rien.
				 */
				void AddImageRounded(uint32 texId, NkRect dst, float32 radius, NkColor tint = NkColor::White) noexcept;

				// ── Path builder (SVG-like) ───────────────────────────────────────────────
				/**
				 * @fn PathClear
				 * @brief Efface le chemin en cours.
				 */
				void PathClear() noexcept;
				/**
				 * @fn PathMoveTo
				 * @brief Commence un chemin neuf en p : les points déjà posés sont effacés.
				 * @param p Premier point.
				 */
				void PathMoveTo(NkVec2 p) noexcept;
				/**
				 * @fn PathLineTo
				 * @brief Ajoute un point au chemin (4096 points au plus ; au-delà, ils sont ignorés).
				 * @param p Point à ajouter.
				 */
				void PathLineTo(NkVec2 p) noexcept;
				/**
				 * @fn PathArcTo
				 * @brief Ajoute au chemin les points d'un arc de cercle, sans effacer ceux déjà posés.
				 * @param c Centre.
				 * @param r Rayon en pixels.
				 * @param a0 Angle de départ en radians (0 : à droite, pi/2 : en bas).
				 * @param a1 Angle d'arrivée en radians.
				 * @param segs Nombre de segments ; 0 le calcule selon le rayon (de 8 à 128).
				 */
				void PathArcTo(NkVec2 c, float32 r, float32 a0, float32 a1, int32 segs = 0) noexcept;
				/**
				 * @fn PathBezierCubicTo
				 * @brief Ajoute une Bézier cubique qui part du dernier point du chemin ; sans point posé, rien n'est
				 *        ajouté.
				 * @param p1 Premier point de contrôle.
				 * @param p2 Second point de contrôle.
				 * @param p3 Point d'arrivée.
				 * @param segs Nombre de segments ; 0 en prend 32.
				 */
				void PathBezierCubicTo(NkVec2 p1, NkVec2 p2, NkVec2 p3, int32 segs = 0) noexcept;
				/**
				 * @fn PathBezierQuadTo
				 * @brief Ajoute une Bézier quadratique qui part du dernier point du chemin ; sans point posé, rien
				 *        n'est ajouté.
				 * @param p1 Point de contrôle.
				 * @param p2 Point d'arrivée.
				 * @param segs Nombre de segments ; 0 en prend 24.
				 */
				void PathBezierQuadTo(NkVec2 p1, NkVec2 p2, int32 segs = 0) noexcept;
				/**
				 * @fn PathRect
				 * @brief Commence un chemin neuf : le contour d'un rectangle, aux coins vifs ou arrondis.
				 * @param r Rectangle en pixels.
				 * @param rx Rayon des coins, borné à la moitié des côtés ; 0 donne des coins vifs.
				 */
				void PathRect(NkRect r, float32 rx = 0) noexcept;
				/**
				 * @fn PathFill
				 * @brief Remplit le chemin comme un polygone convexe, puis l'efface.
				 * @param col Couleur de remplissage.
				 */
				void PathFill(NkColor col) noexcept;
				/**
				 * @fn PathStroke
				 * @brief Trace le chemin en ligne brisée, puis l'efface.
				 * @param col Couleur du trait.
				 * @param thickness Épaisseur du trait en pixels.
				 * @param closed Vrai pour relier le dernier point au premier.
				 */
				void PathStroke(NkColor col, float32 thickness = 1.f, bool closed = true) noexcept;

				// ── Widget helpers composites (utilisés par NkUIWidgets) ─────────────────
				/**
				 * @fn AddShadow
				 * @brief Ombre portée approchée : quatre rectangles arrondis décalés, de plus en plus petits et
				 *        transparents.
				 * @param r Rectangle qui porte l'ombre.
				 * @param radius Rayon des coins, et largeur du flou approché.
				 * @param col Couleur ; son alpha est réduit à 30 % au plus.
				 * @param offset Décalage de l'ombre en pixels.
				 */
				void AddShadow(NkRect r, float32 radius, NkColor col, NkVec2 offset = {2, 2}) noexcept;
				/**
				 * @fn AddCheckMark
				 * @brief Coche en forme de V, d'épaisseur sz * 0,15.
				 * @param pos Coin haut gauche de la coche.
				 * @param sz Largeur de la coche en pixels.
				 * @param col Couleur.
				 */
				void AddCheckMark(NkVec2 pos, float32 sz, NkColor col) noexcept;
				/**
				 * @fn AddArrow
				 * @brief Flèche triangulaire pleine, centrée.
				 * @param center Centre.
				 * @param sz Taille du triangle en pixels.
				 * @param dir Sens : 0 droite, 1 bas, 2 gauche, toute autre valeur haut.
				 * @param col Couleur.
				 */
				void AddArrow(NkVec2 center, float32 sz, int32 dir, NkColor col) noexcept;
				/**
				 * @fn AddResizeGrip
				 * @brief Poignée de redimensionnement : trois diagonales parallèles de 1 pixel, longues de sz / 3, 2 sz
				 *        / 3 et sz.
				 * @param pos Coin d'où partent les diagonales, vers la droite et vers le bas.
				 * @param sz Longueur de la plus grande diagonale.
				 * @param col Couleur.
				 */
				void AddResizeGrip(NkVec2 pos, float32 sz, NkColor col) noexcept;
				/**
				 * @fn AddScrollbarThumb
				 * @brief Curseur de barre de défilement : rectangle plein aux bouts ronds.
				 * @param r Rectangle du curseur.
				 * @param col Couleur.
				 * @param vertical Ignoré : le sens se déduit du rectangle.
				 */
				void AddScrollbarThumb(NkRect r, NkColor col, bool vertical) noexcept;
				/**
				 * @fn AddSpinner
				 * @brief Indicateur de chargement : arc de 1,4 pi radians et 2 pixels d'épaisseur, qui part de angle.
				 * @param center Centre.
				 * @param r Rayon en pixels.
				 * @param angle Angle de départ en radians : l'augmenter à chaque image le fait tourner.
				 * @param col Couleur.
				 */
				void AddSpinner(NkVec2 center, float32 r, float32 angle, NkColor col) noexcept;
				/**
				 * @fn AddColorWheel
				 * @brief Roue de teintes : 36 secteurs pleins, plus un petit cercle blanc sur la teinte choisie.
				 * @param r Rectangle qui contient la roue (rayon : la moitié du plus petit côté).
				 * @param hue Teinte marquée, de 0 à 1.
				 * @param sat Saturation des secteurs, de 0 à 1.
				 * @param val Valeur (luminosité) des secteurs, de 0 à 1.
				 */
				void AddColorWheel(NkRect r, float32 hue, float32 sat, float32 val) noexcept;

			private:
				// Path buffer
				NkVec2 mPathPts[4096];
				int32 mPathCount = 0;

				// Helpers internes
				void ReserveVtx(uint32 n) noexcept;
				void ReserveIdx(uint32 n) noexcept;
				void PushCmd(NkUIDrawCmdType type) noexcept;
				void EnsureCmd() noexcept;
				uint32 VtxWrite(NkVec2 pos, NkVec2 uv, NkColor col) noexcept;
				void IdxWrite(uint32 a, uint32 b, uint32 c) noexcept;

				// Culling helpers
				bool IsOccluded(NkRect r) const noexcept;
				void TrackOpaque(NkRect r, NkColor col) noexcept;

				static int32 CalcCircleSegs(float32 r) noexcept {
					const int32 s = static_cast<int32>(8.f * r / 4.f) + 8;
					return s < 8 ? 8 : s > 128 ? 128 : s;
				}
		};
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIDRAWLIST_H__
