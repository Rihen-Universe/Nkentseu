---
titre: Migration de NKRenderer : anciens et nouveaux noms
resume: Les anciens noms de NKRenderer et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkrenderer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `renderer::pontoidn` | `renderer::oidnbridge` | espace de noms |
| `renderer::NkRefletsEcran` | `renderer::NkScreenReflections` | classe |
| `renderer::NkRendHandle` | `renderer::NkRenderHandle` | classe |
| `renderer::NkRrLumiereVive` | `renderer::NkRrLiveLight` | classe |
| `renderer::NkVoxelRayons` | `renderer::NkVoxelRadii` | classe |
| `renderer::matgraph::detail::NkMatEtageSortie` | `renderer::matgraph::detail::NkMatOutputStage` | structure |
| `renderer::matgraph::detail::NkMatNoeudIndisponible` | `renderer::matgraph::detail::NkMatUnavailableNode` | structure |
| `renderer::matgraph::detail::NkMatValeurCPU` | `renderer::matgraph::detail::NkMatCPUValue` | structure |
| `renderer::matgraph::NkMatCanal` | `renderer::matgraph::NkMatChannel` | structure |
| `renderer::matgraph::NkMatSortieMateriau` | `renderer::matgraph::NkMatMaterialOutput` | structure |
| `renderer::NkAdCritere` | `renderer::NkAdCriterion` | structure |
| `renderer::NkArgileReglages` | `renderer::NkClaySettings` | structure |
| `renderer::NkClBanc` | `renderer::NkClBench` | structure |
| `renderer::NkClMaillage` | `renderer::NkClMesh` | structure |
| `renderer::NkClReglages` | `renderer::NkClSettings` | structure |
| `renderer::NkCourbePoint` | `renderer::NkCurvePoint` | structure |
| `renderer::NkCourbeTons` | `renderer::NkToneCurve` | structure |
| `renderer::NkCreatureCriteres` | `renderer::NkCreatureCriteria` | structure |
| `renderer::NkCreatureMesure` | `renderer::NkCreatureMetrics` | structure |
| `renderer::NkCreatureVolumesRapport` | `renderer::NkCreatureVolumesReport` | structure |
| `renderer::NkDenoiseBilan` | `renderer::NkDenoiseSummary` | structure |
| `renderer::NkEnvironmentSystem::NkIBLDiffere` | `renderer::NkEnvironmentSystem::NkIBLDeferred` | structure |
| `renderer::NkEtalonnage` | `renderer::NkColorGrading` | structure |
| `renderer::NkEtalonnagePixel` | `renderer::NkColorGradingPixel` | structure |
| `renderer::NkFamilleParams` | `renderer::NkFamilyParams` | structure |
| `renderer::NkFamillePiece` | `renderer::NkFamilyPart` | structure |
| `renderer::NkFilmRendu` | `renderer::NkRenderFilm` | structure |
| `renderer::NkFinition` | `renderer::NkFinish` | structure |
| `renderer::NkHosekCiel` | `renderer::NkHosekSky` | structure |
| `renderer::NkIsolesRapport` | `renderer::NkIsolatedReport` | structure |
| `renderer::NkLissageAretesParams` | `renderer::NkEdgeSmoothingParams` | structure |
| `renderer::NkLissageRapport` | `renderer::NkSmoothingReport` | structure |
| `renderer::NkMatiereParams` | `renderer::NkProcMaterialParams` | structure |
| `renderer::NkMLSRapport` | `renderer::NkMLSReport` | structure |
| `renderer::NkPhotoJeu` | `renderer::NkPhotoSet` | structure |
| `renderer::NkR32AdresseFace` | `renderer::NkR32FaceAddress` | structure |
| `renderer::NkR32AdresseSommet` | `renderer::NkR32VertexAddress` | structure |
| `renderer::NkR32Etat` | `renderer::NkR32State` | structure |
| `renderer::NkR32Groupe` | `renderer::NkR32Group` | structure |
| `renderer::NkR32Lignee` | `renderer::NkR32Lineage` | structure |
| `renderer::NkR32Origine` | `renderer::NkR32Origin` | structure |
| `renderer::NkR32Os` | `renderer::NkR32Bone` | structure |
| `renderer::NkR32Peau` | `renderer::NkR32Skin` | structure |
| `renderer::NkR32Pile` | `renderer::NkR32Stack` | structure |
| `renderer::NkR32Repere` | `renderer::NkR32Frame` | structure |
| `renderer::NkR32Resultat` | `renderer::NkR32Result` | structure |
| `renderer::NkRefletsEcran::BlocPasse` | `renderer::NkScreenReflections::PassBlock` | structure |
| `renderer::NkRrAmbiantTempsReel` | `renderer::NkRrRealtimeAmbient` | structure |
| `renderer::NkRrBilanChargement` | `renderer::NkRrLoadSummary` | structure |
| `renderer::NkRrBilanCuisson` | `renderer::NkRrBakeSummary` | structure |
| `renderer::NkRrBilanImage` | `renderer::NkRrImageSummary` | structure |
| `renderer::NkRrBilanPlacement` | `renderer::NkRrPlacementSummary` | structure |
| `renderer::NkRrChoixSondes` | `renderer::NkRrProbeChoice` | structure |
| `renderer::NkRrEffetAmbiance` | `renderer::NkRrAmbianceEffect` | structure |
| `renderer::NkRrEmpreinte` | `renderer::NkRrFingerprint` | structure |
| `renderer::NkRrGrille` | `renderer::NkRrGrid` | structure |
| `renderer::NkRrLumierePrecalculee` | `renderer::NkRrBakedLight` | structure |
| `renderer::NkRrLumiereVive::Bilan` | `renderer::NkRrLiveLight::Summary` | structure |
| `renderer::NkRrLumiereVive::Etat` | `renderer::NkRrLiveLight::State` | structure |
| `renderer::NkRrMatiere` | `renderer::NkRrMaterial` | structure |
| `renderer::NkRrMorceau` | `renderer::NkRrPiece` | structure |
| `renderer::NkRrNuitTempsReel` | `renderer::NkRrRealtimeNight` | structure |
| `renderer::NkRrPrecalculApplique` | `renderer::NkRrPrecomputeApplied` | structure |
| `renderer::NkRrReglagesImage` | `renderer::NkRrImageSettings` | structure |
| `renderer::NkRrReglagesImage::Brume` | `renderer::NkRrImageSettings::FogSettings` | structure |
| `renderer::NkRrReglagesImage::Ombres` | `renderer::NkRrImageSettings::ShadowSettings` | structure |
| `renderer::NkRrReglagesPrecalcul` | `renderer::NkRrPrecomputeSettings` | structure |
| `renderer::NkRrScenePreparee` | `renderer::NkRrPreparedScene` | structure |
| `renderer::NkRrSoleilTempsReel` | `renderer::NkRrRealtimeSun` | structure |
| `renderer::NkRrSondesDemande` | `renderer::NkRrProbesRequest` | structure |
| `renderer::NkRrSondesGPU` | `renderer::NkRrGpuProbes` | structure |
| `renderer::NkRrVue` | `renderer::NkRrView` | structure |
| `renderer::NkRrVueProgressive` | `renderer::NkRrProgressiveView` | structure |
| `renderer::NkScAttribue` | `renderer::NkScAssigned` | structure |
| `renderer::NkScAttribution::Interne` | `renderer::NkScAttribution::Internal` | structure |
| `renderer::NkScLampePiece` | `renderer::NkScRoomLamp` | structure |
| `renderer::NkSdGrille` | `renderer::NkSdGrid` | structure |
| `renderer::NkSdReglages` | `renderer::NkSdSettings` | structure |
| `renderer::NkSrReglages` | `renderer::NkSrSettings` | structure |
| `renderer::NkTcPaquet` | `renderer::NkTcPacket` | structure |
| `renderer::NkTcReglages` | `renderer::NkTcSettings` | structure |
| `renderer::NkTerrainPoids` | `renderer::NkTerrainWeights` | structure |
| `renderer::NkTerrainSable` | `renderer::NkTerrainSand` | structure |
| `renderer::NkTerrainSableParams` | `renderer::NkTerrainSandParams` | structure |
| `renderer::NkUVAutoBilan` | `renderer::NkUVAutoSummary` | structure |
| `renderer::NkVoxelRayons::Touche` | `renderer::NkVoxelRadii::Hit` | structure |
| `renderer::NkVxBilan` | `renderer::NkVxSummary` | structure |
| `renderer::NkVxCiel` | `renderer::NkVxSky` | structure |
| `renderer::NkVxReglages` | `renderer::NkVxSettings` | structure |
| `renderer::matgraph::NkMatPointsErreur` | `renderer::matgraph::NkMatPointsError` | énumération |
| `renderer::matgraph::NkMatRegistreErreur` | `renderer::matgraph::NkMatRegistryError` | énumération |
| `renderer::NkCreaturePoids` | `renderer::NkCreatureWeights` | énumération |
| `renderer::NkFamilleLiaison` | `renderer::NkJointFamily` | énumération |
| `renderer::NkMatiere` | `renderer::NkProcMaterial` | énumération |
| `renderer::NkMatiereClasse` | `renderer::NkMaterialClass` | énumération |
| `renderer::NkOperateurTons` | `renderer::NkToneOperator` | énumération |
| `renderer::NkPostProcessStack::NkBlitCible` | `renderer::NkPostProcessStack::NkBlitTarget` | énumération |
| `renderer::NkR32Lieu` | `renderer::NkR32Place` | énumération |
| `renderer::NkR32LigneeType` | `renderer::NkR32LineageType` | énumération |
| `renderer::NkR32Statut` | `renderer::NkR32Status` | énumération |
| `renderer::NkR32Verbe` | `renderer::NkR32Verb` | énumération |
| `renderer::NkRrLecture` | `renderer::NkRrRead` | énumération |
| `renderer::NkRrLumiereVive::Cout` | `renderer::NkRrLiveLight::Cost` | énumération |
| `renderer::NkRrLumiereVive::Etape` | `renderer::NkRrLiveLight::Stage` | énumération |
| `renderer::NkRrNiveauImage` | `renderer::NkRrImageLevel` | énumération |
| `renderer::NkRrOrigine` | `renderer::NkRrOrigin` | énumération |
| `renderer::NkRrPartImage` | `renderer::NkRrImagePart` | énumération |
| `renderer::NkSableStatut` | `renderer::NkSandStatus` | énumération |
| `renderer::NkStyleRendu` | `renderer::NkRenderLook` | énumération |
| `renderer::NkTerrainCouche` | `renderer::NkTerrainLayer` | énumération |
| `renderer::NkTerrainStatut` | `renderer::NkTerrainStatus` | énumération |
| `renderer::NkUVRefus` | `renderer::NkUVRefusal` | énumération |
| `renderer::NkVoxelForme` | `renderer::NkVoxelShape` | énumération |
| `renderer::matgraph::NkMatGraphError::Cycle` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Cycle` | valeur d'énumération |
| `renderer::matgraph::NkMatGraphError::MultipleOutput` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Multiple_Output` | valeur d'énumération |
| `renderer::matgraph::NkMatGraphError::NoOutput` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_No_Output` | valeur d'énumération |
| `renderer::matgraph::NkMatGraphError::Ok` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_OK` | valeur d'énumération |
| `renderer::matgraph::NkMatGraphError::OutputUnlinked` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Output_Unlinked` | valeur d'énumération |
| `renderer::matgraph::NkMatGraphError::UnknownNodeType` | `renderer::matgraph::NkMatGraphError::NK_MatGraphError_Unknown_Node_Type` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::Absente` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Missing` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::MalFormee` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Malformed` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::NonTriee` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Unsorted` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::Ok` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_OK` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::PasAssez` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Not_Enough` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::PositionsEgales` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Equal_Positions` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::TropDElements` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Too_Many_Elements` | valeur d'énumération |
| `renderer::matgraph::NkMatPointsErreur::Vide` | `renderer::matgraph::NkMatPointsError::NK_MatPointsError_Empty` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::DejaEnregistre` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Already_Registered` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::DejaStatique` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Already_Static` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::NomTropLong` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Name_Too_Long` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::NomVide` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Name_Empty` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::Ok` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_OK` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::Plein` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Full` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::SansPrise` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_No_Socket` | valeur d'énumération |
| `renderer::matgraph::NkMatRegistreErreur::TropDePrises` | `renderer::matgraph::NkMatRegistryError::NK_MatRegistryError_Too_Many_Sockets` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_ALBEDO` | `renderer::NkAIChannel::NK_AIChannel_Albedo` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_COLOR` | `renderer::NkAIChannel::NK_AIChannel_Color` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_CUSTOM` | `renderer::NkAIChannel::NK_AIChannel_Custom` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_DEPTH` | `renderer::NkAIChannel::NK_AIChannel_Depth` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_INSTANCE_ID` | `renderer::NkAIChannel::NK_AIChannel_Instance_ID` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_MOTION` | `renderer::NkAIChannel::NK_AIChannel_Motion` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_NONE` | `renderer::NkAIChannel::NK_AIChannel_None` | valeur d'énumération |
| `renderer::NkAIChannel::NK_AI_NORMAL` | `renderer::NkAIChannel::NK_AIChannel_Normal` | valeur d'énumération |
| `renderer::NkAIDataFormat::NK_AI_FP16` | `renderer::NkAIDataFormat::NK_AIDataFormat_FP16` | valeur d'énumération |
| `renderer::NkAIDataFormat::NK_AI_FP32` | `renderer::NkAIDataFormat::NK_AIDataFormat_FP32` | valeur d'énumération |
| `renderer::NkAIDataFormat::NK_AI_UINT8` | `renderer::NkAIDataFormat::NK_AIDataFormat_Uint8` | valeur d'énumération |
| `renderer::NkBlendMode::NK_ADDITIVE` | `renderer::NkBlendMode::NK_BlendMode_Additive` | valeur d'énumération |
| `renderer::NkBlendMode::NK_ALPHA` | `renderer::NkBlendMode::NK_BlendMode_Alpha` | valeur d'énumération |
| `renderer::NkBlendMode::NK_MULTIPLY` | `renderer::NkBlendMode::NK_BlendMode_Multiply` | valeur d'énumération |
| `renderer::NkBlendMode::NK_OPAQUE` | `renderer::NkBlendMode::NK_BlendMode_Opaque` | valeur d'énumération |
| `renderer::NkBlendMode::NK_PREMULT` | `renderer::NkBlendMode::NK_BlendMode_Premult` | valeur d'énumération |
| `renderer::NkBlendMode::NK_SCREEN` | `renderer::NkBlendMode::NK_BlendMode_Screen` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_BAD_NUMBER` | `renderer::NkBrushParse::NK_BrushParse_Err_Bad_Number` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_MAGIC` | `renderer::NkBrushParse::NK_BrushParse_Err_Magic` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_NO_NAME` | `renderer::NkBrushParse::NK_BrushParse_Err_No_Name` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_OUT_OF_RANGE` | `renderer::NkBrushParse::NK_BrushParse_Err_Out_Of_Range` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_UNKNOWN_FALLOFF` | `renderer::NkBrushParse::NK_BrushParse_Err_Unknown_Falloff` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_UNKNOWN_OP` | `renderer::NkBrushParse::NK_BrushParse_Err_Unknown_Op` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_ERR_VERSION` | `renderer::NkBrushParse::NK_BrushParse_Err_Version` | valeur d'énumération |
| `renderer::NkBrushParse::NK_BRUSH_OK` | `renderer::NkBrushParse::NK_BrushParse_OK` | valeur d'énumération |
| `renderer::NkCreaturePoids::Nk_CreaturePoids_Construction` | `renderer::NkCreatureWeights::NK_CreatureWeights_Construction` | valeur d'énumération |
| `renderer::NkCreaturePoids::Nk_CreaturePoids_Rigide` | `renderer::NkCreatureWeights::NK_CreatureWeights_Rigid` | valeur d'énumération |
| `renderer::NkCreatureSkinning::Nk_CreatureSkinning_Lineaire` | `renderer::NkCreatureSkinning::NK_CreatureSkinning_Lineaire` | valeur d'énumération |
| `renderer::NkCreatureSkinning::Nk_CreatureSkinning_QuaternionsDuaux` | `renderer::NkCreatureSkinning::NK_CreatureSkinning_Quaternions_Duaux` | valeur d'énumération |
| `renderer::NkCullMode::NK_BACK` | `renderer::NkCullMode::NK_CullMode_Back` | valeur d'énumération |
| `renderer::NkCullMode::NK_FRONT` | `renderer::NkCullMode::NK_CullMode_Front` | valeur d'énumération |
| `renderer::NkCullMode::NK_NONE` | `renderer::NkCullMode::NK_CullMode_None` | valeur d'énumération |
| `renderer::NkCullResult::NK_CULLED_BACKFACE` | `renderer::NkCullResult::NK_CullResult_Culled_Backface` | valeur d'énumération |
| `renderer::NkCullResult::NK_CULLED_DISTANCE` | `renderer::NkCullResult::NK_CullResult_Culled_Distance` | valeur d'énumération |
| `renderer::NkCullResult::NK_CULLED_FRUSTUM` | `renderer::NkCullResult::NK_CullResult_Culled_Frustum` | valeur d'énumération |
| `renderer::NkCullResult::NK_CULLED_OCCLUSION` | `renderer::NkCullResult::NK_CullResult_Culled_Occlusion` | valeur d'énumération |
| `renderer::NkCullResult::NK_VISIBLE` | `renderer::NkCullResult::NK_CullResult_Visible` | valeur d'énumération |
| `renderer::NkDenoiserBackend::NK_DENOISE_AUTO` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_Auto` | valeur d'énumération |
| `renderer::NkDenoiserBackend::NK_DENOISE_NRD` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_NRD` | valeur d'énumération |
| `renderer::NkDenoiserBackend::NK_DENOISE_OIDN` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_OIDN` | valeur d'énumération |
| `renderer::NkDenoiserBackend::NK_DENOISE_SPATIAL` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_Spatial` | valeur d'énumération |
| `renderer::NkDenoiserBackend::NK_DENOISE_TAA` | `renderer::NkDenoiserBackend::NK_DenoiserBackend_TAA` | valeur d'énumération |
| `renderer::NkDescSetIndex::NK_SET_FRAME` | `renderer::NkDescSetIndex::NK_DescSetIndex_Frame` | valeur d'énumération |
| `renderer::NkDescSetIndex::NK_SET_MATERIAL` | `renderer::NkDescSetIndex::NK_DescSetIndex_Material` | valeur d'énumération |
| `renderer::NkDescSetIndex::NK_SET_OBJECT` | `renderer::NkDescSetIndex::NK_DescSetIndex_Object` | valeur d'énumération |
| `renderer::NkDescSetIndex::NK_SET_POSTPROCESS` | `renderer::NkDescSetIndex::NK_DescSetIndex_Postprocess` | valeur d'énumération |
| `renderer::NkDrawableCategory::NK_DRAWABLE_2D` | `renderer::NkDrawableCategory::NK_DrawableCategory_2D` | valeur d'énumération |
| `renderer::NkDrawableCategory::NK_DRAWABLE_DEBUG` | `renderer::NkDrawableCategory::NK_DrawableCategory_Debug` | valeur d'énumération |
| `renderer::NkDrawableCategory::NK_DRAWABLE_OPAQUE` | `renderer::NkDrawableCategory::NK_DrawableCategory_Opaque` | valeur d'énumération |
| `renderer::NkDrawableCategory::NK_DRAWABLE_TRANSPARENT` | `renderer::NkDrawableCategory::NK_DrawableCategory_Transparent` | valeur d'énumération |
| `renderer::NkDrawableCategory::NK_DRAWABLE_VFX` | `renderer::NkDrawableCategory::NK_DrawableCategory_VFX` | valeur d'énumération |
| `renderer::NkEditMesh::DeleteMode::Edges` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Edges` | valeur d'énumération |
| `renderer::NkEditMesh::DeleteMode::Faces` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Faces` | valeur d'énumération |
| `renderer::NkEditMesh::DeleteMode::Verts` | `renderer::NkEditMesh::DeleteMode::NK_DeleteMode_Verts` | valeur d'énumération |
| `renderer::NkEmitterShape::BOX` | `renderer::NkEmitterShape::NK_EmitterShape_Box` | valeur d'énumération |
| `renderer::NkEmitterShape::CONE` | `renderer::NkEmitterShape::NK_EmitterShape_Cone` | valeur d'énumération |
| `renderer::NkEmitterShape::DISK` | `renderer::NkEmitterShape::NK_EmitterShape_Disk` | valeur d'énumération |
| `renderer::NkEmitterShape::EDGE` | `renderer::NkEmitterShape::NK_EmitterShape_Edge` | valeur d'énumération |
| `renderer::NkEmitterShape::POINT` | `renderer::NkEmitterShape::NK_EmitterShape_Point` | valeur d'énumération |
| `renderer::NkEmitterShape::SPHERE` | `renderer::NkEmitterShape::NK_EmitterShape_Sphere` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_ANGER` | `renderer::NkEmotion::NK_Emotion_Anger` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_COUNT` | `renderer::NkEmotion::NK_Emotion_Count` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_DISGUST` | `renderer::NkEmotion::NK_Emotion_Disgust` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_FEAR` | `renderer::NkEmotion::NK_Emotion_Fear` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_JOY` | `renderer::NkEmotion::NK_Emotion_Joy` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_NEUTRAL` | `renderer::NkEmotion::NK_Emotion_Neutral` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_SADNESS` | `renderer::NkEmotion::NK_Emotion_Sadness` | valeur d'énumération |
| `renderer::NkEmotion::NK_EMOTION_SURPRISE` | `renderer::NkEmotion::NK_Emotion_Surprise` | valeur d'énumération |
| `renderer::NkEnvSource::NK_ENV_HDR_FILE` | `renderer::NkEnvSource::NK_EnvSource_HDR_File` | valeur d'énumération |
| `renderer::NkEnvSource::NK_ENV_NONE` | `renderer::NkEnvSource::NK_EnvSource_None` | valeur d'énumération |
| `renderer::NkEnvSource::NK_ENV_PROCEDURAL` | `renderer::NkEnvSource::NK_EnvSource_Procedural` | valeur d'énumération |
| `renderer::NkExtrudeParams::Direction::AlongNormals` | `renderer::NkExtrudeParams::Direction::NK_Direction_Along_Normals` | valeur d'énumération |
| `renderer::NkExtrudeParams::Direction::Region` | `renderer::NkExtrudeParams::Direction::NK_Direction_Region` | valeur d'énumération |
| `renderer::NkExtrudeParams::Direction::ToCursor` | `renderer::NkExtrudeParams::Direction::NK_Direction_To_Cursor` | valeur d'énumération |
| `renderer::NkFamilleLiaison::Charniere` | `renderer::NkJointFamily::NK_JointFamily_Hinge` | valeur d'énumération |
| `renderer::NkFamilleLiaison::Fixe` | `renderer::NkJointFamily::NK_JointFamily_Fixed` | valeur d'énumération |
| `renderer::NkFamilleLiaison::Glissiere` | `renderer::NkJointFamily::NK_JointFamily_Slider` | valeur d'énumération |
| `renderer::NkFillMode::NK_SOLID` | `renderer::NkFillMode::NK_FillMode_Solid` | valeur d'énumération |
| `renderer::NkFillMode::NK_WIREFRAME` | `renderer::NkFillMode::NK_FillMode_Wireframe` | valeur d'énumération |
| `renderer::NkFluidFluxLimiter::Aucun` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_None` | valeur d'énumération |
| `renderer::NkFluidFluxLimiter::MinMod` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Min_Mod` | valeur d'énumération |
| `renderer::NkFluidFluxLimiter::Ordre1` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Order_1` | valeur d'énumération |
| `renderer::NkFluidFluxLimiter::Superbee` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Superbee` | valeur d'énumération |
| `renderer::NkFluidFluxLimiter::VanLeer` | `renderer::NkFluidFluxLimiter::NK_FluidFluxLimiter_Van_Leer` | valeur d'énumération |
| `renderer::NkForceFieldType::CURL` | `renderer::NkForceFieldType::NK_ForceFieldType_Curl` | valeur d'énumération |
| `renderer::NkForceFieldType::NONE` | `renderer::NkForceFieldType::NK_ForceFieldType_None` | valeur d'énumération |
| `renderer::NkForceFieldType::TURBULENCE` | `renderer::NkForceFieldType::NK_ForceFieldType_Turbulence` | valeur d'énumération |
| `renderer::NkForceFieldType::UNIFORM` | `renderer::NkForceFieldType::NK_ForceFieldType_Uniform` | valeur d'énumération |
| `renderer::NkForceFieldType::VORTEX` | `renderer::NkForceFieldType::NK_ForceFieldType_Vortex` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_BRDF_LUT` | `renderer::NkFrameBinding::NK_FrameBinding_BRDF_LUT` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_CAMERA_UBO` | `renderer::NkFrameBinding::NK_FrameBinding_Camera_UBO` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_CLUSTERS_SSBO` | `renderer::NkFrameBinding::NK_FrameBinding_Clusters_SSBO` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_IBL_IRRADIANCE` | `renderer::NkFrameBinding::NK_FrameBinding_IBL_Irradiance` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_IBL_SPECULAR` | `renderer::NkFrameBinding::NK_FrameBinding_IBL_Specular` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_LIGHTS_SSBO` | `renderer::NkFrameBinding::NK_FrameBinding_Lights_SSBO` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_LIGHTS_UBO` | `renderer::NkFrameBinding::NK_FrameBinding_Lights_UBO` | valeur d'énumération |
| `renderer::NkFrameBinding::NK_BIND_SHADOW_ATLAS` | `renderer::NkFrameBinding::NK_FrameBinding_Shadow_Atlas` | valeur d'énumération |
| `renderer::NkGLTFInterp::CUBICSPLINE` | `renderer::NkGLTFInterp::NK_GLTFInterp_Cubicspline` | valeur d'énumération |
| `renderer::NkGLTFInterp::LINEAR` | `renderer::NkGLTFInterp::NK_GLTFInterp_Linear` | valeur d'énumération |
| `renderer::NkGLTFInterp::STEP` | `renderer::NkGLTFInterp::NK_GLTFInterp_Step` | valeur d'énumération |
| `renderer::NkGLTFPath::ROTATION` | `renderer::NkGLTFPath::NK_GLTFPath_Rotation` | valeur d'énumération |
| `renderer::NkGLTFPath::SCALE` | `renderer::NkGLTFPath::NK_GLTFPath_Scale` | valeur d'énumération |
| `renderer::NkGLTFPath::TRANSLATION` | `renderer::NkGLTFPath::NK_GLTFPath_Translation` | valeur d'énumération |
| `renderer::NkGLTFPath::WEIGHTS` | `renderer::NkGLTFPath::NK_GLTFPath_Weights` | valeur d'énumération |
| `renderer::NkIKConstraintType::NK_BALL_SOCKET` | `renderer::NkIKConstraintType::NK_IKConstraintType_Ball_Socket` | valeur d'énumération |
| `renderer::NkIKConstraintType::NK_FREE` | `renderer::NkIKConstraintType::NK_IKConstraintType_Free` | valeur d'énumération |
| `renderer::NkIKConstraintType::NK_HINGE` | `renderer::NkIKConstraintType::NK_IKConstraintType_Hinge` | valeur d'énumération |
| `renderer::NkIKConstraintType::NK_PLANAR` | `renderer::NkIKConstraintType::NK_IKConstraintType_Planar` | valeur d'énumération |
| `renderer::NkIKConstraintType::NK_TWIST` | `renderer::NkIKConstraintType::NK_IKConstraintType_Twist` | valeur d'énumération |
| `renderer::NkIKMethod::NK_CCD` | `renderer::NkIKMethod::NK_IKMethod_CCD` | valeur d'énumération |
| `renderer::NkIKMethod::NK_FABRIK` | `renderer::NkIKMethod::NK_IKMethod_Fabrik` | valeur d'énumération |
| `renderer::NkIKMethod::NK_FBIK` | `renderer::NkIKMethod::NK_IKMethod_FBIK` | valeur d'énumération |
| `renderer::NkIKMethod::NK_SPLINE` | `renderer::NkIKMethod::NK_IKMethod_Spline` | valeur d'énumération |
| `renderer::NkIKMethod::NK_TWO_BONE` | `renderer::NkIKMethod::NK_IKMethod_Two_Bone` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_CONSTANT` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Constant` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_LAYER_ALPHA` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Layer_Alpha` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_A` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_A` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_B` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_B` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_G` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_G` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_TEX_R` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Tex_R` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_UV_X` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_UV_X` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_UV_Y` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_UV_Y` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_A` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_A` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_B` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_B` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_G` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_G` | valeur d'énumération |
| `renderer::NkLayerMaskSource::NK_LAYER_MASK_VCOLOR_R` | `renderer::NkLayerMaskSource::NK_LayerMaskSource_Vcolor_R` | valeur d'énumération |
| `renderer::NkLightGizmo::Style::BlenderWire` | `renderer::NkLightGizmo::Style::NK_Style_Blender_Wire` | valeur d'énumération |
| `renderer::NkLightGizmo::Style::Solid3D` | `renderer::NkLightGizmo::Style::NK_Style_Solid_3D` | valeur d'énumération |
| `renderer::NkLightGizmo::Style::UnrealBillboard` | `renderer::NkLightGizmo::Style::NK_Style_Unreal_Billboard` | valeur d'énumération |
| `renderer::NkLightScaleMeaning::Dimensions` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Dimensions` | valeur d'énumération |
| `renderer::NkLightScaleMeaning::None` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_None` | valeur d'énumération |
| `renderer::NkLightScaleMeaning::Range` | `renderer::NkLightScaleMeaning::NK_LightScaleMeaning_Range` | valeur d'énumération |
| `renderer::NkLightType::NK_AREA` | `renderer::NkLightType::NK_LightType_Area` | valeur d'énumération |
| `renderer::NkLightType::NK_DIRECTIONAL` | `renderer::NkLightType::NK_LightType_Directional` | valeur d'énumération |
| `renderer::NkLightType::NK_POINT` | `renderer::NkLightType::NK_LightType_Point` | valeur d'énumération |
| `renderer::NkLightType::NK_SPOT` | `renderer::NkLightType::NK_LightType_Spot` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_PBR_PARAMS` | `renderer::NkMaterialBinding::NK_MaterialBinding_PBR_Params` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_TEX_ALBEDO` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Albedo` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_TEX_AO` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_AO` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_TEX_EMISSIVE` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Emissive` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_TEX_NORMAL` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Normal` | valeur d'énumération |
| `renderer::NkMaterialBinding::NK_BIND_TEX_ORM` | `renderer::NkMaterialBinding::NK_MaterialBinding_Tex_Orm` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::B` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_B` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::F` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_F` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::I` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_I` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::TEX` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_Tex` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::V2` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V2` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::V3` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V3` | valeur d'énumération |
| `renderer::NkMaterialInstance::Param::Kind::V4` | `renderer::NkMaterialInstance::Param::Kind::NK_Param_V4` | valeur d'énumération |
| `renderer::NkMaterialType::NK_ANIME` | `renderer::NkMaterialType::NK_MaterialType_Anime` | valeur d'énumération |
| `renderer::NkMaterialType::NK_ARCHIVIZ` | `renderer::NkMaterialType::NK_MaterialType_Archiviz` | valeur d'énumération |
| `renderer::NkMaterialType::NK_CAR_PAINT` | `renderer::NkMaterialType::NK_MaterialType_Car_Paint` | valeur d'énumération |
| `renderer::NkMaterialType::NK_CLOTH` | `renderer::NkMaterialType::NK_MaterialType_Cloth` | valeur d'énumération |
| `renderer::NkMaterialType::NK_CUSTOM` | `renderer::NkMaterialType::NK_MaterialType_Custom` | valeur d'énumération |
| `renderer::NkMaterialType::NK_DEBUG_AO` | `renderer::NkMaterialType::NK_MaterialType_Debug_AO` | valeur d'énumération |
| `renderer::NkMaterialType::NK_DEBUG_DEPTH` | `renderer::NkMaterialType::NK_MaterialType_Debug_Depth` | valeur d'énumération |
| `renderer::NkMaterialType::NK_DEBUG_NORMALS` | `renderer::NkMaterialType::NK_MaterialType_Debug_Normals` | valeur d'énumération |
| `renderer::NkMaterialType::NK_DEBUG_UV` | `renderer::NkMaterialType::NK_MaterialType_Debug_UV` | valeur d'énumération |
| `renderer::NkMaterialType::NK_EMISSIVE` | `renderer::NkMaterialType::NK_MaterialType_Emissive` | valeur d'énumération |
| `renderer::NkMaterialType::NK_FLAT` | `renderer::NkMaterialType::NK_MaterialType_Flat` | valeur d'énumération |
| `renderer::NkMaterialType::NK_FOLIAGE` | `renderer::NkMaterialType::NK_MaterialType_Foliage` | valeur d'énumération |
| `renderer::NkMaterialType::NK_GLASS` | `renderer::NkMaterialType::NK_MaterialType_Glass` | valeur d'énumération |
| `renderer::NkMaterialType::NK_GLOW_2D` | `renderer::NkMaterialType::NK_MaterialType_Glow_2D` | valeur d'énumération |
| `renderer::NkMaterialType::NK_HAIR` | `renderer::NkMaterialType::NK_MaterialType_Hair` | valeur d'énumération |
| `renderer::NkMaterialType::NK_LAYERED` | `renderer::NkMaterialType::NK_MaterialType_Layered` | valeur d'énumération |
| `renderer::NkMaterialType::NK_LAYERED_V1` | `renderer::NkMaterialType::NK_MaterialType_Layered_V1` | valeur d'énumération |
| `renderer::NkMaterialType::NK_PBR_METALLIC` | `renderer::NkMaterialType::NK_MaterialType_PBR_Metallic` | valeur d'énumération |
| `renderer::NkMaterialType::NK_PBR_SPECULAR` | `renderer::NkMaterialType::NK_MaterialType_PBR_Specular` | valeur d'énumération |
| `renderer::NkMaterialType::NK_PIXEL_ART` | `renderer::NkMaterialType::NK_MaterialType_Pixel_Art` | valeur d'énumération |
| `renderer::NkMaterialType::NK_REFL_FLOOR` | `renderer::NkMaterialType::NK_MaterialType_Refl_Floor` | valeur d'énumération |
| `renderer::NkMaterialType::NK_SKETCH` | `renderer::NkMaterialType::NK_MaterialType_Sketch` | valeur d'énumération |
| `renderer::NkMaterialType::NK_SKIN` | `renderer::NkMaterialType::NK_MaterialType_Skin` | valeur d'énumération |
| `renderer::NkMaterialType::NK_SPRITE_2D` | `renderer::NkMaterialType::NK_MaterialType_Sprite_2D` | valeur d'énumération |
| `renderer::NkMaterialType::NK_TERRAIN` | `renderer::NkMaterialType::NK_MaterialType_Terrain` | valeur d'énumération |
| `renderer::NkMaterialType::NK_TOON` | `renderer::NkMaterialType::NK_MaterialType_Toon` | valeur d'énumération |
| `renderer::NkMaterialType::NK_TOON_INK` | `renderer::NkMaterialType::NK_MaterialType_Toon_Ink` | valeur d'énumération |
| `renderer::NkMaterialType::NK_UNLIT` | `renderer::NkMaterialType::NK_MaterialType_Unlit` | valeur d'énumération |
| `renderer::NkMaterialType::NK_UPBGE_EEVEE` | `renderer::NkMaterialType::NK_MaterialType_Upbge_Eevee` | valeur d'énumération |
| `renderer::NkMaterialType::NK_VOLUME` | `renderer::NkMaterialType::NK_MaterialType_Volume` | valeur d'énumération |
| `renderer::NkMaterialType::NK_WATER` | `renderer::NkMaterialType::NK_MaterialType_Water` | valeur d'énumération |
| `renderer::NkMaterialType::NK_WATERCOLOR` | `renderer::NkMaterialType::NK_MaterialType_Watercolor` | valeur d'énumération |
| `renderer::NkMaterialType::NK_WIREFRAME_MAT` | `renderer::NkMaterialType::NK_MaterialType_Wireframe_Mat` | valeur d'énumération |
| `renderer::NkMatiere::NK_MATIERE_METAL` | `renderer::NkProcMaterial::NK_ProcMaterial_Metal` | valeur d'énumération |
| `renderer::NkMatiere::NK_MATIERE_PEAU` | `renderer::NkProcMaterial::NK_ProcMaterial_Skin` | valeur d'énumération |
| `renderer::NkMatiere::NK_MATIERE_PLASTIQUE` | `renderer::NkProcMaterial::NK_ProcMaterial_Plastic` | valeur d'énumération |
| `renderer::NkMatiere::NK_MATIERE_TISSU` | `renderer::NkProcMaterial::NK_ProcMaterial_Fabric` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatBeton` | `renderer::NkMaterialClass::NK_MaterialClass_Concrete` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatBois` | `renderer::NkMaterialClass::NK_MaterialClass_Wood` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatCarrelage` | `renderer::NkMaterialClass::NK_MaterialClass_Tiles` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatCeramique` | `renderer::NkMaterialClass::NK_MaterialClass_Ceramic` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatClasses` | `renderer::NkMaterialClass::NK_MaterialClass_Count` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatCuir` | `renderer::NkMaterialClass::NK_MaterialClass_Leather` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatEmissif` | `renderer::NkMaterialClass::NK_MaterialClass_Emissive` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatEnduit` | `renderer::NkMaterialClass::NK_MaterialClass_Plaster` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatFeuillage` | `renderer::NkMaterialClass::NK_MaterialClass_Foliage` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatHerbe` | `renderer::NkMaterialClass::NK_MaterialClass_Grass` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatMetal` | `renderer::NkMaterialClass::NK_MaterialClass_Metal` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatPeinture` | `renderer::NkMaterialClass::NK_MaterialClass_Paint` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatPierre` | `renderer::NkMaterialClass::NK_MaterialClass_Stone` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatPlacage` | `renderer::NkMaterialClass::NK_MaterialClass_Veneer` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatTissu` | `renderer::NkMaterialClass::NK_MaterialClass_Fabric` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatVelours` | `renderer::NkMaterialClass::NK_MaterialClass_Velvet` | valeur d'énumération |
| `renderer::NkMatiereClasse::kMatVerre` | `renderer::NkMaterialClass::NK_MaterialClass_Glass` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::AtCursor` | `renderer::NkMergeParams::Mode::NK_Mode_At_Cursor` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::ByDistance` | `renderer::NkMergeParams::Mode::NK_Mode_By_Distance` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::Center` | `renderer::NkMergeParams::Mode::NK_Mode_Center` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::Collapse` | `renderer::NkMergeParams::Mode::NK_Mode_Collapse` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::First` | `renderer::NkMergeParams::Mode::NK_Mode_First` | valeur d'énumération |
| `renderer::NkMergeParams::Mode::Last` | `renderer::NkMergeParams::Mode::NK_Mode_Last` | valeur d'énumération |
| `renderer::NkMeshEditOp::Bevel` | `renderer::NkMeshEditOp::NK_MeshEditOp_Bevel` | valeur d'énumération |
| `renderer::NkMeshEditOp::Bisect` | `renderer::NkMeshEditOp::NK_MeshEditOp_Bisect` | valeur d'énumération |
| `renderer::NkMeshEditOp::Delete` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete` | valeur d'énumération |
| `renderer::NkMeshEditOp::DeleteEdges` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete_Edges` | valeur d'énumération |
| `renderer::NkMeshEditOp::DeleteVerts` | `renderer::NkMeshEditOp::NK_MeshEditOp_Delete_Verts` | valeur d'énumération |
| `renderer::NkMeshEditOp::Dissolve` | `renderer::NkMeshEditOp::NK_MeshEditOp_Dissolve` | valeur d'énumération |
| `renderer::NkMeshEditOp::EdgeSplit` | `renderer::NkMeshEditOp::NK_MeshEditOp_Edge_Split` | valeur d'énumération |
| `renderer::NkMeshEditOp::Extrude` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude` | valeur d'énumération |
| `renderer::NkMeshEditOp::ExtrudeEdges` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Edges` | valeur d'énumération |
| `renderer::NkMeshEditOp::ExtrudeVerts` | `renderer::NkMeshEditOp::NK_MeshEditOp_Extrude_Verts` | valeur d'énumération |
| `renderer::NkMeshEditOp::Inset` | `renderer::NkMeshEditOp::NK_MeshEditOp_Inset` | valeur d'énumération |
| `renderer::NkMeshEditOp::LisserAretes` | `renderer::NkMeshEditOp::NK_MeshEditOp_Lisser_Aretes` | valeur d'énumération |
| `renderer::NkMeshEditOp::LoopCut` | `renderer::NkMeshEditOp::NK_MeshEditOp_Loop_Cut` | valeur d'énumération |
| `renderer::NkMeshEditOp::MakeFace` | `renderer::NkMeshEditOp::NK_MeshEditOp_Make_Face` | valeur d'énumération |
| `renderer::NkMeshEditOp::MaskAll` | `renderer::NkMeshEditOp::NK_MeshEditOp_Mask_All` | valeur d'énumération |
| `renderer::NkMeshEditOp::Merge` | `renderer::NkMeshEditOp::NK_MeshEditOp_Merge` | valeur d'énumération |
| `renderer::NkMeshEditOp::Move` | `renderer::NkMeshEditOp::NK_MeshEditOp_Move` | valeur d'énumération |
| `renderer::NkMeshEditOp::NettoyerIsoles` | `renderer::NkMeshEditOp::NK_MeshEditOp_Clean_Isolated` | valeur d'énumération |
| `renderer::NkMeshEditOp::None` | `renderer::NkMeshEditOp::NK_MeshEditOp_None` | valeur d'énumération |
| `renderer::NkMeshEditOp::ProjeterSurface` | `renderer::NkMeshEditOp::NK_MeshEditOp_Projeter_Surface` | valeur d'énumération |
| `renderer::NkMeshEditOp::Sculpt` | `renderer::NkMeshEditOp::NK_MeshEditOp_Sculpt` | valeur d'énumération |
| `renderer::NkMeshEditOp::SculptTransform` | `renderer::NkMeshEditOp::NK_MeshEditOp_Sculpt_Transform` | valeur d'énumération |
| `renderer::NkMeshEditOp::ShrinkFatten` | `renderer::NkMeshEditOp::NK_MeshEditOp_Shrink_Fatten` | valeur d'énumération |
| `renderer::NkMeshEditOp::Spin` | `renderer::NkMeshEditOp::NK_MeshEditOp_Spin` | valeur d'énumération |
| `renderer::NkMeshEditOp::Subdivide` | `renderer::NkMeshEditOp::NK_MeshEditOp_Subdivide` | valeur d'énumération |
| `renderer::NkMeshEditOp::ToSphere` | `renderer::NkMeshEditOp::NK_MeshEditOp_To_Sphere` | valeur d'énumération |
| `renderer::NkModifierType::Array` | `renderer::NkModifierType::NK_ModifierType_Array` | valeur d'énumération |
| `renderer::NkModifierType::Bevel` | `renderer::NkModifierType::NK_ModifierType_Bevel` | valeur d'énumération |
| `renderer::NkModifierType::Build` | `renderer::NkModifierType::NK_ModifierType_Build` | valeur d'énumération |
| `renderer::NkModifierType::Cast` | `renderer::NkModifierType::NK_ModifierType_Cast` | valeur d'énumération |
| `renderer::NkModifierType::Decimate` | `renderer::NkModifierType::NK_ModifierType_Decimate` | valeur d'énumération |
| `renderer::NkModifierType::EdgeSplit` | `renderer::NkModifierType::NK_ModifierType_Edge_Split` | valeur d'énumération |
| `renderer::NkModifierType::Mask` | `renderer::NkModifierType::NK_ModifierType_Mask` | valeur d'énumération |
| `renderer::NkModifierType::Mirror` | `renderer::NkModifierType::NK_ModifierType_Mirror` | valeur d'énumération |
| `renderer::NkModifierType::Screw` | `renderer::NkModifierType::NK_ModifierType_Screw` | valeur d'énumération |
| `renderer::NkModifierType::SimpleDeform` | `renderer::NkModifierType::NK_ModifierType_Simple_Deform` | valeur d'énumération |
| `renderer::NkModifierType::Smooth` | `renderer::NkModifierType::NK_ModifierType_Smooth` | valeur d'énumération |
| `renderer::NkModifierType::SmoothByAngle` | `renderer::NkModifierType::NK_ModifierType_Smooth_By_Angle` | valeur d'énumération |
| `renderer::NkModifierType::Solidify` | `renderer::NkModifierType::NK_ModifierType_Solidify` | valeur d'énumération |
| `renderer::NkModifierType::Subsurf` | `renderer::NkModifierType::NK_ModifierType_Subsurf` | valeur d'énumération |
| `renderer::NkModifierType::Triangulate` | `renderer::NkModifierType::NK_ModifierType_Triangulate` | valeur d'énumération |
| `renderer::NkModifierType::Wave` | `renderer::NkModifierType::NK_ModifierType_Wave` | valeur d'énumération |
| `renderer::NkModifierType::Weld` | `renderer::NkModifierType::NK_ModifierType_Weld` | valeur d'énumération |
| `renderer::NkModParamType::Nk_ModParamType_Bool` | `renderer::NkModParamType::NK_ModParamType_Bool` | valeur d'énumération |
| `renderer::NkModParamType::Nk_ModParamType_Float` | `renderer::NkModParamType::NK_ModParamType_Float` | valeur d'énumération |
| `renderer::NkModParamType::Nk_ModParamType_Int` | `renderer::NkModParamType::NK_ModParamType_Int` | valeur d'énumération |
| `renderer::NkModParamType::Nk_ModParamType_Vec3` | `renderer::NkModParamType::NK_ModParamType_Vec3` | valeur d'énumération |
| `renderer::NkNRDMode::NK_NRD_REBLUR` | `renderer::NkNRDMode::NK_NRDMode_Reblur` | valeur d'énumération |
| `renderer::NkNRDMode::NK_NRD_RELAX` | `renderer::NkNRDMode::NK_NRDMode_Relax` | valeur d'énumération |
| `renderer::NkNRDMode::NK_NRD_SIGMA` | `renderer::NkNRDMode::NK_NRDMode_Sigma` | valeur d'énumération |
| `renderer::NkObjectBinding::NK_BIND_BONES_SSBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Bones_SSBO` | valeur d'énumération |
| `renderer::NkObjectBinding::NK_BIND_INSTANCE_SSBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Instance_SSBO` | valeur d'énumération |
| `renderer::NkObjectBinding::NK_BIND_OBJECT_UBO` | `renderer::NkObjectBinding::NK_ObjectBinding_Object_UBO` | valeur d'énumération |
| `renderer::NkOperateurTons::NK_COURBE_ACES` | `renderer::NkToneOperator::NK_ToneOperator_Aces` | valeur d'énumération |
| `renderer::NkOperateurTons::NK_COURBE_AUCUNE` | `renderer::NkToneOperator::NK_ToneOperator_None` | valeur d'énumération |
| `renderer::NkOperateurTons::NK_COURBE_NEUTRE` | `renderer::NkToneOperator::NK_ToneOperator_Neutral` | valeur d'énumération |
| `renderer::NkOperateurTons::NK_COURBE_REINHARD` | `renderer::NkToneOperator::NK_ToneOperator_Reinhard` | valeur d'énumération |
| `renderer::NkPassType::NK_COMPUTE` | `renderer::NkPassType::NK_PassType_Compute` | valeur d'énumération |
| `renderer::NkPassType::NK_CUSTOM` | `renderer::NkPassType::NK_PassType_Custom` | valeur d'énumération |
| `renderer::NkPassType::NK_GEOMETRY` | `renderer::NkPassType::NK_PassType_Geometry` | valeur d'énumération |
| `renderer::NkPassType::NK_LIGHTING` | `renderer::NkPassType::NK_PassType_Lighting` | valeur d'énumération |
| `renderer::NkPassType::NK_POST_PROCESS` | `renderer::NkPassType::NK_PassType_Post_Process` | valeur d'énumération |
| `renderer::NkPassType::NK_PRESENT` | `renderer::NkPassType::NK_PassType_Present` | valeur d'énumération |
| `renderer::NkPassType::NK_SHADOW` | `renderer::NkPassType::NK_PassType_Shadow` | valeur d'énumération |
| `renderer::NkPassType::NK_TRANSPARENT` | `renderer::NkPassType::NK_PassType_Transparent` | valeur d'énumération |
| `renderer::NkPassType::NK_UI_OVERLAY` | `renderer::NkPassType::NK_PassType_UI_Overlay` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_ALBEDO` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Albedo` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_ANISOTROPY` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Anisotropy` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_AO` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_AO` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_CLEARCOAT` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Clearcoat` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_EMISSIVE` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Emissive` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_METALLIC` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Metallic` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_NORMAL_STR` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Normal_Str` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_REFL_FLOOR` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Refl_Floor` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_ROUGHNESS` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Roughness` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_SHEEN` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Sheen` | valeur d'énumération |
| `renderer::NkPBROverrideBit::NK_PBR_O_SUBSURFACE` | `renderer::NkPBROverrideBit::NK_PBROverrideBit_Subsurface` | valeur d'énumération |
| `renderer::NkPCFMode::NONE` | `renderer::NkPCFMode::NK_PCFMode_None` | valeur d'énumération |
| `renderer::NkPCFMode::PCF3x3` | `renderer::NkPCFMode::NK_PCFMode_PCF3_X3` | valeur d'énumération |
| `renderer::NkPCFMode::PCF5x5` | `renderer::NkPCFMode::NK_PCFMode_PCF5_X5` | valeur d'énumération |
| `renderer::NkPCFMode::PCSS` | `renderer::NkPCFMode::NK_PCFMode_PCSS` | valeur d'énumération |
| `renderer::NkPCFMode::POISSON` | `renderer::NkPCFMode::NK_PCFMode_Poisson` | valeur d'énumération |
| `renderer::NkPipelineMode::NK_DEFERRED` | `renderer::NkPipelineMode::NK_PipelineMode_Deferred` | valeur d'énumération |
| `renderer::NkPipelineMode::NK_FORWARD` | `renderer::NkPipelineMode::NK_PipelineMode_Forward` | valeur d'énumération |
| `renderer::NkPipelineMode::NK_FORWARD_PLUS` | `renderer::NkPipelineMode::NK_PipelineMode_Forward_Plus` | valeur d'énumération |
| `renderer::NkPipelineMode::NK_TILED_DEFERRED` | `renderer::NkPipelineMode::NK_PipelineMode_Tiled_Deferred` | valeur d'énumération |
| `renderer::NkPlanarFaceMode::BACK_ONLY` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Back_Only` | valeur d'énumération |
| `renderer::NkPlanarFaceMode::BOTH` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Both` | valeur d'énumération |
| `renderer::NkPlanarFaceMode::FRONT_ONLY` | `renderer::NkPlanarFaceMode::NK_PlanarFaceMode_Front_Only` | valeur d'énumération |
| `renderer::NkPostProcessBinding::NK_BIND_PP_INPUT` | `renderer::NkPostProcessBinding::NK_PostProcessBinding_PP_Input` | valeur d'énumération |
| `renderer::NkPostProcessStack::NkBlitCible::NK_VERS_CIBLE` | `renderer::NkPostProcessStack::NkBlitTarget::NK_BlitTarget_Target` | valeur d'énumération |
| `renderer::NkPostProcessStack::NkBlitCible::NK_VERS_ECRAN` | `renderer::NkPostProcessStack::NkBlitTarget::NK_BlitTarget_Screen` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Constant` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Constant` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Linear` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Linear` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Root` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Root` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Sharp` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Sharp` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Smooth` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Smooth` | valeur d'énumération |
| `renderer::NkProportionalParams::Falloff::Sphere` | `renderer::NkProportionalParams::Falloff::NK_Falloff_Sphere` | valeur d'énumération |
| `renderer::NkR32Auteur::Nk_R32Auteur_Auto` | `renderer::NkR32Auteur::NK_R32Auteur_Auto` | valeur d'énumération |
| `renderer::NkR32Auteur::Nk_R32Auteur_Humain` | `renderer::NkR32Auteur::NK_R32Auteur_Humain` | valeur d'énumération |
| `renderer::NkR32Auteur::Nk_R32Auteur_Ia` | `renderer::NkR32Auteur::NK_R32Auteur_Ia` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_Aucune` | `renderer::NkR32Cause::NK_R32Cause_None` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_CibleVide` | `renderer::NkR32Cause::NK_R32Cause_Target_Empty` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_DesignationInconnue` | `renderer::NkR32Cause::NK_R32Cause_Unknown_Designation` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_DesignationPasEnG0` | `renderer::NkR32Cause::NK_R32Cause_Designation_Pas_En_G0` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_GroupeInconnu` | `renderer::NkR32Cause::NK_R32Cause_Unknown_Group` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_OperationEchouee` | `renderer::NkR32Cause::NK_R32Cause_Operation_Echouee` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_OsDisparu` | `renderer::NkR32Cause::NK_R32Cause_OS_Disparu` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_ReferenceChangeeHorsVersion` | `renderer::NkR32Cause::NK_R32Cause_Reference_Changed_Outside_Version` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_RejeuInterrompu` | `renderer::NkR32Cause::NK_R32Cause_Rejeu_Interrompu` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_RenommageAConfirmer` | `renderer::NkR32Cause::NK_R32Cause_Renommage_A_Confirmer` | valeur d'énumération |
| `renderer::NkR32Cause::Nk_R32Cause_RenommageRefuse` | `renderer::NkR32Cause::NK_R32Cause_Renommage_Refuse` | valeur d'énumération |
| `renderer::NkR32Lieu::Nk_R32Lieu_BoutDebut` | `renderer::NkR32Place::NK_R32Place_Start_End` | valeur d'énumération |
| `renderer::NkR32Lieu::Nk_R32Lieu_BoutFin` | `renderer::NkR32Place::NK_R32Place_Far_End` | valeur d'énumération |
| `renderer::NkR32Lieu::Nk_R32Lieu_Tube` | `renderer::NkR32Place::NK_R32Place_Tube` | valeur d'énumération |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Coupe` | `renderer::NkR32LineageType::NK_R32LineageType_Cut` | valeur d'énumération |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Fusion` | `renderer::NkR32LineageType::NK_R32LineageType_Merge` | valeur d'énumération |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Renomme` | `renderer::NkR32LineageType::NK_R32LineageType_Renamed` | valeur d'énumération |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Reoriente` | `renderer::NkR32LineageType::NK_R32LineageType_Reoriented` | valeur d'énumération |
| `renderer::NkR32LigneeType::Nk_R32LigneeType_Supprime` | `renderer::NkR32LineageType::NK_R32LineageType_Removed` | valeur d'énumération |
| `renderer::NkR32Role::Nk_R32Role_Base` | `renderer::NkR32Role::NK_R32Role_Base` | valeur d'énumération |
| `renderer::NkR32Role::Nk_R32Role_Bout` | `renderer::NkR32Role::NK_R32Role_Bout` | valeur d'énumération |
| `renderer::NkR32Role::Nk_R32Role_Flanc` | `renderer::NkR32Role::NK_R32Role_Flanc` | valeur d'énumération |
| `renderer::NkR32Statut::Nk_R32Statut_AConfirmer` | `renderer::NkR32Status::NK_R32Status_To_Confirm` | valeur d'énumération |
| `renderer::NkR32Statut::Nk_R32Statut_Appliquee` | `renderer::NkR32Status::NK_R32Status_Applied` | valeur d'énumération |
| `renderer::NkR32Statut::Nk_R32Statut_Orpheline` | `renderer::NkR32Status::NK_R32Status_Orphan` | valeur d'énumération |
| `renderer::NkR32Statut::Nk_R32Statut_Reportee` | `renderer::NkR32Status::NK_R32Status_Postponed` | valeur d'énumération |
| `renderer::NkR32Verbe::Nk_R32Verbe_Deplacer` | `renderer::NkR32Verb::NK_R32Verb_Move` | valeur d'énumération |
| `renderer::NkR32Verbe::Nk_R32Verbe_Echelle` | `renderer::NkR32Verb::NK_R32Verb_Scale` | valeur d'énumération |
| `renderer::NkR32Verbe::Nk_R32Verbe_Extruder` | `renderer::NkR32Verb::NK_R32Verb_Extrude` | valeur d'énumération |
| `renderer::NkR32Verbe::Nk_R32Verbe_Inserer` | `renderer::NkR32Verb::NK_R32Verb_Insert` | valeur d'énumération |
| `renderer::NkR32Verbe::Nk_R32Verbe_Supprimer` | `renderer::NkR32Verb::NK_R32Verb_Delete` | valeur d'énumération |
| `renderer::NkRendererImpl::NkFrameState::Idle` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Idle` | valeur d'énumération |
| `renderer::NkRendererImpl::NkFrameState::Recording` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Recording` | valeur d'énumération |
| `renderer::NkRendererImpl::NkFrameState::Submitted` | `renderer::NkRendererImpl::NkFrameState::NK_FrameState_Submitted` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_CINEMATIC` | `renderer::NkRenderQuality::NK_RenderQuality_Cinematic` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_HIGH` | `renderer::NkRenderQuality::NK_RenderQuality_High` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_LOW` | `renderer::NkRenderQuality::NK_RenderQuality_Low` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_MEDIUM` | `renderer::NkRenderQuality::NK_RenderQuality_Medium` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_MOBILE` | `renderer::NkRenderQuality::NK_RenderQuality_Mobile` | valeur d'énumération |
| `renderer::NkRenderQuality::NK_ULTRA` | `renderer::NkRenderQuality::NK_RenderQuality_Ultra` | valeur d'énumération |
| `renderer::NkRenderQueue::NK_ALPHA_TEST` | `renderer::NkRenderQueue::NK_RenderQueue_Alpha_Test` | valeur d'énumération |
| `renderer::NkRenderQueue::NK_BACKGROUND` | `renderer::NkRenderQueue::NK_RenderQueue_Background` | valeur d'énumération |
| `renderer::NkRenderQueue::NK_OPAQUE` | `renderer::NkRenderQueue::NK_RenderQueue_Opaque` | valeur d'énumération |
| `renderer::NkRenderQueue::NK_OVERLAY` | `renderer::NkRenderQueue::NK_RenderQueue_Overlay` | valeur d'énumération |
| `renderer::NkRenderQueue::NK_TRANSPARENT` | `renderer::NkRenderQueue::NK_RenderQueue_Transparent` | valeur d'énumération |
| `renderer::NkRenderStyle::NK_STYLE_CARTOON` | `renderer::NkRenderStyle::NK_RenderStyle_Cartoon` | valeur d'énumération |
| `renderer::NkRenderStyle::NK_STYLE_REALISTE` | `renderer::NkRenderStyle::NK_RenderStyle_Realiste` | valeur d'énumération |
| `renderer::NkRenderStyle::NK_STYLE_RIHEN` | `renderer::NkRenderStyle::NK_RenderStyle_Rihen` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_ALREADY_EXISTS` | `renderer::NkRResult::NK_RResult_Err_Already_Exists` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_BAD_FORMAT` | `renderer::NkRResult::NK_RResult_Err_Bad_Format` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_COMPILE_FAILED` | `renderer::NkRResult::NK_RResult_Err_Compile_Failed` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_DEVICE_LOST` | `renderer::NkRResult::NK_RResult_Err_Device_Lost` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_DEVICE_REMOVED` | `renderer::NkRResult::NK_RResult_Err_Device_Removed` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_INVALID_ARGUMENT` | `renderer::NkRResult::NK_RResult_Err_Invalid_Argument` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_INVALID_DEVICE` | `renderer::NkRResult::NK_RResult_Err_Invalid_Device` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_INVALID_HANDLE` | `renderer::NkRResult::NK_RResult_Err_Invalid_Handle` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_IO` | `renderer::NkRResult::NK_RResult_Err_IO` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_LINK_FAILED` | `renderer::NkRResult::NK_RResult_Err_Link_Failed` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_NOT_FOUND` | `renderer::NkRResult::NK_RResult_Err_Not_Found` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_NOT_SUPPORTED` | `renderer::NkRResult::NK_RResult_Err_Not_Supported` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_OUT_OF_MEMORY` | `renderer::NkRResult::NK_RResult_Err_Out_Of_Memory` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_UNKNOWN` | `renderer::NkRResult::NK_RResult_Err_Unknown` | valeur d'énumération |
| `renderer::NkRResult::NK_ERR_VALIDATION_FAILED` | `renderer::NkRResult::NK_RResult_Err_Validation_Failed` | valeur d'énumération |
| `renderer::NkRResult::NK_FALLBACK_USED` | `renderer::NkRResult::NK_RResult_Fallback_Used` | valeur d'énumération |
| `renderer::NkRResult::NK_NOT_READY` | `renderer::NkRResult::NK_RResult_Not_Ready` | valeur d'énumération |
| `renderer::NkRResult::NK_OK` | `renderer::NkRResult::NK_RResult_OK` | valeur d'énumération |
| `renderer::NkRResult::NK_PARTIAL` | `renderer::NkRResult::NK_RResult_Partial` | valeur d'énumération |
| `renderer::NkRrLecture::Absente` | `renderer::NkRrRead::NK_RrRead_Missing` | valeur d'énumération |
| `renderer::NkRrLecture::AutreScene` | `renderer::NkRrRead::NK_RrRead_Other_Scene` | valeur d'énumération |
| `renderer::NkRrLecture::Etrangere` | `renderer::NkRrRead::NK_RrRead_Foreign` | valeur d'énumération |
| `renderer::NkRrLecture::Lue` | `renderer::NkRrRead::NK_RrRead_Done` | valeur d'énumération |
| `renderer::NkRrLecture::SansReflets` | `renderer::NkRrRead::NK_RrRead_No_Reflections` | valeur d'énumération |
| `renderer::NkRrLecture::Tronquee` | `renderer::NkRrRead::NK_RrRead_Truncated` | valeur d'énumération |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Comparer` | `renderer::NkRrLiveLight::Cost::NK_Cost_Compare` | valeur d'énumération |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Grille` | `renderer::NkRrLiveLight::Cost::NK_Cost_Grid` | valeur d'énumération |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Lancer` | `renderer::NkRrLiveLight::Cost::NK_Cost_Launch` | valeur d'énumération |
| `renderer::NkRrLiveLight::Cout::NK_Cout_Sondes` | `renderer::NkRrLiveLight::Cost::NK_Cost_Probes` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Comparer` | `renderer::NkRrLiveLight::Cout::NK_Cout_Comparer` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Grille` | `renderer::NkRrLiveLight::Cout::NK_Cout_Grille` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Joindre` | `renderer::NkRrLiveLight::Cout::NK_Cost_Join` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Lancer` | `renderer::NkRrLiveLight::Cout::NK_Cout_Lancer` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Lier` | `renderer::NkRrLiveLight::Cout::NK_Cost_Link` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Nombre` | `renderer::NkRrLiveLight::Cout::NK_Cost_Count` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Ouvrir` | `renderer::NkRrLiveLight::Cout::NK_Cost_Open` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Cout::Sondes` | `renderer::NkRrLiveLight::Cout::NK_Cout_Sondes` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Etape::Cuisson` | `renderer::NkRrLiveLight::Stage::NK_Stage_Bake` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Etape::Montee` | `renderer::NkRrLiveLight::Stage::NK_Stage_Rise` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Etape::Repos` | `renderer::NkRrLiveLight::Stage::NK_Stage_Idle` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Ciel` | `renderer::NkRrLiveLight::Moment::NK_Moment_Ciel` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Faces` | `renderer::NkRrLiveLight::Moment::NK_Moment_Faces` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Finie` | `renderer::NkRrLiveLight::Moment::NK_Moment_Finie` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Injection` | `renderer::NkRrLiveLight::Moment::NK_Moment_Injection` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Lancer` | `renderer::NkRrLiveLight::Moment::NK_Moment_Lancer` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Montee` | `renderer::NkRrLiveLight::Moment::NK_Moment_Montee` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Montree` | `renderer::NkRrLiveLight::Moment::NK_Moment_Montree` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Nombre` | `renderer::NkRrLiveLight::Moment::NK_Moment_Count` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Rebonds` | `renderer::NkRrLiveLight::Moment::NK_Moment_Rebonds` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Sondes` | `renderer::NkRrLiveLight::Moment::NK_Moment_Sondes` | valeur d'énumération |
| `renderer::NkRrLumiereVive::Moment::Vu` | `renderer::NkRrLiveLight::Moment::NK_Moment_Vu` | valeur d'énumération |
| `renderer::NkRrNiveauImage::Complet` | `renderer::NkRrImageLevel::NK_RrImageLevel_Full` | valeur d'énumération |
| `renderer::NkRrNiveauImage::Moyen` | `renderer::NkRrImageLevel::NK_RrImageLevel_Medium` | valeur d'énumération |
| `renderer::NkRrNiveauImage::Telephone` | `renderer::NkRrImageLevel::NK_RrImageLevel_Phone` | valeur d'énumération |
| `renderer::NkRrOrigine::Cuite` | `renderer::NkRrOrigin::NK_RrOrigin_Baked` | valeur d'énumération |
| `renderer::NkRrOrigine::Refusee` | `renderer::NkRrOrigin::NK_RrOrigin_Refused` | valeur d'énumération |
| `renderer::NkRrOrigine::Relue` | `renderer::NkRrOrigin::NK_RrOrigin_Reread` | valeur d'énumération |
| `renderer::NkRrOrigine::RelueAncien` | `renderer::NkRrOrigin::NK_RrOrigin_Reread_Old` | valeur d'énumération |
| `renderer::NkRrOrigine::Rien` | `renderer::NkRrOrigin::NK_RrOrigin_Nothing` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageAmbiance` | `renderer::NkRrImagePart::NK_RrImagePart_Ambiance` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageCiel` | `renderer::NkRrImagePart::NK_RrImagePart_Sky` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageExpoLocale` | `renderer::NkRrImagePart::NK_RrImagePart_Local_Exposure` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageFond` | `renderer::NkRrImagePart::NK_RrImagePart_Background` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageMatieres` | `renderer::NkRrImagePart::NK_RrImagePart_Materials` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageOmbres` | `renderer::NkRrImagePart::NK_RrImagePart_Shadows` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImagePost` | `renderer::NkRrImagePart::NK_RrImagePart_Post` | valeur d'énumération |
| `renderer::NkRrPartImage::kNkRrImageTout` | `renderer::NkRrImagePart::NK_RrImagePart_All` | valeur d'énumération |
| `renderer::NkSableStatut::NK_CHAMP_INVALIDE` | `renderer::NkSandStatus::NK_SandStatus_Invalid_Field` | valeur d'énumération |
| `renderer::NkSableStatut::NK_DIMENSIONS_INCOMPATIBLES` | `renderer::NkSandStatus::NK_SandStatus_Incompatible_Dimensions` | valeur d'énumération |
| `renderer::NkSableStatut::NK_OK` | `renderer::NkSandStatus::NK_SandStatus_OK` | valeur d'énumération |
| `renderer::NkSableStatut::NK_PARAMETRE_HORS_DOMAINE` | `renderer::NkSandStatus::NK_SandStatus_Parameter_Out_Of_Range` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_COUNT` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Count` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_FLATTEN` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Flatten` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_INFLATE` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Inflate` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_LOWER` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Lower` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_MASK` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Mask` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_PAINT` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Paint` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_PINCH` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Pinch` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_RAISE` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Raise` | valeur d'énumération |
| `renderer::NkSculptBrushMode::NK_SMOOTH` | `renderer::NkSculptBrushMode::NK_SculptBrushMode_Smooth` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_CONSTANT` | `renderer::NkSculptFalloff::NK_SculptFalloff_Constant` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_COUNT` | `renderer::NkSculptFalloff::NK_SculptFalloff_Count` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_LINEAR` | `renderer::NkSculptFalloff::NK_SculptFalloff_Linear` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_SHARP` | `renderer::NkSculptFalloff::NK_SculptFalloff_Sharp` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_SMOOTH` | `renderer::NkSculptFalloff::NK_SculptFalloff_Smooth` | valeur d'énumération |
| `renderer::NkSculptFalloff::NK_SPHERE` | `renderer::NkSculptFalloff::NK_SculptFalloff_Sphere` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_CONSTANT` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Constant` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_COUNT` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Count` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_LINEAR` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Linear` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SHARP` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Sharp` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SMOOTH` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Smooth` | valeur d'énumération |
| `renderer::NkSculptFalloffKind::NK_FALLOFF_SPHERE` | `renderer::NkSculptFalloffKind::NK_SculptFalloffKind_Sphere` | valeur d'énumération |
| `renderer::NkSculptOp::NK_SCULPT_OP_COUNT` | `renderer::NkSculptOp::NK_SculptOp_Count` | valeur d'énumération |
| `renderer::NkSculptOp::NK_SCULPT_OP_MASK` | `renderer::NkSculptOp::NK_SculptOp_Mask` | valeur d'énumération |
| `renderer::NkSculptOp::NK_SCULPT_OP_NORMAL` | `renderer::NkSculptOp::NK_SculptOp_Normal` | valeur d'énumération |
| `renderer::NkSculptOp::NK_SCULPT_OP_SMOOTH` | `renderer::NkSculptOp::NK_SculptOp_Smooth` | valeur d'énumération |
| `renderer::NkShaderStage::NK_COMPUTE` | `renderer::NkShaderStage::NK_ShaderStage_Compute` | valeur d'énumération |
| `renderer::NkShaderStage::NK_FRAGMENT` | `renderer::NkShaderStage::NK_ShaderStage_Fragment` | valeur d'énumération |
| `renderer::NkShaderStage::NK_GEOMETRY` | `renderer::NkShaderStage::NK_ShaderStage_Geometry` | valeur d'énumération |
| `renderer::NkShaderStage::NK_MESH` | `renderer::NkShaderStage::NK_ShaderStage_Mesh` | valeur d'énumération |
| `renderer::NkShaderStage::NK_TASK` | `renderer::NkShaderStage::NK_ShaderStage_Task` | valeur d'énumération |
| `renderer::NkShaderStage::NK_TESS_CTRL` | `renderer::NkShaderStage::NK_ShaderStage_Tess_Ctrl` | valeur d'énumération |
| `renderer::NkShaderStage::NK_TESS_EVAL` | `renderer::NkShaderStage::NK_ShaderStage_Tess_Eval` | valeur d'énumération |
| `renderer::NkShaderStage::NK_VERTEX` | `renderer::NkShaderStage::NK_ShaderStage_Vertex` | valeur d'énumération |
| `renderer::NkSimTarget::AUTO` | `renderer::NkSimTarget::NK_SimTarget_Auto` | valeur d'énumération |
| `renderer::NkSimTarget::CPU` | `renderer::NkSimTarget::NK_SimTarget_CPU` | valeur d'énumération |
| `renderer::NkSimTarget::GPU` | `renderer::NkSimTarget::NK_SimTarget_GPU` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_ALIEN` | `renderer::NkSkyModel::NK_SkyModel_Alien` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_ATMOSPHERE` | `renderer::NkSkyModel::NK_SkyModel_Atmosphere` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_GRADIENT` | `renderer::NkSkyModel::NK_SkyModel_Gradient` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_HOSEK` | `renderer::NkSkyModel::NK_SkyModel_Hosek` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_PHYSICAL` | `renderer::NkSkyModel::NK_SkyModel_Physical` | valeur d'énumération |
| `renderer::NkSkyModel::NK_SKY_PRAGUE` | `renderer::NkSkyModel::NK_SkyModel_Prague` | valeur d'énumération |
| `renderer::NkStreamState::NK_EVICTING` | `renderer::NkStreamState::NK_StreamState_Evicting` | valeur d'énumération |
| `renderer::NkStreamState::NK_LOADING` | `renderer::NkStreamState::NK_StreamState_Loading` | valeur d'énumération |
| `renderer::NkStreamState::NK_PENDING` | `renderer::NkStreamState::NK_StreamState_Pending` | valeur d'énumération |
| `renderer::NkStreamState::NK_RESIDENT` | `renderer::NkStreamState::NK_StreamState_Resident` | valeur d'énumération |
| `renderer::NkStreamState::NK_UNLOADED` | `renderer::NkStreamState::NK_StreamState_Unloaded` | valeur d'énumération |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_DESSINE` | `renderer::NkRenderLook::NK_RenderLook_Drawn` | valeur d'énumération |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_PERSONNALISE` | `renderer::NkRenderLook::NK_RenderLook_Custom` | valeur d'énumération |
| `renderer::NkStyleRendu::NK_STYLE_RENDU_REALISTE` | `renderer::NkRenderLook::NK_RenderLook_Realistic` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_2D_ESSENTIALS` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_2D_Essentials` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_3D_BASE` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_3D_Base` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_ALL` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_All` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_ANIMATION` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Animation` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_DEBUG` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Debug` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_GPU_CULLING` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_GPU_Culling` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_NONE` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_None` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_OFFSCREEN` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Offscreen` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_OVERLAY` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Overlay` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_POST_PROCESS` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Post_Process` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_RAYTRACING` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Raytracing` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_RENDER2D` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Render_2D` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_RENDER3D` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Render_3D` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_SHADOW` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Shadow` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_SIMULATION` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Simulation` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_TEXT` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_Text` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_UI` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_UI` | valeur d'énumération |
| `renderer::NkSubsystemFlags::NK_SS_VFX` | `renderer::NkSubsystemFlags::NK_SubsystemFlags_VFX` | valeur d'énumération |
| `renderer::NkTerrainCouche::NK_TERRAIN_HERBE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Grass` | valeur d'énumération |
| `renderer::NkTerrainCouche::NK_TERRAIN_NEIGE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Snow` | valeur d'énumération |
| `renderer::NkTerrainCouche::NK_TERRAIN_ROCHE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Rock` | valeur d'énumération |
| `renderer::NkTerrainCouche::NK_TERRAIN_TERRE` | `renderer::NkTerrainLayer::NK_TerrainLayer_Dirt` | valeur d'énumération |
| `renderer::NkTerrainStatut::NK_CANAL_ABSENT` | `renderer::NkTerrainStatus::NK_TerrainStatus_Missing_Channel` | valeur d'énumération |
| `renderer::NkTerrainStatut::NK_FORMAT_INCONNU` | `renderer::NkTerrainStatus::NK_TerrainStatus_Unknown_Format` | valeur d'énumération |
| `renderer::NkTerrainStatut::NK_IMAGE_INVALIDE` | `renderer::NkTerrainStatus::NK_TerrainStatus_Invalid_Image` | valeur d'énumération |
| `renderer::NkTerrainStatut::NK_IMAGE_TROP_PETITE` | `renderer::NkTerrainStatus::NK_TerrainStatus_Image_Too_Small` | valeur d'énumération |
| `renderer::NkTerrainStatut::NK_OK` | `renderer::NkTerrainStatus::NK_TerrainStatus_OK` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_ALBEDO` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Albedo` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_BANDS` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Bands` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_DESSIN` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Dessin` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_INDIRECT` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Indirect` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_MATCAP` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Matcap` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_OUTLINE` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Outline` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_RIM` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Rim` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_COLOR` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Color` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_SMOOTH` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Smooth` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_SHADOW_TH` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Shadow_Th` | valeur d'énumération |
| `renderer::NkToonOverrideBit::NK_TOON_O_SPEC` | `renderer::NkToonOverrideBit::NK_ToonOverrideBit_Spec` | valeur d'énumération |
| `renderer::NkUVRefus::AreteNonManifold` | `renderer::NkUVRefusal::NK_UVRefusal_Non_Manifold_Edge` | valeur d'énumération |
| `renderer::NkUVRefus::Aucun` | `renderer::NkUVRefusal::NK_UVRefusal_None` | valeur d'énumération |
| `renderer::NkUVRefus::CoinsSoudes` | `renderer::NkUVRefusal::NK_UVRefusal_Welded_Corners` | valeur d'énumération |
| `renderer::NkUVRefus::IlotNonDisque` | `renderer::NkUVRefusal::NK_UVRefusal_Island_Not_Disk` | valeur d'énumération |
| `renderer::NkUVRefus::MaillageVide` | `renderer::NkUVRefusal::NK_UVRefusal_Empty_Mesh` | valeur d'énumération |
| `renderer::NkUVRefus::SolveurNonConverge` | `renderer::NkUVRefusal::NK_UVRefusal_Solver_Not_Converged` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_BITANGENT` | `renderer::NkVertexAttr::NK_VertexAttr_Bitangent` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_COLOR` | `renderer::NkVertexAttr::NK_VertexAttr_Color` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_CUSTOM` | `renderer::NkVertexAttr::NK_VertexAttr_Custom` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_JOINTS` | `renderer::NkVertexAttr::NK_VertexAttr_Joints` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_NORMAL` | `renderer::NkVertexAttr::NK_VertexAttr_Normal` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_POSITION` | `renderer::NkVertexAttr::NK_VertexAttr_Position` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_TANGENT` | `renderer::NkVertexAttr::NK_VertexAttr_Tangent` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_TEXCOORD0` | `renderer::NkVertexAttr::NK_VertexAttr_Texcoord_0` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_TEXCOORD1` | `renderer::NkVertexAttr::NK_VertexAttr_Texcoord_1` | valeur d'énumération |
| `renderer::NkVertexAttr::NK_WEIGHTS` | `renderer::NkVertexAttr::NK_VertexAttr_Weights` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_F1` | `renderer::NkVertexFmt::NK_VertexFmt_F1` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_F2` | `renderer::NkVertexFmt::NK_VertexFmt_F2` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_F3` | `renderer::NkVertexFmt::NK_VertexFmt_F3` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_F4` | `renderer::NkVertexFmt::NK_VertexFmt_F4` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_U16x4` | `renderer::NkVertexFmt::NK_VertexFmt_U16_X4` | valeur d'énumération |
| `renderer::NkVertexFmt::NK_U8x4_NORM` | `renderer::NkVertexFmt::NK_VertexFmt_U8_X4_Norm` | valeur d'énumération |
| `renderer::NkViewMode::NK_AO` | `renderer::NkViewMode::NK_ViewMode_AO` | valeur d'énumération |
| `renderer::NkViewMode::NK_DEPTH` | `renderer::NkViewMode::NK_ViewMode_Depth` | valeur d'énumération |
| `renderer::NkViewMode::NK_NORMALS` | `renderer::NkViewMode::NK_ViewMode_Normals` | valeur d'énumération |
| `renderer::NkViewMode::NK_SOLID` | `renderer::NkViewMode::NK_ViewMode_Solid` | valeur d'énumération |
| `renderer::NkViewMode::NK_UNLIT` | `renderer::NkViewMode::NK_ViewMode_Unlit` | valeur d'énumération |
| `renderer::NkViewMode::NK_UV` | `renderer::NkViewMode::NK_ViewMode_UV` | valeur d'énumération |
| `renderer::NkViewMode::NK_WIREFRAME` | `renderer::NkViewMode::NK_ViewMode_Wireframe` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_ADD` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Add` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_COUNT` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Count` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_FLATTEN` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Flatten` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_PAINT` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Paint` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_SMOOTH` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Smooth` | valeur d'énumération |
| `renderer::NkVoxelBrushMode::NK_SUB` | `renderer::NkVoxelBrushMode::NK_VoxelBrushMode_Sub` | valeur d'énumération |
| `renderer::NkVoxelFalloff::NK_CONSTANT` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Constant` | valeur d'énumération |
| `renderer::NkVoxelFalloff::NK_COUNT` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Count` | valeur d'énumération |
| `renderer::NkVoxelFalloff::NK_LINEAR` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Linear` | valeur d'énumération |
| `renderer::NkVoxelFalloff::NK_SMOOTH` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Smooth` | valeur d'énumération |
| `renderer::NkVoxelFalloff::NK_SPHERE` | `renderer::NkVoxelFalloff::NK_VoxelFalloff_Sphere` | valeur d'énumération |
| `renderer::NkVoxelForme::NK_VOXEL_FORME_BOITE` | `renderer::NkVoxelShape::NK_VoxelShape_Box` | valeur d'énumération |
| `renderer::NkVoxelForme::NK_VOXEL_FORME_ELLIPSOIDE` | `renderer::NkVoxelShape::NK_VoxelShape_Ellipsoid` | valeur d'énumération |
| `renderer::NkVSMShadowQuality::NONE` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_None` | valeur d'énumération |
| `renderer::NkVSMShadowQuality::PCF3x3` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCF3_X3` | valeur d'énumération |
| `renderer::NkVSMShadowQuality::PCF5x5` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCF5_X5` | valeur d'énumération |
| `renderer::NkVSMShadowQuality::PCSS` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_PCSS` | valeur d'énumération |
| `renderer::NkVSMShadowQuality::POISSON` | `renderer::NkVSMShadowQuality::NK_VSMShadowQuality_Poisson` | valeur d'énumération |
| `renderer::NkVSMSlotType::DIR_CASCADE` | `renderer::NkVSMSlotType::NK_VSMSlotType_Dir_Cascade` | valeur d'énumération |
| `renderer::NkVSMSlotType::POINT_FACE` | `renderer::NkVSMSlotType::NK_VSMSlotType_Point_Face` | valeur d'énumération |
| `renderer::NkVSMSlotType::SPOT` | `renderer::NkVSMSlotType::NK_VSMSlotType_Spot` | valeur d'énumération |
| `renderer::matgraph::detail::MatCopieNom` | `renderer::matgraph::detail::MatCopyName` | fonction |
| `renderer::matgraph::detail::MatLongueur` | `renderer::matgraph::detail::MatLength` | fonction |
| `renderer::matgraph::detail::OpEst` | `renderer::matgraph::detail::OpIs` | fonction |
| `renderer::matgraph::detail::PutNom` | `renderer::matgraph::detail::PutName` | fonction |
| `renderer::matgraph::detail::PutValeur` | `renderer::matgraph::detail::PutValue` | fonction |
| `renderer::matgraph::detail::TrouveSourceParPixel` | `renderer::matgraph::detail::FindSourcePerPixel` | fonction |
| `renderer::matgraph::NkMatCanalUVAt` | `renderer::matgraph::NkMatUVChannelAt` | fonction |
| `renderer::matgraph::NkMatCanalUVCount` | `renderer::matgraph::NkMatUVChannelCount` | fonction |
| `renderer::matgraph::NkMatCleEgale` | `renderer::matgraph::NkMatKeyEquals` | fonction |
| `renderer::matgraph::NkMatConvNormaleAt` | `renderer::matgraph::NkMatNormalConvAt` | fonction |
| `renderer::matgraph::NkMatConvNormaleCount` | `renderer::matgraph::NkMatNormalConvCount` | fonction |
| `renderer::matgraph::NkMatCourbeErreurNom` | `renderer::matgraph::NkMatCurveErrorName` | fonction |
| `renderer::matgraph::NkMatEnregistreGroupe` | `renderer::matgraph::NkMatRegisterGroup` | fonction |
| `renderer::matgraph::NkMatEtageSortieAt` | `renderer::matgraph::NkMatOutputStageAt` | fonction |
| `renderer::matgraph::NkMatEtageSortieCount` | `renderer::matgraph::NkMatOutputStageCount` | fonction |
| `renderer::matgraph::NkMatLisCourbe` | `renderer::matgraph::NkMatReadCurve` | fonction |
| `renderer::matgraph::NkMatNoeudsPourPrise` | `renderer::matgraph::NkMatNodesForSocket` | fonction |
| `renderer::matgraph::NkMatNoeudsPourPriseDe` | `renderer::matgraph::NkMatNodesForSocketOf` | fonction |
| `renderer::matgraph::NkMatNomPublicValide` | `renderer::matgraph::NkMatValidPublicName` | fonction |
| `renderer::matgraph::NkMatOpVecteurAt` | `renderer::matgraph::NkMatVectorOpAt` | fonction |
| `renderer::matgraph::NkMatOpVecteurCount` | `renderer::matgraph::NkMatVectorOpCount` | fonction |
| `renderer::matgraph::NkMatOpVecteurRendUnScalaire` | `renderer::matgraph::NkMatVectorOpReturnsScalar` | fonction |
| `renderer::matgraph::NkMatPriseAccepteUnLien` | `renderer::matgraph::NkMatSocketAcceptsLink` | fonction |
| `renderer::matgraph::NkMatRampeErreurNom` | `renderer::matgraph::NkMatRampErrorName` | fonction |
| `renderer::matgraph::NkMatRegistreErreurNom` | `renderer::matgraph::NkMatRegistryErrorName` | fonction |
| `renderer::matgraph::NkMatTrouveAttribut` | `renderer::matgraph::NkMatFindAttribute` | fonction |
| `renderer::matgraph::NkMatTrouveBornage` | `renderer::matgraph::NkMatFindClamping` | fonction |
| `renderer::matgraph::NkMatTrouveCanalUV` | `renderer::matgraph::NkMatFindUVChannel` | fonction |
| `renderer::matgraph::NkMatTrouveConvNormale` | `renderer::matgraph::NkMatFindNormalConv` | fonction |
| `renderer::matgraph::NkMatTrouveEtageSortie` | `renderer::matgraph::NkMatFindOutputStage` | fonction |
| `renderer::matgraph::NkMatTrouveInterp` | `renderer::matgraph::NkMatFindInterp` | fonction |
| `renderer::matgraph::NkMatTrouveOperation` | `renderer::matgraph::NkMatFindOperation` | fonction |
| `renderer::matgraph::NkMatTrouveOpVecteur` | `renderer::matgraph::NkMatFindVectorOp` | fonction |
| `renderer::matgraph::NkMatTrouveTypeDegrade` | `renderer::matgraph::NkMatFindGradientType` | fonction |
| `renderer::matgraph::NkMatTrouveTypeOnde` | `renderer::matgraph::NkMatFindWaveType` | fonction |
| `renderer::NkAdAjouterPaquet` | `renderer::NkAdAddPacket` | fonction |
| `renderer::NkAdErreurType` | `renderer::NkAdStandardError` | fonction |
| `renderer::NkAdEtat` | `renderer::NkAdState` | fonction |
| `renderer::NkAdMasque` | `renderer::NkAdMask` | fonction |
| `renderer::NkAdVarianceEchantillon` | `renderer::NkAdSampleVariance` | fonction |
| `renderer::NkAgrandirEchelle` | `renderer::NkUpscaleScale` | fonction |
| `renderer::NkAgrandirLireReel` | `renderer::NkUpscaleReadReal` | fonction |
| `renderer::NkAgrandirNoyau` | `renderer::NkUpscaleKernel` | fonction |
| `renderer::NkAgrandirSansRejet` | `renderer::NkUpscaleNoRejection` | fonction |
| `renderer::NkAgrandirTaille` | `renderer::NkUpscaleSize` | fonction |
| `renderer::NkAmbianceNombre` | `renderer::NkAmbienceCount` | fonction |
| `renderer::NkArgileCleTempsReel` | `renderer::NkClayRealtimeKey` | fonction |
| `renderer::NkArgileLireEnv` | `renderer::NkClayReadEnv` | fonction |
| `renderer::NkArgileLireLigne` | `renderer::NkClayReadLine` | fonction |
| `renderer::NkArgilePrereglageNom` | `renderer::NkClayPresetName` | fonction |
| `renderer::NkArgileVersTraceur` | `renderer::NkClayToTracer` | fonction |
| `renderer::NkBrumeCouleurHorizon` | `renderer::NkFogHorizonColor` | fonction |
| `renderer::NkClBornePics` | `renderer::NkClClampPeaks` | fonction |
| `renderer::NkClCle` | `renderer::NkClKey` | fonction |
| `renderer::NkClCuire` | `renderer::NkClBake` | fonction |
| `renderer::NkClEcrire` | `renderer::NkClWrite` | fonction |
| `renderer::NkCleProfondeur` | `renderer::NkDepthKey` | fonction |
| `renderer::NkCpDensiteDepuisTaille` | `renderer::NkCpDensityFromSize` | fonction |
| `renderer::NkCpTaillePaillette` | `renderer::NkCpFlakeSize` | fonction |
| `renderer::NkCreatureConstruirePeau` | `renderer::NkCreatureBuildSkin` | fonction |
| `renderer::NkCreatureLireScene` | `renderer::NkCreatureReadScene` | fonction |
| `renderer::NkCreatureMesurer` | `renderer::NkCreatureMeasure` | fonction |
| `renderer::NkCreaturePoserVolumes` | `renderer::NkCreaturePlaceVolumes` | fonction |
| `renderer::NkDejaTrie` | `renderer::NkAlreadySorted` | fonction |
| `renderer::NkEditNettoyerIsoles` | `renderer::NkEditCleanIsolated` | fonction |
| `renderer::NkEstNaN` | `renderer::NkIsNaN` | fonction |
| `renderer::NkEtalonnageCuire` | `renderer::NkGradingBake` | fonction |
| `renderer::NkEtalonnageLireTable` | `renderer::NkGradingReadTable` | fonction |
| `renderer::NkEtalonnageLireTexte` | `renderer::NkGradingReadText` | fonction |
| `renderer::NkEtalonnageNomPreregle` | `renderer::NkGradingPresetName` | fonction |
| `renderer::NkEtalonnageTraceurCopier` | `renderer::NkTracerGradingCopy` | fonction |
| `renderer::NkEtalonnageTraceurGrain` | `renderer::NkTracerGradingGrain` | fonction |
| `renderer::NkEtalonnageTraceurGrainForce` | `renderer::NkTracerGradingGrainStrength` | fonction |
| `renderer::NkEtalonnageTraceurPixel` | `renderer::NkTracerGradingPixel` | fonction |
| `renderer::NkEtalonnageTraceurPoser` | `renderer::NkTracerGradingSet` | fonction |
| `renderer::NkEtalonnerCouleur` | `renderer::NkGradeColor` | fonction |
| `renderer::NkFamilleConnue` | `renderer::NkFamilyKnown` | fonction |
| `renderer::NkFamilleConstruire` | `renderer::NkFamilyBuild` | fonction |
| `renderer::NkFamilleDimensionPlausible` | `renderer::NkFamilyPlausibleDimension` | fonction |
| `renderer::NkFamilleFichierCharger` | `renderer::NkFamilyFileLoad` | fonction |
| `renderer::NkFamilleFichierConnue` | `renderer::NkFamilyFileKnown` | fonction |
| `renderer::NkFamilleFichierConstruire` | `renderer::NkFamilyFileBuild` | fonction |
| `renderer::NkFamilleFichierDossier` | `renderer::NkFamilyFileFolder` | fonction |
| `renderer::NkFamilleFichierFormulaire` | `renderer::NkFamilyFileForm` | fonction |
| `renderer::NkFamilleFichierNom` | `renderer::NkFamilyFileName` | fonction |
| `renderer::NkFamilleFormulaire` | `renderer::NkFamilyForm` | fonction |
| `renderer::NkFamilleNom` | `renderer::NkFamilyName` | fonction |
| `renderer::NkFamilleValeurAutorisee` | `renderer::NkFamilyAllowedValue` | fonction |
| `renderer::NkLireReelSigne` | `renderer::NkReadSignedReal` | fonction |
| `renderer::NkLumieresAjouterLuminaires` | `renderer::NkLightsAddLuminaires` | fonction |
| `renderer::NkLumiereValeurPourVue` | `renderer::NkLightValueForView` | fonction |
| `renderer::NkMatiereChemin` | `renderer::NkMaterialPath` | fonction |
| `renderer::NkMatiereGenerer` | `renderer::NkMaterialGenerate` | fonction |
| `renderer::NkMotionCommeGeometrieGL` | `renderer::NkMotionLikeGeometryGL` | fonction |
| `renderer::NkOmbreContact` | `renderer::NkContactShadow` | fonction |
| `renderer::NkOmbreContactReglage` | `renderer::NkContactShadowSetting` | fonction |
| `renderer::NkPostFinitionTraceur` | `renderer::NkTracerPostFinish` | fonction |
| `renderer::NkPostVignetteTraceur` | `renderer::NkTracerPostVignette` | fonction |
| `renderer::NkR32CauseNom` | `renderer::NkR32CauseName` | fonction |
| `renderer::NkR32ConstruirePeau` | `renderer::NkR32BuildSkin` | fonction |
| `renderer::NkR32Empreinte` | `renderer::NkR32Fingerprint` | fonction |
| `renderer::NkR32PileEcrire` | `renderer::NkR32StackWrite` | fonction |
| `renderer::NkR32PileLire` | `renderer::NkR32StackRead` | fonction |
| `renderer::NkR32StatutNom` | `renderer::NkR32StatusName` | fonction |
| `renderer::NkRrAjusterSceneSondes` | `renderer::NkRrFitProbeScene` | fonction |
| `renderer::NkRrBancReglagesImage` | `renderer::NkRrImageSettingsBench` | fonction |
| `renderer::NkRrBancSansFenetre` | `renderer::NkRrWindowlessBench` | fonction |
| `renderer::NkRrCheminCartePrecalculee` | `renderer::NkRrPrecomputedMapPath` | fonction |
| `renderer::NkRrCheminCle` | `renderer::NkRrKeyPath` | fonction |
| `renderer::NkRrCheminLumiereEntiere` | `renderer::NkRrFullLightPath` | fonction |
| `renderer::NkRrCleTempsReel` | `renderer::NkRrRealtimeKey` | fonction |
| `renderer::NkRrCuireCarteLumiere` | `renderer::NkRrBakeLightMap` | fonction |
| `renderer::NkRrCuireSondesReflet` | `renderer::NkRrBakeReflectionProbes` | fonction |
| `renderer::NkRrEcrireLumiere` | `renderer::NkRrWriteLight` | fonction |
| `renderer::NkRrEcrireLumierePrecalculee` | `renderer::NkRrWritePrecomputedLight` | fonction |
| `renderer::NkRrEmpreinteAtlas` | `renderer::NkRrAtlasFingerprint` | fonction |
| `renderer::NkRrFacteurCielTraceur` | `renderer::NkRrTracerSkyFactor` | fonction |
| `renderer::NkRrGrilleOuvrir` | `renderer::NkRrGridOpen` | fonction |
| `renderer::NkRrGrilleRemplir` | `renderer::NkRrGridFill` | fonction |
| `renderer::NkRrImageBorner` | `renderer::NkRrImageClamp` | fonction |
| `renderer::NkRrImageChemin` | `renderer::NkRrImagePath` | fonction |
| `renderer::NkRrImageCuireCiel` | `renderer::NkRrImageBakeSky` | fonction |
| `renderer::NkRrImageEcarts` | `renderer::NkRrImageDeviations` | fonction |
| `renderer::NkRrImageEcrire` | `renderer::NkRrImageWrite` | fonction |
| `renderer::NkRrImageLire` | `renderer::NkRrImageRead` | fonction |
| `renderer::NkRrImageLireFichier` | `renderer::NkRrImageReadFile` | fonction |
| `renderer::NkRrLectureSelonReflets` | `renderer::NkRrReadByReflections` | fonction |
| `renderer::NkRrLierSondes` | `renderer::NkRrBindProbes` | fonction |
| `renderer::NkRrLireLumierePrecalculee` | `renderer::NkRrReadPrecomputedLight` | fonction |
| `renderer::NkRrLireLumierePrecalculeeFichier` | `renderer::NkRrReadPrecomputedLightFile` | fonction |
| `renderer::NkRrMatiereCreer` | `renderer::NkRrMaterialCreate` | fonction |
| `renderer::NkRrMorceauLocal` | `renderer::NkRrLocalPiece` | fonction |
| `renderer::NkRrMorceauxSurfaces` | `renderer::NkRrSurfacePieces` | fonction |
| `renderer::NkRrNomLecture` | `renderer::NkRrReadName` | fonction |
| `renderer::NkRrNomQualite` | `renderer::NkRrQualityName` | fonction |
| `renderer::NkRrOuvrirSondes` | `renderer::NkRrOpenProbes` | fonction |
| `renderer::NkRrPlacerCarteLumiere` | `renderer::NkRrPlaceLightMap` | fonction |
| `renderer::NkRrPoserAmbianceTraceur` | `renderer::NkRrSetTracerAmbience` | fonction |
| `renderer::NkRrPoserPrecalcul` | `renderer::NkRrSetPrecompute` | fonction |
| `renderer::NkRrPrepareeChemin` | `renderer::NkRrPreparedPath` | fonction |
| `renderer::NkRrPrepareeEcrire` | `renderer::NkRrPreparedWrite` | fonction |
| `renderer::NkRrPrepareeEmpreinte` | `renderer::NkRrPreparedFingerprint` | fonction |
| `renderer::NkRrPrepareeLire` | `renderer::NkRrPreparedRead` | fonction |
| `renderer::NkRrReglagesDeLaQualite` | `renderer::NkRrQualitySettings` | fonction |
| `renderer::NkRrRetirerPrecalcul` | `renderer::NkRrRemovePrecompute` | fonction |
| `renderer::NkRrSondesCuire` | `renderer::NkRrProbesBake` | fonction |
| `renderer::NkRrVueAvancer` | `renderer::NkRrViewAdvance` | fonction |
| `renderer::NkRrVueDepartSiBouge` | `renderer::NkRrViewRestartIfMoved` | fonction |
| `renderer::NkRrVueEcrire` | `renderer::NkRrViewWrite` | fonction |
| `renderer::NkRrVueEcrirePng` | `renderer::NkRrViewWritePng` | fonction |
| `renderer::NkRrVueLire` | `renderer::NkRrViewRead` | fonction |
| `renderer::NkRrVueOublier` | `renderer::NkRrViewForget` | fonction |
| `renderer::NkRrVueTailleTravail` | `renderer::NkRrViewWorkSize` | fonction |
| `renderer::NkSableDeformabiliteDepuisPoids` | `renderer::NkSandDeformabilityFromWeights` | fonction |
| `renderer::NkSableEcrireSommets` | `renderer::NkSandWriteVertices` | fonction |
| `renderer::NkSableEmpreinte` | `renderer::NkSandFootprint` | fonction |
| `renderer::NkSableEmpreinteCapsule` | `renderer::NkSandCapsuleFootprint` | fonction |
| `renderer::NkSableHauteur` | `renderer::NkSandHeight` | fonction |
| `renderer::NkSableHauteurCombinee` | `renderer::NkSandCombinedHeight` | fonction |
| `renderer::NkSableHauteurs` | `renderer::NkSandHeights` | fonction |
| `renderer::NkSableInitDepuisNiveaux` | `renderer::NkSandInitFromLevels` | fonction |
| `renderer::NkSablePoserCone` | `renderer::NkSandPlaceCone` | fonction |
| `renderer::NkSableStatutNom` | `renderer::NkSandStatusName` | fonction |
| `renderer::NkScCielTypeCosDemiAngle` | `renderer::NkScSkyTypeCosHalfAngle` | fonction |
| `renderer::NkScCielTypeCouverture` | `renderer::NkScSkyTypeCoverage` | fonction |
| `renderer::NkScCielTypeLire` | `renderer::NkScSkyTypeRead` | fonction |
| `renderer::NkScCielTypeNom` | `renderer::NkScSkyTypeName` | fonction |
| `renderer::NkScPiecesSombres` | `renderer::NkScDarkRooms` | fonction |
| `renderer::NkScPiecesSombresNombre` | `renderer::NkScDarkRoomCount` | fonction |
| `renderer::NkSculptMasqueIgnore` | `renderer::NkSculptMaskIgnored` | fonction |
| `renderer::NkSdCuire` | `renderer::NkSdBake` | fonction |
| `renderer::NkSdDepuisDemi` | `renderer::NkSdFromHalf` | fonction |
| `renderer::NkSdVersDemi` | `renderer::NkSdToHalf` | fonction |
| `renderer::NkSrCote` | `renderer::NkSrSide` | fonction |
| `renderer::NkSrCuire` | `renderer::NkSrBake` | fonction |
| `renderer::NkSrEcrire` | `renderer::NkSrWrite` | fonction |
| `renderer::NkSsrParDefaut` | `renderer::NkSsrDefaults` | fonction |
| `renderer::NkTaaMasqueFeuillage` | `renderer::NkTaaFoliageMask` | fonction |
| `renderer::NkTaaVariantesBits` | `renderer::NkTaaVariantBits` | fonction |
| `renderer::NkTableCubeLire` | `renderer::NkCubeTableRead` | fonction |
| `renderer::NkTcAttendreEcritures` | `renderer::NkTcWaitWrites` | fonction |
| `renderer::NkTcBancMilieu` | `renderer::NkTcMediumBench` | fonction |
| `renderer::NkTcLibererGPU` | `renderer::NkTcReleaseGPU` | fonction |
| `renderer::NkTcMilieuBoite` | `renderer::NkTcMediumBox` | fonction |
| `renderer::NkTcPoserLumieres` | `renderer::NkTcSetLights` | fonction |
| `renderer::NkTcPoserMilieu` | `renderer::NkTcSetMedium` | fonction |
| `renderer::NkTcRayonsSonde` | `renderer::NkTcProbeRays` | fonction |
| `renderer::NkTcSondesGPUFinir` | `renderer::NkTcGPUProbesFinish` | fonction |
| `renderer::NkTcTransmissionRayon` | `renderer::NkTcRayTransmission` | fonction |
| `renderer::NkTerrainDepuisHeightMap` | `renderer::NkTerrainFromHeightMap` | fonction |
| `renderer::NkTerrainDepuisNiveaux` | `renderer::NkTerrainFromLevels` | fonction |
| `renderer::NkTerrainHauteurDepuisNiveau` | `renderer::NkTerrainHeightFromLevel` | fonction |
| `renderer::NkTerrainLireNiveaux` | `renderer::NkTerrainReadLevels` | fonction |
| `renderer::NkTerrainPoidsDepuisPente` | `renderer::NkTerrainWeightsFromSlope` | fonction |
| `renderer::NkTerrainPoidsDuMaillage` | `renderer::NkTerrainMeshWeights` | fonction |
| `renderer::NkTerrainSplatmapDepuisPoids` | `renderer::NkTerrainSplatmapFromWeights` | fonction |
| `renderer::NkTerrainStatutNom` | `renderer::NkTerrainStatusName` | fonction |
| `renderer::NkTrierParProfondeur` | `renderer::NkSortByDepth` | fonction |
| `renderer::NkTriInsertionReference` | `renderer::NkReferenceInsertionSort` | fonction |
| `renderer::NkTriStableProfondeurs` | `renderer::NkStableDepthSort` | fonction |
| `renderer::NkUVRefusName` | `renderer::NkUVRefusalName` | fonction |
| `renderer::NkVxSondesCuire` | `renderer::NkVxProbesBake` | fonction |
| `renderer::NkZrCoins` | `renderer::NkZrCorners` | fonction |
| `renderer::NkZrEcrireLigne` | `renderer::NkZrWriteLine` | fonction |
| `renderer::NkZrLireLigne` | `renderer::NkZrReadLine` | fonction |
| `renderer::NkZrLireTexte` | `renderer::NkZrReadText` | fonction |
| `renderer::NkZrNomDebruitage` | `renderer::NkZrDenoiseName` | fonction |
| `renderer::NkZrPoids` | `renderer::NkZrWeights` | fonction |
| `renderer::NkZrResoudre` | `renderer::NkZrSolve` | fonction |
| `renderer::pontoidn::Liberer` | `renderer::oidnbridge::Release` | fonction |
| `renderer::matgraph::detail::NkMatEvalCPU::Entree` | `renderer::matgraph::detail::NkMatEvalCPU::Entry` | méthode |
| `renderer::matgraph::detail::NkMatEvalCPU::Sortie` | `renderer::matgraph::detail::NkMatEvalCPU::Output` | méthode |
| `renderer::matgraph::NkMatCompileResult::TrouveParam` | `renderer::matgraph::NkMatCompileResult::FindParam` | méthode |
| `renderer::matgraph::NkMatCompileResult::TrouveSortie` | `renderer::matgraph::NkMatCompileResult::FindOutput` | méthode |
| `renderer::matgraph::NkMatRegistreProtos::Trouve` | `renderer::matgraph::NkMatRegistreProtos::Found` | méthode |
| `renderer::matgraph::NkMatRegistreProtos::Vide` | `renderer::matgraph::NkMatRegistreProtos::Empty` | méthode |
| `renderer::NkCourbeTons::EstIdentite` | `renderer::NkToneCurve::IsIdentity` | méthode |
| `renderer::NkCourbeTons::Evaluer` | `renderer::NkToneCurve::Evaluate` | méthode |
| `renderer::NkDenoiserSystem::LibererOIDN` | `renderer::NkDenoiserSystem::ReleaseOIDN` | méthode |
| `renderer::NkDenoiserSystem::OIDNDisponible` | `renderer::NkDenoiserSystem::OIDNAvailable` | méthode |
| `renderer::NkEditMesh::CompteTrait` | `renderer::NkEditMesh::CountStroke` | méthode |
| `renderer::NkEditMesh::CompteTraitInterieur` | `renderer::NkEditMesh::CountInnerStroke` | méthode |
| `renderer::NkEditMesh::EffaceTrait` | `renderer::NkEditMesh::EraseStroke` | méthode |
| `renderer::NkEditMesh::FaceSelAJour` | `renderer::NkEditMesh::FaceSelUpToDate` | méthode |
| `renderer::NkEditMesh::SelectionnerTrait` | `renderer::NkEditMesh::SelectStroke` | méthode |
| `renderer::NkEditMesh::TraceTrait` | `renderer::NkEditMesh::TraceStroke` | méthode |
| `renderer::NkEditOverlayStyle::Actif` | `renderer::NkEditOverlayStyle::Active` | méthode |
| `renderer::NkEditOverlayStyle::DemiMonde` | `renderer::NkEditOverlayStyle::HalfWorld` | méthode |
| `renderer::NkEnvironmentSystem::AttendreIBL` | `renderer::NkEnvironmentSystem::WaitIBL` | méthode |
| `renderer::NkEnvironmentSystem::EcrireIBL` | `renderer::NkEnvironmentSystem::WriteIBL` | méthode |
| `renderer::NkEnvironmentSystem::GetEchelleStockage` | `renderer::NkEnvironmentSystem::GetStorageScale` | méthode |
| `renderer::NkEnvironmentSystem::GetTableBrdfTraceur` | `renderer::NkEnvironmentSystem::GetTracerBrdfTable` | méthode |
| `renderer::NkEnvironmentSystem::SetTableBrdfTraceur` | `renderer::NkEnvironmentSystem::SetTracerBrdfTable` | méthode |
| `renderer::NkEtalonnage::EstNeutre` | `renderer::NkColorGrading::IsNeutral` | méthode |
| `renderer::NkEtalonnagePixel::Actif` | `renderer::NkColorGradingPixel::Active` | méthode |
| `renderer::NkFinition::Actif` | `renderer::NkFinish::Active` | méthode |
| `renderer::NkFluidGrid::AdvectFluxUnePasse` | `renderer::NkFluidGrid::AdvectFluxSinglePass` | méthode |
| `renderer::NkFluidGrid::AdvectFluxUnePasseLimitee` | `renderer::NkFluidGrid::AdvectFluxSinglePassLimited` | méthode |
| `renderer::NkMaterial::SetCouleursExactes` | `renderer::NkMaterial::SetExactColors` | méthode |
| `renderer::NkMaterial::SetDecoupeAlpha` | `renderer::NkMaterial::SetAlphaCutout` | méthode |
| `renderer::NkMaterial::SetEauDeuxPasses` | `renderer::NkMaterial::SetWaterTwoPasses` | méthode |
| `renderer::NkMaterial::SetEncre` | `renderer::NkMaterial::SetInk` | méthode |
| `renderer::NkMaterialInstance::SetCouleursExactes` | `renderer::NkMaterialInstance::SetExactColors` | méthode |
| `renderer::NkMaterialInstance::SetDecoupeAlpha` | `renderer::NkMaterialInstance::SetAlphaCutout` | méthode |
| `renderer::NkMaterialInstance::SetEauDeuxPasses` | `renderer::NkMaterialInstance::SetWaterTwoPasses` | méthode |
| `renderer::NkMaterialInstance::SetEncre` | `renderer::NkMaterialInstance::SetInk` | méthode |
| `renderer::NkMaterialSystem::InstanceEauDeuxPasses` | `renderer::NkMaterialSystem::InstanceWaterTwoPasses` | méthode |
| `renderer::NkMaterialSystem::InstanceEncrePx` | `renderer::NkMaterialSystem::InstanceInkPx` | méthode |
| `renderer::NkMaterialSystem::SetFeuillageCouverture` | `renderer::NkMaterialSystem::SetFoliageCoverage` | méthode |
| `renderer::NkPostProcessStack::ExpositionLocaleDepuisForce` | `renderer::NkPostProcessStack::LocalExposureFromStrength` | méthode |
| `renderer::NkPostProcessStack::GammaCouleurLUT` | `renderer::NkPostProcessStack::ColorGammaLUT` | méthode |
| `renderer::NkPostProcessStack::GammaSortie` | `renderer::NkPostProcessStack::OutputGamma` | méthode |
| `renderer::NkPostProcessStack::TAAMasqueFeuillage` | `renderer::NkPostProcessStack::TAAFoliageMask` | méthode |
| `renderer::NkR32Document::AjouterOs` | `renderer::NkR32Document::AddBone` | méthode |
| `renderer::NkR32Document::FusionnerOs` | `renderer::NkR32Document::MergeBones` | méthode |
| `renderer::NkR32Document::Trouver` | `renderer::NkR32Document::Find` | méthode |
| `renderer::NkR32Pile::Ajouter` | `renderer::NkR32Stack::Add` | méthode |
| `renderer::NkRefletsEcran::JeuSuivant` | `renderer::NkScreenReflections::NextSet` | méthode |
| `renderer::NkRefletsEcran::TailleDemi` | `renderer::NkScreenReflections::HalfSize` | méthode |
| `renderer::NkRefletsEcran::TailleNiveau` | `renderer::NkScreenReflections::LevelSize` | méthode |
| `renderer::NkRender3D::CompositeDessinEncre` | `renderer::NkRender3D::CompositeInkDraw` | méthode |
| `renderer::NkRender3D::CoupeSsr` | `renderer::NkRender3D::SsrCut` | méthode |
| `renderer::NkRender3D::DemandeLiaisonsSsr` | `renderer::NkRender3D::RequestSsrBindings` | méthode |
| `renderer::NkRender3D::EnsureDessinEncrePipeline` | `renderer::NkRender3D::EnsureInkDrawPipeline` | méthode |
| `renderer::NkRender3D::EnsureDessinMasquePipeline` | `renderer::NkRender3D::EnsureMaskDrawPipeline` | méthode |
| `renderer::NkRender3D::GetObjetsRefuses` | `renderer::NkRender3D::GetRefusedObjects` | méthode |
| `renderer::NkRender3D::IsDessinActif` | `renderer::NkRender3D::IsDrawingActive` | méthode |
| `renderer::NkRender3D::LiaisonsSsrPresentes` | `renderer::NkRender3D::SsrBindingsPresent` | méthode |
| `renderer::NkRender3D::NoterEncre` | `renderer::NkRender3D::RecordInk` | méthode |
| `renderer::NkRender3D::ObjetsDisponibles` | `renderer::NkRender3D::AvailableObjects` | méthode |
| `renderer::NkRender3D::ReconstruirePourSsr` | `renderer::NkRender3D::RebuildForSsr` | méthode |
| `renderer::NkRender3D::RenderDessinMasque` | `renderer::NkRender3D::RenderDrawingMask` | méthode |
| `renderer::NkRender3D::SetPoidsRefletF0` | `renderer::NkRender3D::SetReflectionWeightF0` | méthode |
| `renderer::NkRender3D::SetTableBrdfTraceur` | `renderer::NkRender3D::SetTracerBrdfTable` | méthode |
| `renderer::NkRender3D::SetTailleRendu` | `renderer::NkRender3D::SetRenderSize` | méthode |
| `renderer::NkRender3D::SigneYEcran` | `renderer::NkRender3D::ScreenYSign` | méthode |
| `renderer::NkRenderer::RefletsEcranActifs` | `renderer::NkRenderer::ScreenReflectionsActive` | méthode |
| `renderer::NkRendererImpl::RefletsEcranActifs` | `renderer::NkRendererImpl::ScreenReflectionsActive` | méthode |
| `renderer::NkRendererImpl::RemplirBlocSsr` | `renderer::NkRendererImpl::FillSsrBlock` | méthode |
| `renderer::NkRendererImpl::RenduH` | `renderer::NkRendererImpl::RenderH` | méthode |
| `renderer::NkRendererImpl::RenduW` | `renderer::NkRendererImpl::RenderW` | méthode |
| `renderer::NkRenderGraph::ChronoDebutHors` | `renderer::NkRenderGraph::ChronoBeginOutside` | méthode |
| `renderer::NkRenderGraph::ChronoFinHors` | `renderer::NkRenderGraph::ChronoEndOutside` | méthode |
| `renderer::NkRrLumiereVive::AJour` | `renderer::NkRrLiveLight::UpToDate` | méthode |
| `renderer::NkRrLumiereVive::AjouterLuminairesDirects` | `renderer::NkRrLiveLight::AddDirectLuminaires` | méthode |
| `renderer::NkRrLumiereVive::Attendre` | `renderer::NkRrLiveLight::Wait` | méthode |
| `renderer::NkRrLumiereVive::AttendreDepuisLaGrille` | `renderer::NkRrLiveLight::WaitFromGrid` | méthode |
| `renderer::NkRrLumiereVive::Cuire` | `renderer::NkRrLiveLight::Bake` | méthode |
| `renderer::NkRrLumiereVive::FilsDeCuisson` | `renderer::NkRrLiveLight::BakeThreads` | méthode |
| `renderer::NkRrLumiereVive::GetBilan` | `renderer::NkRrLiveLight::GetSummary` | méthode |
| `renderer::NkRrLumiereVive::MemeFond` | `renderer::NkRrLiveLight::SameBackground` | méthode |
| `renderer::NkRrLumiereVive::Memes` | `renderer::NkRrLiveLight::SameOnes` | méthode |
| `renderer::NkRrLumiereVive::PoserLuminaire` | `renderer::NkRrLiveLight::PlaceLuminaire` | méthode |
| `renderer::NkScAttribution::Fermer` | `renderer::NkScAttribution::Close` | méthode |
| `renderer::NkScAttribution::Ouvrir` | `renderer::NkScAttribution::Open` | méthode |
| `renderer::NkScAttribution::Repli` | `renderer::NkScAttribution::Fallback` | méthode |
| `renderer::NkShaderLibrary::SetVariante` | `renderer::NkShaderLibrary::SetVariant` | méthode |
| `renderer::NkTableCube::Lire` | `renderer::NkTableCube::Read` | méthode |
| `renderer::NkTerrainParams::DepuisMinMax` | `renderer::NkTerrainParams::FromMinMax` | méthode |
| `renderer::NkTerrainPoids::Somme` | `renderer::NkTerrainWeights::Sum` | méthode |
| `renderer::NkTerrainSable::Taille` | `renderer::NkTerrainSand::Size` | méthode |
| `renderer::NkTerrainSable::Valide` | `renderer::NkTerrainSand::Valid` | méthode |
| `renderer::NkTextureAssetIO::CompteRepliDit` | `renderer::NkTextureAssetIO::ReportedFallbackCount` | méthode |
| `renderer::NkTextureCache::Actif` | `renderer::NkTextureCache::Active` | méthode |
| `renderer::NkTextureCache::AjouterMsDecodage` | `renderer::NkTextureCache::AddDecodeMs` | méthode |
| `renderer::NkTextureCache::AjouterMsLecture` | `renderer::NkTextureCache::AddReadMs` | méthode |
| `renderer::NkTextureCache::AjouterMsTeleversement` | `renderer::NkTextureCache::AddUploadMs` | méthode |
| `renderer::NkTextureCache::Chemin` | `renderer::NkTextureCache::Path` | méthode |
| `renderer::NkTextureCache::CompterRefus` | `renderer::NkTextureCache::CountRefusal` | méthode |
| `renderer::NkTextureCache::CompterTouche` | `renderer::NkTextureCache::CountHit` | méthode |
| `renderer::NkTextureCache::DerniereDecision` | `renderer::NkTextureCache::LastDecision` | méthode |
| `renderer::NkTextureCache::Ecrire` | `renderer::NkTextureCache::Write` | méthode |
| `renderer::NkTextureCache::Empreinte` | `renderer::NkTextureCache::Fingerprint` | méthode |
| `renderer::NkTextureCache::MsLecture` | `renderer::NkTextureCache::MsRead` | méthode |
| `renderer::NkTextureCache::NoterDecision` | `renderer::NkTextureCache::RecordDecision` | méthode |
| `renderer::NkTextureCache::OctetsLus` | `renderer::NkTextureCache::BytesRead` | méthode |
| `renderer::NkTextureCache::Racine` | `renderer::NkTextureCache::Root` | méthode |
| `renderer::NkTextureCache::Refus` | `renderer::NkTextureCache::Refusal` | méthode |
| `renderer::NkTextureCache::Touches` | `renderer::NkTextureCache::Hits` | méthode |
| `renderer::NkTextureCache::Vider` | `renderer::NkTextureCache::Clear` | méthode |
| `renderer::NkTextureLibrary::CuireDansLeCache` | `renderer::NkTextureLibrary::BakeIntoCache` | méthode |
| `renderer::NkTextureLibrary::FormatGpuDepuisCode` | `renderer::NkTextureLibrary::GpuFormatFromCode` | méthode |
| `renderer::NkTextureLibrary::OctetsChaine` | `renderer::NkTextureLibrary::StringBytes` | méthode |
| `renderer::NkTextureLibrary::ReglagesDepuisOptions` | `renderer::NkTextureLibrary::SettingsFromOptions` | méthode |
| `renderer::NkVirtualShadowMaps::AllocSlotsUne` | `renderer::NkVirtualShadowMaps::AllocSlotsOne` | méthode |
| `renderer::NkVoxelAOSystem::Attendre` | `renderer::NkVoxelAOSystem::Wait` | méthode |
| `renderer::NkVoxelAOSystem::ConstruireAtlas` | `renderer::NkVoxelAOSystem::BuildAtlas` | méthode |
| `renderer::NkVoxelAOSystem::GetCouvertureTriangles` | `renderer::NkVoxelAOSystem::GetTriangleCoverage` | méthode |
| `renderer::NkVoxelAOSystem::GetLastRebondsEmpreinte` | `renderer::NkVoxelAOSystem::GetLastBouncesFingerprint` | méthode |
| `renderer::NkVoxelAOSystem::Groupe` | `renderer::NkVoxelAOSystem::Group` | méthode |
| `renderer::NkVoxelAOSystem::LargeurTexture` | `renderer::NkVoxelAOSystem::TextureWidth` | méthode |
| `renderer::NkVoxelAOSystem::MemeLumiere` | `renderer::NkVoxelAOSystem::SameLight` | méthode |
| `renderer::NkVoxelAOSystem::MemesLumieres` | `renderer::NkVoxelAOSystem::SameLights` | méthode |
| `renderer::NkVoxelAOSystem::OctetsTranche` | `renderer::NkVoxelAOSystem::SliceBytes` | méthode |
| `renderer::NkVoxelAOSystem::OpaciteAuPoint` | `renderer::NkVoxelAOSystem::OpacityAtPoint` | méthode |
| `renderer::NkVoxelAOSystem::OpaciteCPU` | `renderer::NkVoxelAOSystem::CPUOpacity` | méthode |
| `renderer::NkVoxelAOSystem::PoserAttente` | `renderer::NkVoxelAOSystem::SetPending` | méthode |
| `renderer::NkVoxelAOSystem::SetCouverture` | `renderer::NkVoxelAOSystem::SetCoverage` | méthode |
| `renderer::NkVoxelAOSystem::SetFiltre` | `renderer::NkVoxelAOSystem::SetFilter` | méthode |
| `renderer::NkVoxelAOSystem::SetGroupe` | `renderer::NkVoxelAOSystem::SetGroup` | méthode |
| `renderer::NkVoxelAOSystem::SetNiveaux` | `renderer::NkVoxelAOSystem::SetLevels` | méthode |
| `renderer::NkVoxelAOSystem::VersLumiere` | `renderer::NkVoxelAOSystem::TowardLight` | méthode |
| `renderer::NkVoxelRayons::Libre` | `renderer::NkVoxelRadii::Free` | méthode |
| `renderer::NkVoxelRayons::SolDehors` | `renderer::NkVoxelRadii::GroundOutside` | méthode |
| `renderer::NkVoxelRayons::Tirer` | `renderer::NkVoxelRadii::Draw` | méthode |
| `renderer::NkVxCiel::Lire` | `renderer::NkVxSky::Read` | méthode |
| `renderer::matgraph::detail::MatProtoDyn::noms` | `renderer::matgraph::detail::MatProtoDyn::names` | champ |
| `renderer::matgraph::detail::NkMatEtageSortie::cle` | `renderer::matgraph::detail::NkMatOutputStage::key` | champ |
| `renderer::matgraph::detail::NkMatEvalCPU::erreur` | `renderer::matgraph::detail::NkMatEvalCPU::error` | champ |
| `renderer::matgraph::detail::NkMatNoeudIndisponible::cle` | `renderer::matgraph::detail::NkMatUnavailableNode::key` | champ |
| `renderer::matgraph::NkMatCanal::cle` | `renderer::matgraph::NkMatChannel::key` | champ |
| `renderer::matgraph::NkMatCompileOptions::sortieParPixel` | `renderer::matgraph::NkMatCompileOptions::outputPerPixel` | champ |
| `renderer::matgraph::NkMatCompileResult::jeton` | `renderer::matgraph::NkMatCompileResult::token` | champ |
| `renderer::matgraph::NkMatCompileResult::paramsTaille` | `renderer::matgraph::NkMatCompileResult::sizeParams` | champ |
| `renderer::matgraph::NkMatOperation::cle` | `renderer::matgraph::NkMatOperation::key` | champ |
| `renderer::matgraph::NkMatParamExpose::borneMax` | `renderer::matgraph::NkMatParamExpose::maxBound` | champ |
| `renderer::matgraph::NkMatParamExpose::borneMin` | `renderer::matgraph::NkMatParamExpose::minBound` | champ |
| `renderer::matgraph::NkMatParamExpose::decalage` | `renderer::matgraph::NkMatParamExpose::offset` | champ |
| `renderer::matgraph::NkMatParamExpose::defaut` | `renderer::matgraph::NkMatParamExpose::fallback` | champ |
| `renderer::matgraph::NkMatParamExpose::nom` | `renderer::matgraph::NkMatParamExpose::name` | champ |
| `renderer::matgraph::NkMatParamExpose::prise` | `renderer::matgraph::NkMatParamExpose::socket` | champ |
| `renderer::matgraph::NkMatParamExpose::remplissageAvant` | `renderer::matgraph::NkMatParamExpose::fillBefore` | champ |
| `renderer::matgraph::NkMatParamExpose::taille` | `renderer::matgraph::NkMatParamExpose::size` | champ |
| `renderer::matgraph::NkMatSocketDecl::constanteSeulement` | `renderer::matgraph::NkMatSocketDecl::constantOnly` | champ |
| `renderer::matgraph::NkMatSortieMateriau::composantes` | `renderer::matgraph::NkMatMaterialOutput::components` | champ |
| `renderer::matgraph::NkMatSortieMateriau::nom` | `renderer::matgraph::NkMatMaterialOutput::name` | champ |
| `renderer::matgraph::NkMatSortieMateriau::valeur` | `renderer::matgraph::NkMatMaterialOutput::value` | champ |
| `renderer::matgraph::NkMatSortieMateriau::valeurConnue` | `renderer::matgraph::NkMatMaterialOutput::knownValue` | champ |
| `renderer::NkAdCritere::plancher` | `renderer::NkAdCriterion::floorValue` | champ |
| `renderer::NkAdCritere::seuil` | `renderer::NkAdCriterion::threshold` | champ |
| `renderer::NkAmbiance::cle` | `renderer::NkAmbiance::key` | champ |
| `renderer::NkAmbiance::nom` | `renderer::NkAmbiance::name` | champ |
| `renderer::NkAmbiance::sppMinTraceur` | `renderer::NkAmbiance::tracerMinSpp` | champ |
| `renderer::NkArgileReglages::cle` | `renderer::NkClaySettings::key` | champ |
| `renderer::NkArgileReglages::gris` | `renderer::NkClaySettings::grey` | champ |
| `renderer::NkClMaillage::exclu` | `renderer::NkClMesh::excluded` | champ |
| `renderer::NkClRect::tranche` | `renderer::NkClRect::slice` | champ |
| `renderer::NkClReglages::diagRayon` | `renderer::NkClSettings::radiusDiagnostic` | champ |
| `renderer::NkClReglages::rayons` | `renderer::NkClSettings::rays` | champ |
| `renderer::NkClReglages::seuil` | `renderer::NkClSettings::threshold` | champ |
| `renderer::NkClStats::msFin` | `renderer::NkClStats::msEnd` | champ |
| `renderer::NkClStats::rayonsDirect` | `renderer::NkClStats::directRays` | champ |
| `renderer::NkClStats::rayonsIndirect` | `renderer::NkClStats::indirectRays` | champ |
| `renderer::NkCreatureCriteres::ecartSymetrie` | `renderer::NkCreatureCriteria::symmetryDeviation` | champ |
| `renderer::NkCreatureCriteres::perteVolume` | `renderer::NkCreatureCriteria::volumeLoss` | champ |
| `renderer::NkCreatureMesure::areteSansMiroirOs` | `renderer::NkCreatureMetrics::edgeWithoutBoneMirror` | champ |
| `renderer::NkCreatureMesure::aretesBord` | `renderer::NkCreatureMetrics::boundaryEdges` | champ |
| `renderer::NkCreatureMesure::aretesSansMiroir` | `renderer::NkCreatureMetrics::edgesWithoutMirror` | champ |
| `renderer::NkCreatureMesure::articulationPerte` | `renderer::NkCreatureMetrics::jointLoss` | champ |
| `renderer::NkCreatureMesure::articulationPire` | `renderer::NkCreatureMetrics::worstJoint` | champ |
| `renderer::NkCreatureMesure::composantes` | `renderer::NkCreatureMetrics::components` | champ |
| `renderer::NkCreatureMesure::ecartSymetrie` | `renderer::NkCreatureMetrics::symmetryDeviation` | champ |
| `renderer::NkCreatureMesure::perteVolumeLocaleLineaire` | `renderer::NkCreatureMetrics::linearLocalVolumeLoss` | champ |
| `renderer::NkCreatureMesure::perteVolumeLocalePire` | `renderer::NkCreatureMetrics::worstLocalVolumeLoss` | champ |
| `renderer::NkCreatureMesure::perteVolumeTotalePire` | `renderer::NkCreatureMetrics::worstTotalVolumeLoss` | champ |
| `renderer::NkCreatureMesure::pliuresPire` | `renderer::NkCreatureMetrics::worstFolds` | champ |
| `renderer::NkCreatureMesure::sommeAttendue` | `renderer::NkCreatureMetrics::expectedSum` | champ |
| `renderer::NkCreatureMesure::sommeEcarts` | `renderer::NkCreatureMetrics::deviationSum` | champ |
| `renderer::NkCreatureVolume::avant` | `renderer::NkCreatureVolume::before` | champ |
| `renderer::NkCreatureVolume::decalageAvant` | `renderer::NkCreatureVolume::offsetBefore` | champ |
| `renderer::NkCreatureVolume::demiAxeAvant` | `renderer::NkCreatureVolume::forwardHalfAxis` | champ |
| `renderer::NkCreatureVolume::demiAxeLong` | `renderer::NkCreatureVolume::longHalfAxis` | champ |
| `renderer::NkCreatureVolume::demiAxeTravers` | `renderer::NkCreatureVolume::crossHalfAxis` | champ |
| `renderer::NkCreatureVolume::nom` | `renderer::NkCreatureVolume::name` | champ |
| `renderer::NkCreatureVolumesRapport::deplacementMax` | `renderer::NkCreatureVolumesReport::maxDisplacement` | champ |
| `renderer::NkDenoiseBilan::fait` | `renderer::NkDenoiseSummary::done` | champ |
| `renderer::NkDenoiseBilan::msFiltre` | `renderer::NkDenoiseSummary::msFilter` | champ |
| `renderer::NkDenoiseBilan::peripherique` | `renderer::NkDenoiseSummary::device` | champ |
| `renderer::NkDenoiseBilan::raison` | `renderer::NkDenoiseSummary::reason` | champ |
| `renderer::NkDenoiseImage::couleur` | `renderer::NkDenoiseImage::color` | champ |
| `renderer::NkDenoiseImage::echelle` | `renderer::NkDenoiseImage::scale` | champ |
| `renderer::NkDenoiseImage::hauteur` | `renderer::NkDenoiseImage::height` | champ |
| `renderer::NkDenoiseImage::largeur` | `renderer::NkDenoiseImage::width` | champ |
| `renderer::NkDenoiseImage::normale` | `renderer::NkDenoiseImage::normal` | champ |
| `renderer::NkDenoiseImage::sortie` | `renderer::NkDenoiseImage::output` | champ |
| `renderer::NkEditMesh::Face::trait` | `renderer::NkEditMesh::Face::stroke` | champ |
| `renderer::NkEditMesh::FaceAttrib::trait` | `renderer::NkEditMesh::FaceAttrib::stroke` | champ |
| `renderer::NkEmBfpPhases::appels` | `renderer::NkEmBfpPhases::calls` | champ |
| `renderer::NkEmIpPhases::appels` | `renderer::NkEmIpPhases::calls` | champ |
| `renderer::NkEmIpPhases::compactFait` | `renderer::NkEmIpPhases::compactDone` | champ |
| `renderer::NkEmIpPhases::compactRien` | `renderer::NkEmIpPhases::compactNothing` | champ |
| `renderer::NkEnvironmentSystem::mDiffere` | `renderer::NkEnvironmentSystem::mDeferred` | champ |
| `renderer::NkEnvironmentSystem::mEchelleStockage` | `renderer::NkEnvironmentSystem::mStorageScale` | champ |
| `renderer::NkEnvironmentSystem::mEcritureDifferee` | `renderer::NkEnvironmentSystem::mDeferredWrite` | champ |
| `renderer::NkEnvironmentSystem::mLutGardeeTraceur` | `renderer::NkEnvironmentSystem::mTracerKeptLut` | champ |
| `renderer::NkEnvironmentSystem::mLutTaille` | `renderer::NkEnvironmentSystem::mLutSize` | champ |
| `renderer::NkEnvironmentSystem::mTableBrdfTraceur` | `renderer::NkEnvironmentSystem::mTracerBrdfTable` | champ |
| `renderer::NkEtalonnage::cadre` | `renderer::NkColorGrading::frame` | champ |
| `renderer::NkEtalonnage::courbe` | `renderer::NkColorGrading::curve` | champ |
| `renderer::NkEtalonnage::courbeCanal` | `renderer::NkColorGrading::channelCurve` | champ |
| `renderer::NkEtalonnage::courbeS` | `renderer::NkColorGrading::sCurve` | champ |
| `renderer::NkEtalonnage::ombresSeuil` | `renderer::NkColorGrading::shadowsThreshold` | champ |
| `renderer::NkEtalonnage::releve` | `renderer::NkColorGrading::report` | champ |
| `renderer::NkEtalonnagePixel::cadre` | `renderer::NkColorGradingPixel::frame` | champ |
| `renderer::NkFamilleParams::famille` | `renderer::NkFamilyParams::family` | champ |
| `renderer::NkFamilleParams::hauteur` | `renderer::NkFamilyParams::height` | champ |
| `renderer::NkFamilleParams::largeur` | `renderer::NkFamilyParams::width` | champ |
| `renderer::NkFamilleParams::nombre` | `renderer::NkFamilyParams::number` | champ |
| `renderer::NkFamilleParams::profondeur` | `renderer::NkFamilyParams::depth` | champ |
| `renderer::NkFamillePiece::liaison` | `renderer::NkFamilyPart::binding` | champ |
| `renderer::NkFamillePiece::nom` | `renderer::NkFamilyPart::name` | champ |
| `renderer::NkFilmRendu::actif` | `renderer::NkRenderFilm::active` | champ |
| `renderer::NkFinition::bloomRayon` | `renderer::NkFinish::bloomRadius` | champ |
| `renderer::NkFinition::bloomSeuil` | `renderer::NkFinish::bloomThreshold` | champ |
| `renderer::NkFluidGridParams::temoinsMesure` | `renderer::NkFluidGridParams::measureControls` | champ |
| `renderer::NkFluidGridStats::temoinsEteints` | `renderer::NkFluidGridStats::controlsOff` | champ |
| `renderer::NkGLTFAnimChannel::interpFichier` | `renderer::NkGLTFAnimChannel::fileInterp` | champ |
| `renderer::NkHosekCiel::echelle` | `renderer::NkHosekSky::scale` | champ |
| `renderer::NkHosekCiel::fondu` | `renderer::NkHosekSky::fade` | champ |
| `renderer::NkHosekCiel::versSoleil` | `renderer::NkHosekSky::towardSun` | champ |
| `renderer::NkIsolesParams::ecartsTypes` | `renderer::NkIsolesParams::standardDeviations` | champ |
| `renderer::NkIsolesParams::voisins` | `renderer::NkIsolesParams::neighbors` | champ |
| `renderer::NkIsolesRapport::ecartType` | `renderer::NkIsolatedReport::standardDeviation` | champ |
| `renderer::NkIsolesRapport::moyenne` | `renderer::NkIsolatedReport::mean` | champ |
| `renderer::NkIsolesRapport::seuil` | `renderer::NkIsolatedReport::threshold` | champ |
| `renderer::NkLissageAretesParams::rayonSpatial` | `renderer::NkEdgeSmoothingParams::spatialRadius` | champ |
| `renderer::NkLissageRapport::deplacementMoyen` | `renderer::NkSmoothingReport::meanDisplacement` | champ |
| `renderer::NkMaskAllParams::poids` | `renderer::NkMaskAllParams::weights` | champ |
| `renderer::NkMaterialInstance::mEauDeuxPasses` | `renderer::NkMaterialInstance::mWaterTwoPasses` | champ |
| `renderer::NkMaterialInstance::mOutlineDemande` | `renderer::NkMaterialInstance::mOutlineRequested` | champ |
| `renderer::NkMaterialSystem::mFeuillageCouverture` | `renderer::NkMaterialSystem::mFoliageCoverage` | champ |
| `renderer::NkMatiereParams::couleurPropre` | `renderer::NkProcMaterialParams::ownColor` | champ |
| `renderer::NkMatiereParams::nom` | `renderer::NkProcMaterialParams::name` | champ |
| `renderer::NkMatiereParams::tuileM` | `renderer::NkProcMaterialParams::tileM` | champ |
| `renderer::NkMLSRapport::deplacementMoyen` | `renderer::NkMLSReport::meanDisplacement` | champ |
| `renderer::NkMLSRapport::rayon` | `renderer::NkMLSReport::radius` | champ |
| `renderer::NkMLSRapport::tropPeuDeVoisins` | `renderer::NkMLSReport::tooFewNeighbors` | champ |
| `renderer::NkPhotoJeu::couleur` | `renderer::NkPhotoSet::color` | champ |
| `renderer::NkPhotoJeu::echelle` | `renderer::NkPhotoSet::scale` | champ |
| `renderer::NkPhotoJeu::normale` | `renderer::NkPhotoSet::normal` | champ |
| `renderer::NkPostConfig::bloomRayonTraceur` | `renderer::NkPostConfig::tracerBloomRadius` | champ |
| `renderer::NkPostConfig::contactRayon` | `renderer::NkPostConfig::contactRadius` | champ |
| `renderer::NkPostConfig::courbe` | `renderer::NkPostConfig::curve` | champ |
| `renderer::NkPostConfig::styleRendu` | `renderer::NkPostConfig::renderLook` | champ |
| `renderer::NkPostConfig::taaVariantes` | `renderer::NkPostConfig::taaVariants` | champ |
| `renderer::NkPostProcessStack::mLUTRacine` | `renderer::NkPostProcessStack::mRootLUT` | champ |
| `renderer::NkPostProcessStack::mPipeFilmCopie` | `renderer::NkPostProcessStack::mPipeFilmCopy` | champ |
| `renderer::NkProjectionMLSParams::ordre` | `renderer::NkProjectionMLSParams::order` | champ |
| `renderer::NkProjectionMLSParams::rayonRelatif` | `renderer::NkProjectionMLSParams::relativeRadius` | champ |
| `renderer::NkR32AdresseSommet::anneau` | `renderer::NkR32VertexAddress::ring` | champ |
| `renderer::NkR32AdresseSommet::chaine` | `renderer::NkR32VertexAddress::chain` | champ |
| `renderer::NkR32AdresseSommet::estBoucle` | `renderer::NkR32VertexAddress::isLoop` | champ |
| `renderer::NkR32Clef::hauteur` | `renderer::NkR32Clef::height` | champ |
| `renderer::NkR32Clef::largeur` | `renderer::NkR32Clef::width` | champ |
| `renderer::NkR32Confirmation::ancien` | `renderer::NkR32Confirmation::old` | champ |
| `renderer::NkR32Confirmation::estAccepte` | `renderer::NkR32Confirmation::isAccepted` | champ |
| `renderer::NkR32Confirmation::nouveau` | `renderer::NkR32Confirmation::fresh` | champ |
| `renderer::NkR32Document::largeurPli` | `renderer::NkR32Document::creaseWidth` | champ |
| `renderer::NkR32Document::nom` | `renderer::NkR32Document::name` | champ |
| `renderer::NkR32Etat::groupes` | `renderer::NkR32State::groups` | champ |
| `renderer::NkR32Etat::journal` | `renderer::NkR32State::logOnce` | champ |
| `renderer::NkR32Groupe::nom` | `renderer::NkR32Group::name` | champ |
| `renderer::NkR32Lignee::refApres` | `renderer::NkR32Lineage::refAfter` | champ |
| `renderer::NkR32Lignee::refAvant` | `renderer::NkR32Lineage::refBefore` | champ |
| `renderer::NkR32Lignee::versionApres` | `renderer::NkR32Lineage::versionAfter` | champ |
| `renderer::NkR32Lignee::versionAvant` | `renderer::NkR32Lineage::versionBefore` | champ |
| `renderer::NkR32Operation::cible` | `renderer::NkR32Operation::target` | champ |
| `renderer::NkR32Operation::groupe` | `renderer::NkR32Operation::group` | champ |
| `renderer::NkR32Operation::valeur` | `renderer::NkR32Operation::value` | champ |
| `renderer::NkR32Operation::valeur2` | `renderer::NkR32Operation::value2` | champ |
| `renderer::NkR32Os::longueur` | `renderer::NkR32Bone::length` | champ |
| `renderer::NkR32Os::nom` | `renderer::NkR32Bone::name` | champ |
| `renderer::NkR32Os::racine` | `renderer::NkR32Bone::root` | champ |
| `renderer::NkR32Os::rayon0` | `renderer::NkR32Bone::radius0` | champ |
| `renderer::NkR32Os::rayon1` | `renderer::NkR32Bone::radius1` | champ |
| `renderer::NkR32Repere::longueur` | `renderer::NkR32Frame::length` | champ |
| `renderer::NkR32Repere::racine` | `renderer::NkR32Frame::root` | champ |
| `renderer::NkRefletsEcran::BlocPasse::demi` | `renderer::NkScreenReflections::PassBlock::half` | champ |
| `renderer::NkRefletsEcran::BlocPasse::vpAvant` | `renderer::NkScreenReflections::PassBlock::vpBefore` | champ |
| `renderer::NkRefletsEcran::mEchecPasseSignale` | `renderer::NkScreenReflections::mPassFailureReported` | champ |
| `renderer::NkRefletsEcran::mEchecSignale` | `renderer::NkScreenReflections::mFailureReported` | champ |
| `renderer::NkRefletsEcran::mJeuxNiv` | `renderer::NkScreenReflections::mLevelSets` | champ |
| `renderer::NkRefletsEcran::mJeuxPasse` | `renderer::NkScreenReflections::mPassSets` | champ |
| `renderer::NkRefletsEcran::mJeuxPrep` | `renderer::NkScreenReflections::mPrepSets` | champ |
| `renderer::NkRender3D::mDebugTris` | `renderer::NkRender3D::mDebugTriangles` | champ |
| `renderer::NkRender3D::mDessinActif` | `renderer::NkRender3D::mDrawingActive` | champ |
| `renderer::NkRender3D::mDessinEncrePipeline` | `renderer::NkRender3D::mInkDrawPipeline` | champ |
| `renderer::NkRender3D::mDessinEncreRP` | `renderer::NkRender3D::mInkDrawRP` | champ |
| `renderer::NkRender3D::mDessinEncreShader` | `renderer::NkRender3D::mInkDrawShader` | champ |
| `renderer::NkRender3D::mDessinInterieurPx` | `renderer::NkRender3D::mDrawingInnerPx` | champ |
| `renderer::NkRender3D::mDessinMasquePipeline` | `renderer::NkRender3D::mMaskDrawPipeline` | champ |
| `renderer::NkRender3D::mDessinMasqueRP` | `renderer::NkRender3D::mMaskDrawRP` | champ |
| `renderer::NkRender3D::mDessinMasqueShader` | `renderer::NkRender3D::mMaskDrawShader` | champ |
| `renderer::NkRender3D::mDessinRayonPx` | `renderer::NkRender3D::mDrawingRadiusPx` | champ |
| `renderer::NkRender3D::mMotionMasqueEssaye` | `renderer::NkRender3D::mMotionMaskTried` | champ |
| `renderer::NkRender3D::mMotionMasquePipeline` | `renderer::NkRender3D::mMotionMaskPipeline` | champ |
| `renderer::NkRender3D::mMotionMasqueShader` | `renderer::NkRender3D::mMotionMaskShader` | champ |
| `renderer::NkRender3D::mObjetsRefuses` | `renderer::NkRender3D::mRefusedObjects` | champ |
| `renderer::NkRender3D::mOmbreSlots` | `renderer::NkRender3D::mShadowSlots` | champ |
| `renderer::NkRender3D::mPoidsRefletF0` | `renderer::NkRender3D::mReflectionWeightF0` | champ |
| `renderer::NkRender3D::mRenduH` | `renderer::NkRender3D::mRenderH` | champ |
| `renderer::NkRender3D::mRenduW` | `renderer::NkRender3D::mRenderW` | champ |
| `renderer::NkRender3D::mSondesCarte` | `renderer::NkRender3D::mProbesCard` | champ |
| `renderer::NkRender3D::mSondesDerniere` | `renderer::NkRender3D::mProbesLast` | champ |
| `renderer::NkRender3D::mSondesVide` | `renderer::NkRender3D::mProbesEmpty` | champ |
| `renderer::NkRender3D::mSondesVideSamp` | `renderer::NkRender3D::mProbesEmptySamp` | champ |
| `renderer::NkRender3D::mSsrActif` | `renderer::NkRender3D::mSsrActive` | champ |
| `renderer::NkRender3D::mSsrCibles` | `renderer::NkRender3D::mSsrTargets` | champ |
| `renderer::NkRender3D::mSsrGeoActif` | `renderer::NkRender3D::mSsrGeoActive` | champ |
| `renderer::NkRender3D::mSsrGeoObjets` | `renderer::NkRender3D::mSsrGeoObjects` | champ |
| `renderer::NkRender3D::mSsrLiaisonsCreees` | `renderer::NkRender3D::mSsrBindingsCreated` | champ |
| `renderer::NkRender3D::mSsrLiaisonsDemandees` | `renderer::NkRender3D::mSsrBindingsRequested` | champ |
| `renderer::NkRender3D::mSsrLie` | `renderer::NkRender3D::mSsrBound` | champ |
| `renderer::NkRendererImpl::mAgrandirActif` | `renderer::NkRendererImpl::mUpscaleActive` | champ |
| `renderer::NkRendererImpl::mEtatReactifDit` | `renderer::NkRendererImpl::mReactiveStateReported` | champ |
| `renderer::NkRendererImpl::mFilmDansGraphe` | `renderer::NkRendererImpl::mFilmInGraph` | champ |
| `renderer::NkRendererImpl::mMasqueReactifPose` | `renderer::NkRendererImpl::mReactiveMaskSet` | champ |
| `renderer::NkRendererImpl::mMsaaActif` | `renderer::NkRendererImpl::mMsaaActive` | champ |
| `renderer::NkRendererImpl::mRenduH` | `renderer::NkRendererImpl::mRenderH` | champ |
| `renderer::NkRendererImpl::mRenduW` | `renderer::NkRendererImpl::mRenderW` | champ |
| `renderer::NkRendererImpl::mSsrActif` | `renderer::NkRendererImpl::mSsrActive` | champ |
| `renderer::NkRendererImpl::mSsrHistValide` | `renderer::NkRendererImpl::mSsrHistValid` | champ |
| `renderer::NkRendererImpl::mSsrVPAvant` | `renderer::NkRendererImpl::mSsrPreviousVP` | champ |
| `renderer::NkRrBilanChargement::actif` | `renderer::NkRrLoadSummary::active` | champ |
| `renderer::NkRrBilanChargement::bloc` | `renderer::NkRrLoadSummary::block` | champ |
| `renderer::NkRrBilanChargement::fichier` | `renderer::NkRrLoadSummary::file` | champ |
| `renderer::NkRrBilanChargement::lecture` | `renderer::NkRrLoadSummary::reading` | champ |
| `renderer::NkRrBilanCuisson::carte` | `renderer::NkRrBakeSummary::map` | champ |
| `renderer::NkRrBilanCuisson::fichier` | `renderer::NkRrBakeSummary::file` | champ |
| `renderer::NkRrChoixSondes::fondu` | `renderer::NkRrProbeChoice::fade` | champ |
| `renderer::NkRrChoixSondes::fonduAo` | `renderer::NkRrProbeChoice::aoFade` | champ |
| `renderer::NkRrEffetAmbiance::cle` | `renderer::NkRrAmbianceEffect::key` | champ |
| `renderer::NkRrEffetAmbiance::sansCiel` | `renderer::NkRrAmbianceEffect::withoutSky` | champ |
| `renderer::NkRrEffetAmbiance::sansEmission` | `renderer::NkRrAmbianceEffect::withoutEmission` | champ |
| `renderer::NkRrEffetAmbiance::sansSoleil` | `renderer::NkRrAmbianceEffect::withoutSun` | champ |
| `renderer::NkRrEffetAmbiance::sppMinTraceur` | `renderer::NkRrAmbianceEffect::tracerMinSpp` | champ |
| `renderer::NkRrEmpreinte::milieu` | `renderer::NkRrFingerprint::middle` | champ |
| `renderer::NkRrGrille::couverture` | `renderer::NkRrGrid::coverage` | champ |
| `renderer::NkRrGrille::echelle` | `renderer::NkRrGrid::scale` | champ |
| `renderer::NkRrGrille::filtre` | `renderer::NkRrGrid::filter` | champ |
| `renderer::NkRrGrille::niveaux` | `renderer::NkRrGrid::levels` | champ |
| `renderer::NkRrGrille::pasOmbre` | `renderer::NkRrGrid::shadowStep` | champ |
| `renderer::NkRrLumierePrecalculee::actif` | `renderer::NkRrBakedLight::active` | champ |
| `renderer::NkRrLumierePrecalculee::blocs` | `renderer::NkRrBakedLight::blocks` | champ |
| `renderer::NkRrLumierePrecalculee::fichier` | `renderer::NkRrBakedLight::file` | champ |
| `renderer::NkRrLumierePrecalculee::rayons` | `renderer::NkRrBakedLight::rays` | champ |
| `renderer::NkRrLumiereVive::Bilan::cuissonS` | `renderer::NkRrLiveLight::Summary::bakeSeconds` | champ |
| `renderer::NkRrLumiereVive::Bilan::pireEtape` | `renderer::NkRrLiveLight::Summary::worstStep` | champ |
| `renderer::NkRrLumiereVive::Bilan::pireMs` | `renderer::NkRrLiveLight::Summary::worstMs` | champ |
| `renderer::NkRrLumiereVive::Bilan::retours` | `renderer::NkRrLiveLight::Summary::readbacks` | champ |
| `renderer::NkRrLumiereVive::Etat::connu` | `renderer::NkRrLiveLight::State::known` | champ |
| `renderer::NkRrLumiereVive::mAJour` | `renderer::NkRrLiveLight::mUpToDate` | champ |
| `renderer::NkRrLumiereVive::mApplique` | `renderer::NkRrLiveLight::mApplied` | champ |
| `renderer::NkRrLumiereVive::mBilan` | `renderer::NkRrLiveLight::mSummary` | champ |
| `renderer::NkRrLumiereVive::mBilanVx` | `renderer::NkRrLiveLight::mSummaryVx` | champ |
| `renderer::NkRrLumiereVive::mDemande` | `renderer::NkRrLiveLight::mRequest` | champ |
| `renderer::NkRrLumiereVive::mFini` | `renderer::NkRrLiveLight::mFinished` | champ |
| `renderer::NkRrLumiereVive::mGroupe` | `renderer::NkRrLiveLight::mGroup` | champ |
| `renderer::NkRrLumiereVive::mRefusee` | `renderer::NkRrLiveLight::mRefused` | champ |
| `renderer::NkRrLumiereVive::mRendu` | `renderer::NkRrLiveLight::mRender` | champ |
| `renderer::NkRrLumiereVive::mTrancheGrille` | `renderer::NkRrLiveLight::mGridSlice` | champ |
| `renderer::NkRrLumiereVive::mTrancheSondes` | `renderer::NkRrLiveLight::mProbeSlice` | champ |
| `renderer::NkRrMatiere::eauDeuxPasses` | `renderer::NkRrMaterial::waterTwoPasses` | champ |
| `renderer::NkRrMatiere::forceNormale` | `renderer::NkRrMaterial::normalStrength` | champ |
| `renderer::NkRrMatiere::ombre` | `renderer::NkRrMaterial::shadow` | champ |
| `renderer::NkRrMorceau::exclu` | `renderer::NkRrPiece::excluded` | champ |
| `renderer::NkRrMorceau::moyenne` | `renderer::NkRrPiece::mean` | champ |
| `renderer::NkRrMorceau::nom` | `renderer::NkRrPiece::name` | champ |
| `renderer::NkRrMorceau::opacite` | `renderer::NkRrPiece::opacity` | champ |
| `renderer::NkRrNuitTempsReel::fond` | `renderer::NkRrRealtimeNight::background` | champ |
| `renderer::NkRrNuitTempsReel::fondNuit` | `renderer::NkRrRealtimeNight::nightBackground` | champ |
| `renderer::NkRrReglagesImage::Brume::couleur` | `renderer::NkRrImageSettings::Brume::color` | champ |
| `renderer::NkRrReglagesImage::Brume::debut` | `renderer::NkRrImageSettings::Brume::begin` | champ |
| `renderer::NkRrReglagesImage::Brume::fin` | `renderer::NkRrImageSettings::Brume::end` | champ |
| `renderer::NkRrReglagesImage::fond` | `renderer::NkRrImageSettings::background` | champ |
| `renderer::NkRrReglagesImage::Ombres::tuile` | `renderer::NkRrImageSettings::Ombres::tile` | champ |
| `renderer::NkRrReglagesImage::tableBrdfTraceur` | `renderer::NkRrImageSettings::tracerBrdfTable` | champ |
| `renderer::NkRrReglagesPrecalcul::rayons` | `renderer::NkRrPrecomputeSettings::rays` | champ |
| `renderer::NkRrReglagesPrecalcul::refletsRayons` | `renderer::NkRrPrecomputeSettings::reflectionRays` | champ |
| `renderer::NkRrScenePreparee::morceaux` | `renderer::NkRrPreparedScene::pieces` | champ |
| `renderer::NkRrSoleilTempsReel::couleur` | `renderer::NkRrRealtimeSun::color` | champ |
| `renderer::NkRrSondesDemande::reglages` | `renderer::NkRrProbesRequest::settings` | champ |
| `renderer::NkRrSurface::exclu` | `renderer::NkRrSurface::excluded` | champ |
| `renderer::NkRrVue::cible` | `renderer::NkRrView::target` | champ |
| `renderer::NkRrVue::haut` | `renderer::NkRrView::top` | champ |
| `renderer::NkRrVueProgressive::ecrit8` | `renderer::NkRrProgressiveView::written8` | champ |
| `renderer::NkRrVueProgressive::graine` | `renderer::NkRrProgressiveView::seed` | champ |
| `renderer::NkScArchviz::piecesParNom` | `renderer::NkScArchviz::partsByName` | champ |
| `renderer::NkScArchviz::piecesParRegle` | `renderer::NkScArchviz::partsByRule` | champ |
| `renderer::NkScArchviz::soleilCosDemiAngle` | `renderer::NkScArchviz::sunCosHalfAngle` | champ |
| `renderer::NkScArchviz::soleilCouleur` | `renderer::NkScArchviz::sunColor` | champ |
| `renderer::NkScArchviz::sourcesPiecesSombres` | `renderer::NkScArchviz::darkRoomSources` | champ |
| `renderer::NkScArchviz::tri` | `renderer::NkScArchviz::sorting` | champ |
| `renderer::NkScAttribution::parNom` | `renderer::NkScAttribution::byName` | champ |
| `renderer::NkScAttribution::parRegle` | `renderer::NkScAttribution::byRule` | champ |
| `renderer::NkScMateriau::carte` | `renderer::NkScMateriau::map` | champ |
| `renderer::NkScMateriau::carteEchelle` | `renderer::NkScMateriau::scaleMap` | champ |
| `renderer::NkScMateriau::carteNormale` | `renderer::NkScMateriau::normalMap` | champ |
| `renderer::NkScMateriau::carteOrm` | `renderer::NkScMateriau::ormMap` | champ |
| `renderer::NkScMateriau::couleur` | `renderer::NkScMateriau::color` | champ |
| `renderer::NkScMateriau::masque` | `renderer::NkScMateriau::mask` | champ |
| `renderer::NkScMateriau::nom` | `renderer::NkScMateriau::name` | champ |
| `renderer::NkScMateriau::textureEchelle` | `renderer::NkScMateriau::scaleTexture` | champ |
| `renderer::NkScMateriau::tuile` | `renderer::NkScMateriau::tile` | champ |
| `renderer::NkScSource::couleur` | `renderer::NkScSource::color` | champ |
| `renderer::NkScSource::rayon` | `renderer::NkScSource::radius` | champ |
| `renderer::NkSculptTransformParams::aMatrice` | `renderer::NkSculptTransformParams::hasMatrix` | champ |
| `renderer::NkSculptTransformParams::matrice` | `renderer::NkSculptTransformParams::matrix` | champ |
| `renderer::NkSdReglages::depart` | `renderer::NkSdSettings::start` | champ |
| `renderer::NkSdReglages::lotCarte` | `renderer::NkSdSettings::cardBatch` | champ |
| `renderer::NkSdReglages::rayons` | `renderer::NkSdSettings::rays` | champ |
| `renderer::NkSdReglages::rayonsLot` | `renderer::NkSdSettings::batchRays` | champ |
| `renderer::NkSdReglages::seuilDos` | `renderer::NkSdSettings::backThreshold` | champ |
| `renderer::NkSdReglages::traceur` | `renderer::NkSdSettings::tracer` | champ |
| `renderer::NkSdStats::rayons` | `renderer::NkSdStats::rays` | champ |
| `renderer::NkShaderLibrary::mVariantes` | `renderer::NkShaderLibrary::mVariants` | champ |
| `renderer::NkSkyParams::echelleStockage` | `renderer::NkSkyParams::storageScale` | champ |
| `renderer::NkSrReglages::flouSeaux` | `renderer::NkSrSettings::blurBuckets` | champ |
| `renderer::NkSrReglages::nombre` | `renderer::NkSrSettings::number` | champ |
| `renderer::NkSrReglages::rayons` | `renderer::NkSrSettings::rays` | champ |
| `renderer::NkSrStats::cote` | `renderer::NkSrStats::side` | champ |
| `renderer::NkSrStats::lampesVues` | `renderer::NkSrStats::seenLamps` | champ |
| `renderer::NkSrStats::rayons` | `renderer::NkSrStats::rays` | champ |
| `renderer::NkStyledMaterialDesc::couleur` | `renderer::NkStyledMaterialDesc::color` | champ |
| `renderer::NkTableCube::taille` | `renderer::NkTableCube::size` | champ |
| `renderer::NkTcCamera::cible` | `renderer::NkTcCamera::target` | champ |
| `renderer::NkTcPaquet::carteH` | `renderer::NkTcPacket::mapH` | champ |
| `renderer::NkTcPaquet::carteOff` | `renderer::NkTcPacket::mapOff` | champ |
| `renderer::NkTcPaquet::carteW` | `renderer::NkTcPacket::mapW` | champ |
| `renderer::NkTcPaquet::puissanceTotale` | `renderer::NkTcPacket::totalPower` | champ |
| `renderer::NkTcReglages::adaptPlancher` | `renderer::NkTcSettings::adaptFloor` | champ |
| `renderer::NkTcReglages::adaptPlancherRel` | `renderer::NkTcSettings::adaptRelativeFloor` | champ |
| `renderer::NkTcReglages::adaptSeuil` | `renderer::NkTcSettings::adaptThreshold` | champ |
| `renderer::NkTcReglages::cleExpo` | `renderer::NkTcSettings::expoKey` | champ |
| `renderer::NkTcReglages::fin` | `renderer::NkTcSettings::end` | champ |
| `renderer::NkTcReglages::graineImage` | `renderer::NkTcSettings::imageSeed` | champ |
| `renderer::NkTcReglages::gris` | `renderer::NkTcSettings::grey` | champ |
| `renderer::NkTcReglages::sansCartes` | `renderer::NkTcSettings::withoutMaps` | champ |
| `renderer::NkTcReglages::sansCiel` | `renderer::NkTcSettings::withoutSky` | champ |
| `renderer::NkTcReglages::sansSoleil` | `renderer::NkTcSettings::withoutSun` | champ |
| `renderer::NkTcReglages::sansSources` | `renderer::NkTcSettings::withoutSources` | champ |
| `renderer::NkTcReglages::sansVernis` | `renderer::NkTcSettings::withoutClearcoat` | champ |
| `renderer::NkTcReglages::secondesMax` | `renderer::NkTcSettings::maxSeconds` | champ |
| `renderer::NkTcReglages::volBoiteDonnee` | `renderer::NkTcSettings::givenBoxVol` | champ |
| `renderer::NkTcStats::msRendu` | `renderer::NkTcStats::msRender` | champ |
| `renderer::NkTcStats::rayons` | `renderer::NkTcStats::rays` | champ |
| `renderer::NkTcStats::sppMoyen` | `renderer::NkTcStats::meanSpp` | champ |
| `renderer::NkTerrainParams::canal` | `renderer::NkTerrainParams::channel` | champ |
| `renderer::NkTerrainParams::hauteurMin` | `renderer::NkTerrainParams::minHeight` | champ |
| `renderer::NkTerrainParams::hauteurParNiveau` | `renderer::NkTerrainParams::heightPerLevel` | champ |
| `renderer::NkTerrainSableParams::facteurRelaxation` | `renderer::NkTerrainSandParams::relaxationFactor` | champ |
| `renderer::NkTerrainSableParams::largeurBourrelet` | `renderer::NkTerrainSandParams::rimWidth` | champ |
| `renderer::NkToonParams::encre` | `renderer::NkToonParams::ink` | champ |
| `renderer::NkUVAutoBilan::sommetsApres` | `renderer::NkUVAutoSummary::verticesAfter` | champ |
| `renderer::NkUVAutoBilan::sommetsAvant` | `renderer::NkUVAutoSummary::verticesBefore` | champ |
| `renderer::NkUVResult::refus` | `renderer::NkUVResult::refusal` | champ |
| `renderer::NkUVResult::refusEuler` | `renderer::NkUVResult::eulerRefusal` | champ |
| `renderer::NkUVResult::refusIsland` | `renderer::NkUVResult::islandRefusal` | champ |
| `renderer::NkVFXSystem::mBlendFallbackDit` | `renderer::NkVFXSystem::mBlendFallbackReported` | champ |
| `renderer::NkVirtualShadowMaps::mPlein` | `renderer::NkVirtualShadowMaps::mFull` | champ |
| `renderer::NkVirtualShadowMaps::mPleinTait` | `renderer::NkVirtualShadowMaps::mFullSilent` | champ |
| `renderer::NkVoxelAOConfig::niveaux` | `renderer::NkVoxelAOConfig::levels` | champ |
| `renderer::NkVoxelAOSystem::mAttente` | `renderer::NkVoxelAOSystem::mWaiting` | champ |
| `renderer::NkVoxelAOSystem::mAttenteCtx` | `renderer::NkVoxelAOSystem::mWaitingCtx` | champ |
| `renderer::NkVoxelAOSystem::mCielRayons` | `renderer::NkVoxelAOSystem::mSkyRays` | champ |
| `renderer::NkVoxelAOSystem::mCouverture` | `renderer::NkVoxelAOSystem::mCoverage` | champ |
| `renderer::NkVoxelAOSystem::mEchelleVoulue` | `renderer::NkVoxelAOSystem::mWantedScale` | champ |
| `renderer::NkVoxelAOSystem::mFiltre` | `renderer::NkVoxelAOSystem::mFilter` | champ |
| `renderer::NkVoxelAOSystem::mGroupe` | `renderer::NkVoxelAOSystem::mGroup` | champ |
| `renderer::NkVoxelAOSystem::mNiveauxVoulus` | `renderer::NkVoxelAOSystem::mWantedLevels` | champ |
| `renderer::NkVoxelAOSystem::mPlanVide` | `renderer::NkVoxelAOSystem::mPlanEmpty` | champ |
| `renderer::NkVoxelAOSystem::mRebondsEmpreinte` | `renderer::NkVoxelAOSystem::mBouncesFingerprint` | champ |
| `renderer::NkVoxelAOSystem::mTris` | `renderer::NkVoxelAOSystem::mTriangles` | champ |
| `renderer::NkVoxelAOSystem::NkVoxelTri::ancienneCouv` | `renderer::NkVoxelAOSystem::NkVoxelTri::oldCoverage` | champ |
| `renderer::NkVoxelAOSystem::NkVoxelTri::deuxSens` | `renderer::NkVoxelAOSystem::NkVoxelTri::bothWays` | champ |
| `renderer::NkVoxelOccluder::bordDoux` | `renderer::NkVoxelOccluder::softEdge` | champ |
| `renderer::NkVoxelOccluder::forme` | `renderer::NkVoxelOccluder::shape` | champ |
| `renderer::NkVoxelRayons::Face::couverture` | `renderer::NkVoxelRadii::Face::coverage` | champ |
| `renderer::NkVoxelRayons::mCouvertureQuarts` | `renderer::NkVoxelRadii::mQuarterCoverage` | champ |
| `renderer::NkVoxelRayons::mOpacite` | `renderer::NkVoxelRadii::mOpacity` | champ |
| `renderer::NkVoxelRayons::Touche::quoi` | `renderer::NkVoxelRadii::Hit::what` | champ |
| `renderer::NkVxBilan::rayonsReflets` | `renderer::NkVxSummary::reflectionRays` | champ |
| `renderer::NkVxBilan::refletsCote` | `renderer::NkVxSummary::reflectionsSide` | champ |
| `renderer::NkVxBilan::solDehors` | `renderer::NkVxSummary::groundOutside` | champ |
| `renderer::NkVxReglages::budgetRayons` | `renderer::NkVxSettings::rayBudget` | champ |
| `renderer::NkVxReglages::couvertureQuarts` | `renderer::NkVxSettings::quarterCoverage` | champ |
| `renderer::NkVxReglages::groupe` | `renderer::NkVxSettings::group` | champ |
| `renderer::NkVxReglages::rayons` | `renderer::NkVxSettings::rays` | champ |
| `renderer::NkVxReglages::rayonsFace` | `renderer::NkVxSettings::faceRays` | champ |
| `renderer::NkVxReglages::refletsFlouSeaux` | `renderer::NkVxSettings::reflectionBlurBuckets` | champ |
| `renderer::NkVxReglages::refletsRayons` | `renderer::NkVxSettings::reflectionRays` | champ |
| `renderer::NkZrZone::demi` | `renderer::NkZrZone::half` | champ |
| `renderer::NkZrZone::fondu` | `renderer::NkZrZone::fade` | champ |
| `renderer::NkZrZone::nom` | `renderer::NkZrZone::name` | champ |
| `renderer::kNkAgrandirNetteteDefaut` | `renderer::kNkUpscaleDefaultSharpness` | variable |
| `renderer::kNkArgileCleReference` | `renderer::kNkClayReferenceKey` | variable |
| `renderer::kNkArgileCleTempsReel` | `renderer::kNkClayRealtimeKey` | variable |
| `renderer::kNkEtalonnageTaille` | `renderer::kNkGradingSize` | variable |
| `renderer::kNkGammaSortieSrgb` | `renderer::kNkOutputGammaSrgb` | variable |
| `renderer::kNkLpHaute` | `renderer::kNkLpTop` | variable |
| `renderer::kNkLpNormale` | `renderer::kNkLpNormal` | variable |
| `renderer::kNkLuminaireRayonOmbreMax` | `renderer::kNkLuminaireMaxShadowRadius` | variable |
| `renderer::kNkRrVueCible` | `renderer::kNkRrViewTarget` | variable |
| `renderer::kNkRrVueLargeurMax` | `renderer::kNkRrViewMaxWidth` | variable |
| `renderer::kScGazonDefaut` | `renderer::kScDefaultGrass` | variable |
| `renderer::kSdTuile` | `renderer::kSdTile` | variable |
| `renderer::kSrNiveaux` | `renderer::kSrLevels` | variable |
| `renderer::matgraph::detail::kCanauxUV` | `renderer::matgraph::detail::kUVChannels` | variable |
| `renderer::matgraph::detail::kCanauxUVCount` | `renderer::matgraph::detail::kUVChannelsCount` | variable |
| `renderer::matgraph::detail::kConvNormale` | `renderer::matgraph::detail::kNormalConv` | variable |
| `renderer::matgraph::detail::kConvNormaleCount` | `renderer::matgraph::detail::kNormalConvCount` | variable |
| `renderer::matgraph::detail::kOpsVecteur` | `renderer::matgraph::detail::kVectorOps` | variable |
| `renderer::matgraph::detail::kOpsVecteurCount` | `renderer::matgraph::detail::kVectorOpsCount` | variable |
| `renderer::matgraph::detail::kOpsVecteurPremierScalaire` | `renderer::matgraph::detail::kVectorOpsFirstScalar` | variable |
| `renderer::matgraph::NK_MAT_GROUPE_PRISES_MAX` | `renderer::matgraph::NK_MAT_GROUP_SOCKETS_MAX` | variable |
| `renderer::matgraph::NK_MAT_GROUPES_MAX` | `renderer::matgraph::NK_MAT_GROUPS_MAX` | variable |
| `renderer::matgraph::NK_MAT_NOM_MAX` | `renderer::matgraph::NK_MAT_NAME_MAX` | variable |
| `renderer::matgraph::NK_MPROP_CANAL_UV` | `renderer::matgraph::NK_MPROP_UV_CHANNEL` | variable |
| `renderer::matgraph::NK_MPROP_SORTIE_ETAGE` | `renderer::matgraph::NK_MPROP_OUTPUT_STAGE` | variable |
| `renderer::matgraph::NK_MPROP_SORTIE_NOM` | `renderer::matgraph::NK_MPROP_OUTPUT_NAME` | variable |
| `renderer::matgraph::NK_SELECT_SEUIL` | `renderer::matgraph::NK_SELECT_THRESHOLD` | variable |
| `renderer::NK_CUBE_ATLAS_LIGNES` | `renderer::NK_CUBE_ATLAS_ROWS` | variable |
| `renderer::NK_R32_CIBLE_MAX` | `renderer::NK_R32_TARGET_MAX` | variable |
| `renderer::NK_R32_NOM_MAX` | `renderer::NK_R32_NAME_MAX` | variable |
| `renderer::NkEditOverlayStyle::kDecalVersCamera` | `renderer::NkEditOverlayStyle::kShiftTowardCamera` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemi` | `renderer::NkEditOverlayStyle::kHalfFace` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemiActif` | `renderer::NkEditOverlayStyle::kHalfFaceActive` | variable |
| `renderer::NkEditOverlayStyle::kFaceDemiSel` | `renderer::NkEditOverlayStyle::kHalfFaceSel` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemi` | `renderer::NkEditOverlayStyle::kHalfVertex` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemiActif` | `renderer::NkEditOverlayStyle::kHalfVertexActive` | variable |
| `renderer::NkEditOverlayStyle::kSommetDemiSel` | `renderer::NkEditOverlayStyle::kHalfVertexSel` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleForceDefaut` | `renderer::NkPostProcessStack::kLocalExpoDefaultStrength` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleHautesPleine` | `renderer::NkPostProcessStack::kLocalExpoFullHighlights` | variable |
| `renderer::NkPostProcessStack::kExpoLocaleOmbresPleine` | `renderer::NkPostProcessStack::kLocalExpoFullShadows` | variable |
| `renderer::NkRefletsEcran::kJeux` | `renderer::NkScreenReflections::kSets` | variable |
| `renderer::NkRender3D::kOmbreSansSlots` | `renderer::NkRender3D::kShadowNoSlots` | variable |
| `renderer::NkRender3D::kSsrJeuxMax` | `renderer::NkRender3D::kSsrMaxSets` | variable |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Core/NkLoiLumiere.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Core/NkLightLaw.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Materials/NkPeintureCarrosserie.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Materials/NkCarPaint.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureMesures.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureMeasures.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreaturePeau.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkCreatureSkin.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilleFichier.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFileFamily.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilles.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFamilies.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshNettoyage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshCleanup.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshNettoyageParams.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshCleanupParams.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkTerrainSable.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkSandTerrain.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkPontOIDN.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Denoiser/NkOIDNBridge.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/NkBrumeHorizon.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Environment/NkHorizonHaze.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkCarteLumiere.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkLightMap.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkFinitionImage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkImageFinishing.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkMatieresPhoto.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkPhotoMaterials.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkProceduralMaterials.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkSondesIrradiance.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkIrradianceProbes.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkSondesReflet.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkReflectionProbes.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurChemins.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkPathTracerCore.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTraceurGPU.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTracerGPU.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkZonesReglage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkTuningZones.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkEtalonnage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkColorGrading.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkFilmRendu.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkRenderFilm.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkLireReel.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkReadReal.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkPostChoix.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkPostChoice.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkRefletsEcran.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkScreenReflections.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAmbiances.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkAmbiences.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAppliedLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkAppliedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkArgileReglages.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkClaySettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkClaySettings.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkClaySettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkImageSettings.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkImageSettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLiveLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkLiveLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumiereAppliquee.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkAppliedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumierePrecalculee.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkPrecomputedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLumiereVive.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkLiveLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkPrecomputedLight.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkPrecomputedLight.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkProgressiveView.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkProgressiveView.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRealisticRenderEngine.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkRealisticRenderEngine.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkReglagesImage.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkImageSettings.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRenduRealisteMoteur.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkRealisticRenderEngine.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkSceneRealiste.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realistic/NkRealisticScene.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkVueProgressive.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkProgressiveView.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Render3D/NkTriProfondeur.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Render3D/NkDepthSort.h` |
| `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/VoxelAO/NkVoxelSondes.h` | `Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/VoxelAO/NkVoxelProbes.h` |
