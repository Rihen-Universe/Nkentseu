/**
 * @file NkML.h
 * @brief Calcul de réseaux de neurones sur le périphérique RHI : tenseurs dans des tampons de stockage, opérations
 *        en nuanceurs de calcul GLSL.
 * @details Interface ML/Deep Learning construite sur NkIDevice (RHI couche 1).
 *
 *          Ce module prouve que le même device GPU qui rend vos images
 *          peut aussi entraîner des réseaux de neurones, sans quitter NkEngine.
 *
 *          Opérations disponibles :
 *            • MatMul (GEMM) : matrix multiply A×B → C
 *            • MatMulAdd (GEMM+bias) : A×B + bias → C
 *            • Conv2D : convolution 2D forward
 *            • ReLU, GELU, Sigmoid, Tanh, Softmax : activations
 *            • LayerNorm, BatchNorm : normalisations
 *            • Attention (Scaled Dot Product) : pour les Transformers
 *            • AdamW Optimizer step : mise à jour des poids
 *            • MSE Loss, CrossEntropy : fonctions de perte
 *
 *          Tout tourne en GLSL compute shaders sur le device RHI existant.
 *          Pas de dépendance externe (pas de CUDA, pas de cuDNN).
 *          Compatible OpenGL 4.3+, Vulkan, DX12, Metal.
 *
 *          Utilisation typique :
 *            NkMLContext ml;
 *            ml.Init(device);
 *            NkTensor A = ml.CreateTensor({batch, in});
 *            NkTensor B = ml.CreateTensor({in, out});
 *            NkTensor C = ml.CreateTensor({batch, out});
 *            ml.Upload(A, dataPtr);
 *            ml.MatMul(A, B, C);
 *            ml.ReLU(C, C);        // in-place
 *            float loss = ml.MSELoss(C, target);
 * @ingroup RHIModule
 * @note Une partie des opérations déclarées n'est PAS implantée (voir le @note de chacune) : les appeler ne se lie
 *       pas. Chaque opération implantée soumet son propre tampon de commandes.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKML_H__
#define __NKENTSEU_NKRHI_NKML_H__
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Associative/NkUnorderedMap.h"

namespace nkentseu {

	// =============================================================================
	// TensorShape : dimensions d'un tenseur
	// =============================================================================
	/**
	 * @struct NkTensorShape
	 * @brief Dimensions d'un tenseur, de la plus lente à la plus rapide (par exemple [N, C, H, W]).
	 */
	struct NkTensorShape {
			NkVector<uint32> dims; ///< [N, C, H, W] ou [batch, seq, d_model] etc.

			/** @brief Forme vide (rang 0, aucun élément). */
			NkTensorShape() = default;

			/**
			 * @brief Forme à partir d'une liste de dimensions.
			 * @param d Dimensions.
			 */
			NkTensorShape(std::initializer_list<uint32> d) : dims(d) {
			}

			/**
			 * @brief Forme à partir d'un vecteur de dimensions.
			 * @param d Dimensions.
			 */
			explicit NkTensorShape(const NkVector<uint32> &d) : dims(d) {
			}

			/**
			 * @fn NumElements
			 * @brief Nombre d'éléments.
			 * @return Le produit des dimensions ; 0 pour une forme vide.
			 */
			uint32 NumElements() const {
				if (dims.IsEmpty())
					return 0;
				uint32 n = 1;
				for (auto d : dims)
					n *= d;
				return n;
			}

			/**
			 * @fn NumBytes
			 * @brief Taille en octets, à quatre octets (float32) par élément.
			 * @return NumElements() * 4.
			 */
			uint32 NumBytes() const {
				return NumElements() * sizeof(float32);
			}

			/**
			 * @fn Rank
			 * @brief Rang (nombre de dimensions).
			 * @return La taille de dims.
			 */
			uint32 Rank() const {
				return (uint32)dims.Size();
			}

			/**
			 * @fn operator[]
			 * @brief Une dimension, sans contrôle de borne.
			 * @param i Indice de la dimension.
			 * @return dims[i].
			 */
			uint32 operator[](uint32 i) const {
				return dims[i];
			}

			/**
			 * @fn operator==
			 * @brief Compare deux formes.
			 * @param o Autre forme.
			 * @return Vrai si les dimensions sont les mêmes, dans le même ordre.
			 */
			bool operator==(const NkTensorShape &o) const {
				return dims == o.dims;
			}

			/**
			 * @fn operator!=
			 * @brief Compare deux formes.
			 * @param o Autre forme.
			 * @return Vrai si les dimensions diffèrent.
			 */
			bool operator!=(const NkTensorShape &o) const {
				return dims != o.dims;
			}

			/**
			 * @fn ToString
			 * @brief Texte de la forme, par exemple « [2,3] ».
			 * @return Le texte.
			 */
			NkString ToString() const {
				NkString s = "[";
				for (uint32 i = 0; i < dims.Size(); i++) {
					s += NkFormat("{0}", dims[i]);
					if (i + 1 < dims.Size())
						s += ",";
				}
				return s + "]";
			}
	};

	// =============================================================================
	// NkTensor : tenseur GPU (wrapper autour d'un NkBufferHandle)
	// =============================================================================
	/**
	 * @struct NkTensor
	 * @brief Tenseur de float32 rangé dans un tampon de stockage du GPU, avec sa forme et, au besoin, le tampon de son
	 *        gradient.
	 * @note Une simple valeur : la copier ne copie pas le tampon. NkMLContext::DestroyTensor le libère.
	 */
	struct NkTensor {
			NkBufferHandle buffer; ///< tampon de stockage qui porte les valeurs
			NkTensorShape shape; ///< forme du tenseur
			bool requiresGrad = false; ///< vrai si le tenseur garde un gradient
			NkBufferHandle grad; ///< buffer du gradient (si requiresGrad)
			NkString name; ///< nom, pour le débogage

			/**
			 * @fn IsValid
			 * @brief Dit si le tenseur a un tampon.
			 * @return Vrai si buffer est valide.
			 */
			bool IsValid() const {
				return buffer.IsValid();
			}

			/**
			 * @fn NumElements
			 * @brief Nombre d'éléments.
			 * @return shape.NumElements().
			 */
			uint32 NumElements() const {
				return shape.NumElements();
			}

			/**
			 * @fn NumBytes
			 * @brief Taille en octets.
			 * @return shape.NumBytes().
			 */
			uint32 NumBytes() const {
				return shape.NumBytes();
			}

			// Shape helpers
			/**
			 * @fn Rows
			 * @brief Nombre de lignes : l'avant-dernière dimension.
			 * @return Elle, ou 1 sous le rang 2.
			 */
			uint32 Rows() const {
				return shape.Rank() >= 2 ? shape[shape.Rank() - 2] : 1;
			}

			/**
			 * @fn Cols
			 * @brief Nombre de colonnes : la dernière dimension.
			 * @return Elle, ou 1 pour une forme vide.
			 */
			uint32 Cols() const {
				return shape.Rank() >= 1 ? shape[shape.Rank() - 1] : 1;
			}

			/**
			 * @fn Batch
			 * @brief Taille du lot : la première dimension à partir du rang 3.
			 * @return Elle, ou 1 sous le rang 3.
			 */
			uint32 Batch() const {
				return shape.Rank() >= 3 ? shape[0] : 1;
			}
	};

	// =============================================================================
	// NkMLContext : contexte ML/compute construit sur NkIDevice
	// =============================================================================
	/**
	 * @class NkMLContext
	 * @brief Contexte de calcul neuronal : crée les tenseurs, compile et garde en cache les nuanceurs de calcul,
	 *        lance les opérations sur le périphérique.
	 * @ingroup RHIModule
	 * @note Chaque opération implantée crée, remplit et soumet son propre tampon de commandes de calcul.
	 */
	class NkMLContext {
		public:
			/** @brief Contexte vide ; Init le relie à un périphérique. */
			NkMLContext() = default;

			/** @brief Appelle Shutdown si le contexte est prêt. */
			~NkMLContext() {
				if (mReady)
					Shutdown();
			}

			/**
			 * @fn Init
			 * @brief Relie le contexte à un périphérique, crée la disposition par défaut (quatre tampons de stockage)
			 *        et le tenseur de travail des réductions.
			 * @param device Périphérique, non possédé.
			 * @return Faux si device est nul, invalide, ou sans calcul (caps.computeShaders).
			 */
			bool Init(NkIDevice *device);
			/**
			 * @fn Shutdown
			 * @brief Attend le GPU, détruit pipelines, nuanceurs, disposition et tenseur de travail, puis délie.
			 */
			void Shutdown();

			/**
			 * @fn IsReady
			 * @brief Dit si Init a réussi.
			 * @return Vrai si le contexte est prêt.
			 */
			bool IsReady() const {
				return mReady;
			}

			// =========================================================================
			// Gestion des tenseurs
			// =========================================================================
			/**
			 * @fn CreateTensor
			 * @brief Crée un tenseur (tampon de stockage de NumBytes octets, non initialisé).
			 * @param shape        Forme.
			 * @param requiresGrad Vrai pour créer aussi le tampon du gradient, mis à zéro.
			 * @param name         Nom de débogage (peut être nul).
			 * @return Le tenseur ; à libérer par DestroyTensor.
			 */
			NkTensor CreateTensor(const NkTensorShape &shape, bool requiresGrad = false, const char *name = nullptr);

			/**
			 * @fn CreateTensor
			 * @brief Comme CreateTensor(NkTensorShape...), à partir d'une liste de dimensions.
			 * @param dims         Dimensions.
			 * @param requiresGrad Vrai pour créer aussi le tampon du gradient.
			 * @param name         Nom de débogage (peut être nul).
			 * @return Le tenseur.
			 */
			NkTensor CreateTensor(std::initializer_list<uint32> dims, bool requiresGrad = false,
								  const char *name = nullptr) {
				return CreateTensor(NkTensorShape(dims), requiresGrad, name);
			}

			/**
			 * @fn DestroyTensor
			 * @brief Détruit le tampon du tenseur et celui de son gradient, puis le remet à vide.
			 * @param t Tenseur.
			 */
			void DestroyTensor(NkTensor &t);

			/**
			 * @fn Upload
			 * @brief Copie des valeurs du CPU dans le tenseur (WriteBuffer).
			 * @param t     Tenseur.
			 * @param data  Valeurs.
			 * @param count Nombre de valeurs (0 : tout le tenseur).
			 * @return Le retour de WriteBuffer.
			 */
			bool Upload(NkTensor &t, const float32 *data, uint32 count = 0);
			/**
			 * @fn Download
			 * @brief Relit des valeurs du tenseur vers le CPU (ReadBuffer).
			 * @param t     Tenseur.
			 * @param out   Destination, d'au moins count valeurs.
			 * @param count Nombre de valeurs (0 : tout le tenseur).
			 * @return Le retour de ReadBuffer.
			 */
			bool Download(const NkTensor &t, float32 *out, uint32 count = 0);

			/**
			 * @fn FillZero
			 * @brief Met le tenseur à zéro (ClearBuffer sur le GPU).
			 * @param t Tenseur.
			 */
			void FillZero(NkTensor &t);
			/**
			 * @fn FillOnes
			 * @brief Met chaque élément à 1.
			 * @param t Tenseur.
			 */
			void FillOnes(NkTensor &t);
			/**
			 * @fn FillConst
			 * @brief Met chaque élément à une valeur (préparée sur le CPU puis envoyée).
			 * @param t   Tenseur.
			 * @param val Valeur.
			 */
			void FillConst(NkTensor &t, float32 val);
			/**
			 * @fn InitXavier
			 * @brief Initialisation de Xavier : tirage uniforme dans [-sqrt(6 / (fan_in + fan_out)), +sqrt(...)].
			 * @param t Tenseur (fan_in : avant-dernière dimension, fan_out : dernière).
			 * @note Le tirage n'est pas rejouable : la graine vient du système à chaque appel.
			 */
			void InitXavier(NkTensor &t);
			/**
			 * @fn InitHe
			 * @brief Initialisation de He, pour ReLU : tirage normal centré d'écart type sqrt(2 / fan_in).
			 * @param t Tenseur (fan_in : avant-dernière dimension).
			 * @note Le tirage n'est pas rejouable : la graine vient du système à chaque appel.
			 */
			void InitHe(NkTensor &t);

			// =========================================================================
			// Opérations fondamentales (Forward pass)
			// =========================================================================

			// ── Algèbre linéaire ──────────────────────────────────────────────────────
			/**
			 * @fn MatMul
			 * @brief Produit matriciel C = A x B (A : [M,K], B : [K,N], C : [M,N]).
			 * @param A          Matrice de gauche.
			 * @param B          Matrice de droite.
			 * @param C          Résultat, déjà créé.
			 * @param transposeA Vrai pour lire A transposée.
			 * @param transposeB Vrai pour lire B transposée.
			 */
			void MatMul(const NkTensor &A, const NkTensor &B, NkTensor &C, bool transposeA = false,
						bool transposeB = false);

			/**
			 * @fn MatMulAdd
			 * @brief C = A x B, puis ajoute bias (taille N) à chaque ligne de C.
			 * @param A    Matrice de gauche.
			 * @param B    Matrice de droite.
			 * @param bias Biais, une valeur par colonne.
			 * @param C    Résultat.
			 */
			void MatMulAdd(const NkTensor &A, const NkTensor &B, const NkTensor &bias, NkTensor &C);

			/**
			 * @fn BatchMatMul
			 * @brief Produit matriciel par lot C[b] = A[b] x B[b].
			 * @param A          Matrices de gauche.
			 * @param B          Matrices de droite.
			 * @param C          Résultats.
			 * @param transposeA Vrai pour lire A transposée.
			 * @param transposeB Vrai pour lire B transposée.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void BatchMatMul(const NkTensor &A, const NkTensor &B, NkTensor &C, bool transposeA = false,
							 bool transposeB = false);

			/**
			 * @fn Add
			 * @brief C = alpha * A + beta * B, élément par élément.
			 * @param A     Premier tenseur.
			 * @param B     Second tenseur.
			 * @param C     Résultat.
			 * @param alpha Facteur de A.
			 * @param beta  Facteur de B.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Add(const NkTensor &A, const NkTensor &B, NkTensor &C, float32 alpha = 1.f, float32 beta = 1.f);

			/**
			 * @fn Mul
			 * @brief C = A * B, élément par élément.
			 * @param A Premier tenseur.
			 * @param B Second tenseur.
			 * @param C Résultat.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Mul(const NkTensor &A, const NkTensor &B, NkTensor &C);

			/**
			 * @fn Transpose
			 * @brief B = transposée de A ([M,N] vers [N,M]).
			 * @param A Source.
			 * @param B Résultat.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Transpose(const NkTensor &A, NkTensor &B);

			// ── Convolution ───────────────────────────────────────────────────────────
			/**
			 * @struct Conv2DParams
			 * @brief Réglages de Conv2D : pas, marges, dilatation et groupes, sur la hauteur et la largeur.
			 */
			struct Conv2DParams {
					uint32 strideH = 1, strideW = 1; ///< pas de la convolution, en hauteur et en largeur
					uint32 padH = 0, padW = 0; ///< marge ajoutée, en hauteur et en largeur
					uint32 dilationH = 1, dilationW = 1; ///< dilatation du noyau, en hauteur et en largeur
					uint32 groups = 1; ///< nombre de groupes de canaux

					/** @brief Pas 1, aucune marge, dilatation 1, un groupe. */
					Conv2DParams() : strideH(1), strideW(1), padH(0), padW(0), dilationH(1), dilationW(1), groups(1) {
					}
			};

			/**
			 * @fn Conv2D
			 * @brief Convolution 2D plus biais.
			 * @param input  Entrée [N, C_in, H, W].
			 * @param weight Noyaux [C_out, C_in/groups, kH, kW].
			 * @param bias   Biais [C_out].
			 * @param output Sortie [N, C_out, H_out, W_out].
			 * @param p      Réglages.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Conv2D(const NkTensor &input, const NkTensor &weight, const NkTensor &bias, NkTensor &output,
						const Conv2DParams &p = {});

			// ── Activations ───────────────────────────────────────────────────────────
			/**
			 * @fn ReLU
			 * @brief out = max(in, 0), élément par élément.
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void ReLU(const NkTensor &in, NkTensor &out);
			/**
			 * @fn LeakyReLU
			 * @brief out = in si in > 0, sinon alpha * in.
			 * @param in    Entrée.
			 * @param out   Sortie.
			 * @param alpha Pente du côté négatif.
			 */
			void LeakyReLU(const NkTensor &in, NkTensor &out, float32 alpha = 0.01f);
			/**
			 * @fn GELU
			 * @brief Activation GELU, élément par élément (nuanceur NkMLShaders::GELU).
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void GELU(const NkTensor &in, NkTensor &out);
			/**
			 * @fn Sigmoid
			 * @brief out = 1 / (1 + exp(-in)).
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void Sigmoid(const NkTensor &in, NkTensor &out);
			/**
			 * @fn Tanh
			 * @brief out = tanh(in).
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void Tanh(const NkTensor &in, NkTensor &out);
			/**
			 * @fn Softmax
			 * @brief Softmax le long d'un axe.
			 * @param in   Entrée.
			 * @param out  Sortie.
			 * @param axis Axe (-1 : le dernier).
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Softmax(const NkTensor &in, NkTensor &out, int32 axis = -1);
			/**
			 * @fn LogSoftmax
			 * @brief Logarithme du softmax le long d'un axe.
			 * @param in   Entrée.
			 * @param out  Sortie.
			 * @param axis Axe (-1 : le dernier).
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void LogSoftmax(const NkTensor &in, NkTensor &out, int32 axis = -1);
			/**
			 * @fn Swish
			 * @brief out = in / (1 + exp(-in)) (Swish, aussi appelée SiLU).
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void Swish(const NkTensor &in, NkTensor &out);

			/**
			 * @fn SiLU
			 * @brief Autre nom de Swish.
			 * @param in  Entrée.
			 * @param out Sortie.
			 */
			void SiLU(const NkTensor &in, NkTensor &out) {
				Swish(in, out);
			}

			// ── Normalisations ────────────────────────────────────────────────────────
			/**
			 * @fn LayerNorm
			 * @brief Normalise chaque ligne (dernière dimension) : (in - moyenne) / sqrt(variance + eps) * weight +
			 * bias.
			 * @param in     Entrée.
			 * @param weight Échelle, une par colonne.
			 * @param bias   Décalage, un par colonne.
			 * @param out    Sortie.
			 * @param eps    Terme ajouté à la variance.
			 */
			void LayerNorm(const NkTensor &in, const NkTensor &weight, const NkTensor &bias, NkTensor &out,
						   float32 eps = 1e-5f);

			/**
			 * @fn BatchNorm
			 * @brief Normalisation par lot.
			 * @param in          Entrée.
			 * @param weight      Échelle.
			 * @param bias        Décalage.
			 * @param runningMean Moyenne glissante.
			 * @param runningVar  Variance glissante.
			 * @param out         Sortie.
			 * @param eps         Terme ajouté à la variance.
			 * @param training    Vrai en entraînement.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void BatchNorm(const NkTensor &in, const NkTensor &weight, const NkTensor &bias,
						   const NkTensor &runningMean, const NkTensor &runningVar, NkTensor &out, float32 eps = 1e-5f,
						   bool training = false);

			/**
			 * @fn RMSNorm
			 * @brief Normalisation par la moyenne quadratique.
			 * @param in     Entrée.
			 * @param weight Échelle.
			 * @param out    Sortie.
			 * @param eps    Terme de stabilité.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void RMSNorm(const NkTensor &in, const NkTensor &weight, NkTensor &out, float32 eps = 1e-5f);

			// ── Attention (Transformer) ───────────────────────────────────────────────
			/**
			 * @fn ScaledDotProductAttention
			 * @brief Attention softmax(Q x K^T * scale) x V ; tenseurs [lot, têtes, séquence, d_tête].
			 * @param Q     Requêtes.
			 * @param K     Clés.
			 * @param V     Valeurs.
			 * @param out   Sortie.
			 * @param scale Échelle (0 : 1 / sqrt(d_tête)).
			 * @param mask  Masque (peut être nul).
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void ScaledDotProductAttention(const NkTensor &Q, const NkTensor &K, const NkTensor &V, NkTensor &out,
										   float32 scale = 0.f, const NkTensor *mask = nullptr);

			// ── Embedding ─────────────────────────────────────────────────────────────
			/**
			 * @fn EmbeddingLookup
			 * @brief out[i] = table[indices[i]].
			 * @param table   Table [vocabulaire, dimension].
			 * @param indices Indices [lot, séquence].
			 * @param out     Sortie.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void EmbeddingLookup(const NkTensor &table, const NkTensor &indices, NkTensor &out);

			/**
			 * @fn Dropout
			 * @brief Abandon aléatoire (sans effet hors entraînement).
			 * @param in       Entrée.
			 * @param out      Sortie.
			 * @param rate     Proportion mise à zéro.
			 * @param training Vrai en entraînement.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void Dropout(const NkTensor &in, NkTensor &out, float32 rate = 0.1f, bool training = false);

			// ── Pooling ───────────────────────────────────────────────────────────────
			/**
			 * @fn MaxPool2D
			 * @brief Maximum sur des fenêtres kH x kW.
			 * @param in      Entrée [N, C, H, W].
			 * @param out     Sortie.
			 * @param kH      Hauteur de fenêtre.
			 * @param kW      Largeur de fenêtre.
			 * @param strideH Pas vertical.
			 * @param strideW Pas horizontal.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void MaxPool2D(const NkTensor &in, NkTensor &out, uint32 kH, uint32 kW, uint32 strideH, uint32 strideW);
			/**
			 * @fn AvgPool2D
			 * @brief Moyenne sur des fenêtres kH x kW.
			 * @param in      Entrée [N, C, H, W].
			 * @param out     Sortie.
			 * @param kH      Hauteur de fenêtre.
			 * @param kW      Largeur de fenêtre.
			 * @param strideH Pas vertical.
			 * @param strideW Pas horizontal.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void AvgPool2D(const NkTensor &in, NkTensor &out, uint32 kH, uint32 kW, uint32 strideH, uint32 strideW);
			/**
			 * @fn GlobalAvgPool
			 * @brief Moyenne de chaque canal sur toute l'image ([N,C,H,W] vers [N,C]).
			 * @param in  Entrée.
			 * @param out Sortie.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void GlobalAvgPool(const NkTensor &in, NkTensor &out);

			// ─── Reshape / Slice ─────────────────────────────────────────────────────
			/**
			 * @fn Reshape
			 * @brief Même tampon, autre forme ; aucune copie.
			 * @param t        Tenseur.
			 * @param newShape Nouvelle forme, de même nombre d'éléments (vérifié par assert).
			 * @return Une vue qui partage le tampon de t : ne détruire que l'un des deux.
			 */
			NkTensor Reshape(const NkTensor &t, const NkTensorShape &newShape);
			/**
			 * @fn Copy
			 * @brief Copie le contenu de src dans dst (CopyBuffer de src.NumBytes() octets).
			 * @param src Source.
			 * @param dst Destination, au moins aussi grande.
			 */
			void Copy(const NkTensor &src, NkTensor &dst);

			// =========================================================================
			// Fonctions de perte
			// =========================================================================
			/**
			 * @fn MSELoss
			 * @brief Erreur quadratique moyenne, calculée sur le GPU puis relue.
			 * @param pred   Prédiction.
			 * @param target Cible, de même taille.
			 * @return La somme des carrés des écarts divisée par le nombre d'éléments.
			 */
			float32 MSELoss(const NkTensor &pred, const NkTensor &target);
			/**
			 * @fn MAELoss
			 * @brief Erreur absolue moyenne.
			 * @param pred   Prédiction.
			 * @param target Cible.
			 * @return La perte.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			float32 MAELoss(const NkTensor &pred, const NkTensor &target);
			/**
			 * @fn CrossEntropy
			 * @brief Entropie croisée.
			 * @param logits Scores bruts.
			 * @param labels Étiquettes.
			 * @return La perte.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			float32 CrossEntropy(const NkTensor &logits, const NkTensor &labels);
			/**
			 * @fn BCELoss
			 * @brief Entropie croisée binaire.
			 * @param pred   Probabilités prédites.
			 * @param target Cible.
			 * @return La perte.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			float32 BCELoss(const NkTensor &pred, const NkTensor &target);
			/**
			 * @fn CosineSimilarity
			 * @brief Similarité cosinus de deux tenseurs.
			 * @param A Premier tenseur.
			 * @param B Second tenseur.
			 * @return La similarité.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			float32 CosineSimilarity(const NkTensor &A, const NkTensor &B);

			// =========================================================================
			// Backward pass (gradients)
			// =========================================================================
			/**
			 * @fn ReLUBackward
			 * @brief Gradient de ReLU : gradIn = gradOut là où out > 0, sinon 0.
			 * @param out     Sortie de ReLU.
			 * @param gradOut Gradient reçu.
			 * @param gradIn  Gradient rendu.
			 */
			void ReLUBackward(const NkTensor &out, const NkTensor &gradOut, NkTensor &gradIn);

			/**
			 * @fn MatMulBackward
			 * @brief Gradient du produit matriciel : gradA = gradC x B^T, gradB = A^T x gradC.
			 * @param A     Matrice de gauche du produit.
			 * @param B     Matrice de droite du produit.
			 * @param gradC Gradient reçu.
			 * @param gradA Gradient pour A.
			 * @param gradB Gradient pour B.
			 */
			void MatMulBackward(const NkTensor &A, const NkTensor &B, const NkTensor &gradC, NkTensor &gradA,
								NkTensor &gradB);

			/**
			 * @fn LayerNormBackward
			 * @brief Gradient de LayerNorm.
			 * @param in         Entrée de la normalisation.
			 * @param weight     Échelle.
			 * @param gradOut    Gradient reçu.
			 * @param eps        Terme ajouté à la variance.
			 * @param gradIn     Gradient pour l'entrée.
			 * @param gradWeight Gradient pour l'échelle.
			 * @param gradBias   Gradient pour le décalage.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void LayerNormBackward(const NkTensor &in, const NkTensor &weight, const NkTensor &gradOut, float32 eps,
								   NkTensor &gradIn, NkTensor &gradWeight, NkTensor &gradBias);

			/**
			 * @fn SoftmaxCrossEntropyBackward
			 * @brief Gradient fusionné softmax + entropie croisée : (softmax - étiquette) / taille du lot.
			 * @param logits     Scores bruts [lot, classes].
			 * @param labels     Étiquettes.
			 * @param gradLogits Gradient rendu.
			 */
			void SoftmaxCrossEntropyBackward(const NkTensor &logits, const NkTensor &labels, NkTensor &gradLogits);

			// =========================================================================
			// Optimiseurs
			// =========================================================================
			/**
			 * @struct AdamConfig
			 * @brief Réglages d'AdamW : pas d'apprentissage, beta1, beta2, epsilon, décroissance des poids.
			 */
			struct AdamConfig {
					float32 lr = 1e-3f; ///< pas d'apprentissage
					float32 beta1 = 0.9f; ///< décroissance de la moyenne des gradients
					float32 beta2 = 0.999f; ///< décroissance de la moyenne des carrés des gradients
					float32 eps = 1e-8f; ///< terme ajouté au dénominateur, pour la stabilité
					float32 weightDecay = 0.01f; ///< AdamW weight decay
			};

			/**
			 * @struct AdamState
			 * @brief État d'AdamW pour un paramètre : premier et second moments, et le numéro du pas.
			 */
			struct AdamState {
					NkTensor m;	  ///< premier moment (momentum)
					NkTensor v;	  ///< deuxième moment (variance)
					uint32 t = 0; ///< pas de temps (pour la correction du biais)
			};

			/**
			 * @fn CreateAdamState
			 * @brief Crée l'état d'AdamW d'un paramètre : deux tenseurs de sa forme, mis à zéro.
			 * @param param Paramètre.
			 * @return L'état ; à libérer par DestroyAdamState.
			 */
			AdamState CreateAdamState(const NkTensor &param);
			/**
			 * @fn DestroyAdamState
			 * @brief Détruit les deux moments et remet le pas à zéro.
			 * @param state État.
			 */
			void DestroyAdamState(AdamState &state);

			/**
			 * @fn AdamWStep
			 * @brief Un pas d'AdamW sur place : param *= 1 - lr * wd, mise à jour des moments, correction du biais,
			 * puis param -= lr * m_corrigé / (sqrt(v_corrigé) + eps).
			 * @param param Paramètre, modifié.
			 * @param grad  Son gradient.
			 * @param state État ; state.t avance de 1.
			 * @param cfg   Réglages.
			 */
			void AdamWStep(NkTensor &param, const NkTensor &grad, AdamState &state, const AdamConfig &cfg);

			/**
			 * @struct SGDConfig
			 * @brief Réglages de la descente de gradient : pas, inertie, décroissance des poids.
			 */
			struct SGDConfig {
					/// @brief pas d'apprentissage, inertie et décroissance des poids
					float32 lr = 0.01f, momentum = 0.9f, weightDecay = 0.f;
			};

			/**
			 * @struct SGDState
			 * @brief État de la descente de gradient : la vitesse d'un paramètre.
			 */
			struct SGDState {
					NkTensor velocity; ///< vitesse du paramètre
			};

			/**
			 * @fn CreateSGDState
			 * @brief Crée l'état de descente de gradient d'un paramètre.
			 * @param param Paramètre.
			 * @return L'état.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			SGDState CreateSGDState(const NkTensor &param);
			/**
			 * @fn SGDStep
			 * @brief Un pas de descente de gradient avec inertie.
			 * @param param Paramètre, modifié.
			 * @param grad  Son gradient.
			 * @param state État.
			 * @param cfg   Réglages.
			 * @note Déclarée mais pas implantée : un appel ne se lie pas.
			 */
			void SGDStep(NkTensor &param, const NkTensor &grad, SGDState &state, const SGDConfig &cfg);

			// =========================================================================
			// Utilitaires
			// =========================================================================
			/**
			 * @fn Sync
			 * @brief Attend que le périphérique ait tout fini (WaitIdle).
			 */
			void Sync();

			/**
			 * @struct TensorStats
			 * @brief Statistiques d'un tenseur : minimum, maximum, moyenne et écart type (de population).
			 */
			struct TensorStats {
					float32 min, max, mean, std; ///< minimum, maximum, moyenne et écart type
			};

			/**
			 * @fn ComputeStats
			 * @brief Relit le tenseur sur le CPU et calcule ses statistiques.
			 * @param t Tenseur, non vide.
			 * @return Les statistiques.
			 */
			TensorStats ComputeStats(const NkTensor &t);

			/**
			 * @fn PrintTensor
			 * @brief Écrit dans le journal (niveau info) le nom, la forme et les premières valeurs d'un tenseur.
			 * @param t        Tenseur.
			 * @param maxElems Nombre de valeurs au plus.
			 * @param prefix   Texte écrit devant.
			 */
			void PrintTensor(const NkTensor &t, uint32 maxElems = 16, const char *prefix = "");

			/**
			 * @fn AllClose
			 * @brief Dit si deux tenseurs sont proches : |a - b| <= atol + rtol * |b| pour chaque élément.
			 * @param A    Premier tenseur.
			 * @param B    Second tenseur, référence de l'écart relatif.
			 * @param atol Tolérance absolue.
			 * @param rtol Tolérance relative.
			 * @return Faux si les formes diffèrent ou si un élément dépasse.
			 */
			bool AllClose(const NkTensor &A, const NkTensor &B, float32 atol = 1e-4f, float32 rtol = 1e-4f);

			/**
			 * @fn GetOrCompilePipeline
			 * @brief Rend le pipeline de calcul rangé sous une clé, ou compile la source GLSL et le crée.
			 * @param key     Clé du cache.
			 * @param glslSrc Source GLSL du nuanceur de calcul.
			 * @return Le pipeline ; nul si la compilation du nuanceur échoue.
			 */
			NkPipelineHandle GetOrCompilePipeline(const char *key, const char *glslSrc);

		private:
			// ── Dispatch helper (calcule les groupes depuis le nombre d'éléments) ─────
			void Dispatch1D(NkICommandBuffer *cmd, NkPipelineHandle pipe, uint32 n, uint32 groupSize = 256);

			// ── Bind un tenseur comme SSBO sur un binding donné ──────────────────────
			void BindTensor(NkDescSetHandle set, uint32 binding, const NkTensor &t);

			NkIDevice *mDevice = nullptr;
			bool mReady = false;

			// Cache des pipelines compilés (key=nom de l'opération)
			struct PipelineCache {
					NkShaderHandle shader;
					NkPipelineHandle pipeline;
			};

			NkUnorderedMap<NkString, PipelineCache> mPipelineCache;

			// Layout des descriptors (2 SSBO input + 1 SSBO output par défaut)
			NkDescSetHandle mDefaultLayout;

			// Buffer scratch pour les réductions (loss, stats)
			NkTensor mScratch;
	};

	// =============================================================================
	// Shaders GLSL compute pour chaque opération (dans des namespaces séparés)
	// =============================================================================
	namespace NkMLShaders {

		// ── MatMul (tuile 16×16 pour la localité cache) ───────────────────────────────
		/**
		 * @fn MatMul
		 * @brief Source GLSL 430 du produit matriciel par tuiles de 16 x 16 en mémoire partagée.
		 * @return La source, statique.
		 */
		inline const char *MatMul() {
			return R"(
        #version 430
        layout(local_size_x=16, local_size_y=16) in;

        layout(std430, binding=0) readonly  buffer A { float a[]; };
        layout(std430, binding=1) readonly  buffer B { float b[]; };
        layout(std430, binding=2) writeonly buffer C { float c[]; };

        uniform int M, N, K;
        uniform float alpha;   // scalaire de A×B
        uniform int transA, transB;

        shared float tileA[16][16];
        shared float tileB[16][16];

        void main() {
            uint row = gl_GlobalInvocationID.y;
            uint col = gl_GlobalInvocationID.x;
            float sum = 0.0;

            for (int t=0; t<(K+15)/16; t++) {
                // Charger les tuiles en shared memory
                uint aRow = transA==0 ? row          : t*16+gl_LocalInvocationID.x;
                uint aCol = transA==0 ? t*16+gl_LocalInvocationID.x : row;
                uint bRow = transB==0 ? t*16+gl_LocalInvocationID.y : col;
                uint bCol = transB==0 ? col          : t*16+gl_LocalInvocationID.y;

                tileA[gl_LocalInvocationID.y][gl_LocalInvocationID.x] =
                    (aRow<uint(M) && aCol<uint(K)) ? a[aRow*K+aCol] : 0.0;
                tileB[gl_LocalInvocationID.y][gl_LocalInvocationID.x] =
                    (bRow<uint(K) && bCol<uint(N)) ? b[bRow*N+bCol] : 0.0;

                barrier();
                for (int k=0; k<16; k++) sum += tileA[gl_LocalInvocationID.y][k]
                                            * tileB[k][gl_LocalInvocationID.x];
                barrier();
            }
            if (row<uint(M) && col<uint(N))
                c[row*N+col] = alpha * sum;
        }
        )";
		}

		// ── MatMulAdd (GEMM + bias) ───────────────────────────────────────────────────
		/**
		 * @fn MatMulAdd
		 * @brief Source GLSL 430 du produit matriciel plus biais.
		 * @return La source, statique.
		 * @note NkMLContext::MatMulAdd ne s'en sert pas : il enchaîne MatMul et un nuanceur d'ajout du biais.
		 */
		inline const char *MatMulAdd() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer A    { float a[]; };
        layout(std430,binding=1) readonly  buffer B    { float b[]; };
        layout(std430,binding=2) readonly  buffer Bias { float bias[]; };
        layout(std430,binding=3) writeonly buffer C    { float c[]; };
        uniform int M,N,K;
        shared float tileA[16][16];
        shared float tileB[16][16];
        void main(){
            uint row=gl_GlobalInvocationID.y, col=gl_GlobalInvocationID.x;
            float sum=0;
            for(int t=0;t<(K+15)/16;t++){
                tileA[gl_LocalInvocationID.y][gl_LocalInvocationID.x]=
                    (row<uint(M)&&t*16+gl_LocalInvocationID.x<uint(K))?a[row*K+t*16+gl_LocalInvocationID.x]:0;
                tileB[gl_LocalInvocationID.y][gl_LocalInvocationID.x]=
                    (t*16+gl_LocalInvocationID.y<uint(K)&&col<uint(N))?b[(t*16+gl_LocalInvocationID.y)*N+col]:0;
                barrier();
                for(int k=0;k<16;k++) sum+=tileA[gl_LocalInvocationID.y][k]*tileB[k][gl_LocalInvocationID.x];
                barrier();
            }
            if(row<uint(M)&&col<uint(N)) c[row*N+col]=sum+(col<uint(N)?bias[col]:0);
        }
        )";
		}

		// ── ReLU ─────────────────────────────────────────────────────────────────────
		/**
		 * @fn ReLU
		 * @brief Source GLSL 430 de ReLU, élément par élément.
		 * @return La source, statique.
		 */
		inline const char *ReLU() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer In  { float x[]; };
        layout(std430,binding=1) writeonly buffer Out { float y[]; };
        uniform uint n;
        void main(){ uint i=gl_GlobalInvocationID.x; if(i<n) y[i]=max(0.0,x[i]); }
        )";
		}

		// ── GELU (exact) ──────────────────────────────────────────────────────────────
		/**
		 * @fn GELU
		 * @brief Source GLSL 430 de GELU exacte : x * 0,5 * (1 + erf(x / sqrt(2))).
		 * @return La source, statique.
		 */
		inline const char *GELU() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer In  { float x[]; };
        layout(std430,binding=1) writeonly buffer Out { float y[]; };
        uniform uint n;
        // GELU exact : x * 0.5 * (1 + erf(x/sqrt(2)))
        void main(){
            uint i=gl_GlobalInvocationID.x;
            if(i<n){ float v=x[i]; y[i]=v*0.5*(1.0+erf(v*0.70710678)); }
        }
        )";
		}

		// ── Sigmoid ───────────────────────────────────────────────────────────────────
		/**
		 * @fn Sigmoid
		 * @brief Source GLSL 430 de la sigmoïde, élément par élément.
		 * @return La source, statique.
		 */
		inline const char *Sigmoid() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer In  { float x[]; };
        layout(std430,binding=1) writeonly buffer Out { float y[]; };
        uniform uint n;
        void main(){ uint i=gl_GlobalInvocationID.x; if(i<n) y[i]=1.0/(1.0+exp(-x[i])); }
        )";
		}

		// ── Softmax (réduction par ligne) ────────────────────────────────────────────
		/**
		 * @fn Softmax
		 * @brief Source GLSL 430 du softmax par ligne (maximum, somme des exponentielles, normalisation).
		 * @return La source, statique.
		 * @note Aucune fonction de NkMLContext ne s'en sert : NkMLContext::Softmax n'est pas implantée.
		 */
		inline const char *Softmax() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer In  { float x[]; };
        layout(std430,binding=1) writeonly buffer Out { float y[]; };
        uniform uint rows, cols;
        shared float smax, ssum;
        void main(){
            uint row=gl_WorkGroupID.x;
            if(row>=rows) return;
            uint base=row*cols;
            // Pass 1 : max (pour stabilité numérique)
            float lmax=-1e30;
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256) lmax=max(lmax,x[base+c]);
            // Réduction dans le warp
            for(int s=128;s>0;s>>=1) { barrier(); float v=subgroupShuffle(lmax,gl_LocalInvocationID.x^uint(s)); lmax=max(lmax,v); }
            if(gl_LocalInvocationID.x==0) smax=lmax;
            barrier();
            // Pass 2 : sum exp
            float lsum=0;
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256) lsum+=exp(x[base+c]-smax);
            for(int s=128;s>0;s>>=1){ barrier(); lsum+=subgroupShuffle(lsum,gl_LocalInvocationID.x^uint(s)); }
            if(gl_LocalInvocationID.x==0) ssum=lsum;
            barrier();
            // Pass 3 : normalise
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256) y[base+c]=exp(x[base+c]-smax)/ssum;
        }
        )";
		}

		// ── LayerNorm ─────────────────────────────────────────────────────────────────
		/**
		 * @fn LayerNorm
		 * @brief Source GLSL 430 de LayerNorm, un groupe de travail par ligne.
		 * @return La source, statique.
		 */
		inline const char *LayerNorm() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer In     { float x[]; };
        layout(std430,binding=1) readonly  buffer Weight { float w[]; };
        layout(std430,binding=2) readonly  buffer Bias2  { float b[]; };
        layout(std430,binding=3) writeonly buffer Out    { float y[]; };
        uniform uint rows, cols;
        uniform float eps;
        shared float smean, svar;
        void main(){
            uint row=gl_WorkGroupID.x; if(row>=rows) return;
            uint base=row*cols;
            float lmean=0,lvar=0;
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256) lmean+=x[base+c];
            // reduce mean
            for(int s=128;s>0;s>>=1){ barrier(); lmean+=subgroupShuffle(lmean,gl_LocalInvocationID.x^uint(s)); }
            if(gl_LocalInvocationID.x==0) smean=lmean/float(cols);
            barrier();
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256){ float d=x[base+c]-smean; lvar+=d*d; }
            for(int s=128;s>0;s>>=1){ barrier(); lvar+=subgroupShuffle(lvar,gl_LocalInvocationID.x^uint(s)); }
            if(gl_LocalInvocationID.x==0) svar=lvar/float(cols);
            barrier();
            float invstd=1.0/sqrt(svar+eps);
            for(uint c=gl_LocalInvocationID.x;c<cols;c+=256)
                y[base+c]=(x[base+c]-smean)*invstd*w[c]+b[c];
        }
        )";
		}

		// ── AdamW step ────────────────────────────────────────────────────────────────
		/**
		 * @fn AdamWStep
		 * @brief Source GLSL 430 d'un pas d'AdamW (décroissance des poids, moments, correction du biais).
		 * @return La source, statique.
		 */
		inline const char *AdamWStep() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) buffer Param { float param[]; };
        layout(std430,binding=1) readonly buffer Grad { float grad[]; };
        layout(std430,binding=2) buffer M1    { float m[]; };  // premier moment
        layout(std430,binding=3) buffer V1    { float v[]; };  // deuxième moment
        uniform uint n;
        uniform float lr, beta1, beta2, eps, wd, beta1t, beta2t; // beta1^t, beta2^t
        void main(){
            uint i=gl_GlobalInvocationID.x; if(i>=n) return;
            float g=grad[i];
            // Weight decay (AdamW : appliqué sur param avant la mise à jour Adam)
            param[i]*=(1.0-lr*wd);
            // Moments
            m[i]=beta1*m[i]+(1.0-beta1)*g;
            v[i]=beta2*v[i]+(1.0-beta2)*g*g;
            // Bias correction
            float mh=m[i]/(1.0-beta1t);
            float vh=v[i]/(1.0-beta2t);
            param[i]-=lr*mh/(sqrt(vh)+eps);
        }
        )";
		}

		// ── MSE Loss (réduction) ─────────────────────────────────────────────────────
		/**
		 * @fn MSELoss
		 * @brief Source GLSL 430 de la somme des carrés des écarts, réduite par groupe en mémoire partagée.
		 * @return La source, statique.
		 * @note Le total se fait par atomicAdd sur un float, que le GLSL 430 de base ne connaît pas (il faut
		 *       l'extension des atomiques flottants) ; la source ne la déclare pas.
		 */
		inline const char *MSELoss() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer Pred   { float pred[]; };
        layout(std430,binding=1) readonly  buffer Target { float tgt[]; };
        layout(std430,binding=2) buffer    Result        { float result[]; };
        uniform uint n;
        shared float ssum[256];
        void main(){
            uint i=gl_GlobalInvocationID.x;
            float d=i<n ? pred[i]-tgt[i] : 0.0;
            ssum[gl_LocalInvocationID.x]=d*d;
            barrier();
            for(uint s=128;s>0;s>>=1){ if(gl_LocalInvocationID.x<s) ssum[gl_LocalInvocationID.x]+=ssum[gl_LocalInvocationID.x+s]; barrier(); }
            if(gl_LocalInvocationID.x==0) atomicAdd(result[0],ssum[0]);
        }
        )";
		}

		// ── SoftmaxCrossEntropy Backward ─────────────────────────────────────────────
		/**
		 * @fn CrossEntropyBackward
		 * @brief Source GLSL 430 du gradient fusionné softmax + entropie croisée : (p - étiquette) / taille du lot.
		 * @return La source, statique.
		 */
		inline const char *CrossEntropyBackward() {
			return R"(
        #version 430
        layout(local_size_x=256) in;
        layout(std430,binding=0) readonly  buffer Logits { float logits[]; };
        layout(std430,binding=1) readonly  buffer Labels { float labels[]; };
        layout(std430,binding=2) writeonly buffer GradOut{ float grad[]; };
        uniform uint n, num_classes, batch_size;
        void main(){
            uint i=gl_GlobalInvocationID.x; if(i>=n) return;
            uint b=i/num_classes, c=i%num_classes;
            // Softmax en ligne (simplifié — en pratique on pré-calcule)
            float mx=logits[b*num_classes];
            for(uint j=0;j<num_classes;j++) mx=max(mx,logits[b*num_classes+j]);
            float s=0;
            for(uint j=0;j<num_classes;j++) s+=exp(logits[b*num_classes+j]-mx);
            float p=exp(logits[i]-mx)/s;
            grad[i]=(p-labels[i])/float(batch_size);
        }
        )";
		}

	} // namespace NkMLShaders

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKML_H__
