---
titre: Migration de NKMedia : anciens et nouveaux noms
resume: Les anciens noms de NKMedia et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nkmedia
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `media::EntreeZip` | `media::ZipEntry` | structure |
| `media::NkH264Encoder::Profil` | `media::NkH264Encoder::Profile` | structure |
| `media::PageAspiree` | `media::CrawledPage` | structure |
| `media::pdf::NkPdfBloc` | `media::pdf::NkPdfBlock` | structure |
| `media::pdf::NkPdfDocColonnes` | `media::pdf::NkPdfDocColumns` | structure |
| `media::pdf::NkPdfPageColonnes` | `media::pdf::NkPdfPageColumns` | structure |
| `media::pdf::NkPdfStructIndex::Entree` | `media::pdf::NkPdfStructIndex::Entry` | structure |
| `media::pdf::NkPdfType1::Glyphe` | `media::pdf::NkPdfType1::Glyph` | structure |
| `media::ReglesAspiration` | `media::CrawlRules` | structure |
| `media::NkAmrMode::NK_AMR_MR102` | `media::NkAmrMode::NK_AmrMode_MR102` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR122` | `media::NkAmrMode::NK_AmrMode_MR122` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR475` | `media::NkAmrMode::NK_AmrMode_MR475` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR515` | `media::NkAmrMode::NK_AmrMode_MR515` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR59` | `media::NkAmrMode::NK_AmrMode_MR59` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR67` | `media::NkAmrMode::NK_AmrMode_MR67` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR74` | `media::NkAmrMode::NK_AmrMode_MR74` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_MR795` | `media::NkAmrMode::NK_AmrMode_MR795` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_NO_DATA` | `media::NkAmrMode::NK_AmrMode_No_Data` | valeur d'énumération |
| `media::NkAmrMode::NK_AMR_SID` | `media::NkAmrMode::NK_AmrMode_SID` | valeur d'énumération |
| `media::NkAv1FrameType::kAv1InterFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Inter_Frame` | valeur d'énumération |
| `media::NkAv1FrameType::kAv1IntraOnlyFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Intra_Only_Frame` | valeur d'énumération |
| `media::NkAv1FrameType::kAv1KeyFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Key_Frame` | valeur d'énumération |
| `media::NkAv1FrameType::kAv1SwitchFrame` | `media::NkAv1FrameType::NK_Av1FrameType_Switch_Frame` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuFrame` | `media::NkAv1ObuType::NK_Av1ObuType_Frame` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuFrameHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Frame_Header` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuMetadata` | `media::NkAv1ObuType::NK_Av1ObuType_Metadata` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuPadding` | `media::NkAv1ObuType::NK_Av1ObuType_Padding` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuRedundantFrameHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Redundant_Frame_Header` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuReserved0` | `media::NkAv1ObuType::NK_Av1ObuType_Reserved_0` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuSequenceHeader` | `media::NkAv1ObuType::NK_Av1ObuType_Sequence_Header` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuTemporalDelimiter` | `media::NkAv1ObuType::NK_Av1ObuType_Temporal_Delimiter` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuTileGroup` | `media::NkAv1ObuType::NK_Av1ObuType_Tile_Group` | valeur d'énumération |
| `media::NkAv1ObuType::kAv1ObuTileList` | `media::NkAv1ObuType::NK_Av1ObuType_Tile_List` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcContextCount` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_HEVC_Context_Count` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxAbsMvdGreater0` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Abs_Mvd_Greater_0` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxAbsMvdGreater1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Abs_Mvd_Greater_1` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCbfCbCr` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cbf_Cb_CR` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCbfLuma` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cbf_Luma` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCoeffAbsGreater1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Coeff_Abs_Greater_1` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCoeffAbsGreater2` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Coeff_Abs_Greater_2` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCuChromaQpOffsetFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCuChromaQpOffsetIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Chroma_Qp_Offset_Idx` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCuQpDelta` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Qp_Delta` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxCuTransquantBypass` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Cu_Transquant_Bypass` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxExplicitRdpcmDir` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Explicit_Rdpcm_Dir` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxExplicitRdpcmFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Explicit_Rdpcm_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxInterPredIdc` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Inter_Pred_Idc` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxIntraChromaPredMode` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Intra_Chroma_Pred_Mode` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxLastSigCoeffXPrefix` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Last_Sig_Coeff_X_Prefix` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxLastSigCoeffYPrefix` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Last_Sig_Coeff_Y_Prefix` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxLog2ResScaleAbs` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Log_2_Res_Scale_Abs` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxMergeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Merge_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxMergeIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Merge_Idx` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxMvpLxFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Mvp_LX_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxNoResidualData` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_No_Residual_Data` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxPartMode` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Part_Mode` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxPredModeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Pred_Mode_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxPrevIntraLumaPred` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Prev_Intra_Luma_Pred` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxRefIdxL0` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Ref_Idx_L0` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxRefIdxL1` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Ref_Idx_L1` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxResScaleSign` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Res_Scale_Sign` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSaoMergeFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sao_Merge_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSaoTypeIdx` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sao_Type_Idx` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSigCoeffFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sig_Coeff_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSigCoeffGroupFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Sig_Coeff_Group_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSkipFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Skip_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSplitCuFlag` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Split_Cu_Flag` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxSplitTransform` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Split_Transform` | valeur d'énumération |
| `media::NkHevcCtxIdx::kHevcCtxTransformSkip` | `media::NkHevcCtxIdx::NK_HevcCtxIdx_Transform_Skip` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalAud` | `media::NkHevcNalType::NK_HevcNalType_Aud` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalBlaNLp` | `media::NkHevcNalType::NK_HevcNalType_Bla_N_Lp` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalBlaWLp` | `media::NkHevcNalType::NK_HevcNalType_Bla_W_Lp` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalBlaWRadl` | `media::NkHevcNalType::NK_HevcNalType_Bla_W_Radl` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalCra` | `media::NkHevcNalType::NK_HevcNalType_Cra` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalEob` | `media::NkHevcNalType::NK_HevcNalType_Eob` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalEos` | `media::NkHevcNalType::NK_HevcNalType_Eos` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalFd` | `media::NkHevcNalType::NK_HevcNalType_Fd` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalIdrNLp` | `media::NkHevcNalType::NK_HevcNalType_Idr_N_Lp` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalIdrWRadl` | `media::NkHevcNalType::NK_HevcNalType_Idr_W_Radl` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalPps` | `media::NkHevcNalType::NK_HevcNalType_Pps` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalPrefixSei` | `media::NkHevcNalType::NK_HevcNalType_Prefix_Sei` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalRadlN` | `media::NkHevcNalType::NK_HevcNalType_Radl_N` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalRadlR` | `media::NkHevcNalType::NK_HevcNalType_Radl_R` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalRaslN` | `media::NkHevcNalType::NK_HevcNalType_Rasl_N` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalRaslR` | `media::NkHevcNalType::NK_HevcNalType_Rasl_R` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalSps` | `media::NkHevcNalType::NK_HevcNalType_Sps` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalStsaN` | `media::NkHevcNalType::NK_HevcNalType_Stsa_N` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalStsaR` | `media::NkHevcNalType::NK_HevcNalType_Stsa_R` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalSuffixSei` | `media::NkHevcNalType::NK_HevcNalType_Suffix_Sei` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalTrailN` | `media::NkHevcNalType::NK_HevcNalType_Trail_N` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalTrailR` | `media::NkHevcNalType::NK_HevcNalType_Trail_R` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalTsaN` | `media::NkHevcNalType::NK_HevcNalType_Tsa_N` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalTsaR` | `media::NkHevcNalType::NK_HevcNalType_Tsa_R` | valeur d'énumération |
| `media::NkHevcNalType::kHevcNalVps` | `media::NkHevcNalType::NK_HevcNalType_Vps` | valeur d'énumération |
| `media::NkHevcSliceType::kHevcSliceB` | `media::NkHevcSliceType::NK_HevcSliceType_B` | valeur d'énumération |
| `media::NkHevcSliceType::kHevcSliceI` | `media::NkHevcSliceType::NK_HevcSliceType_I` | valeur d'énumération |
| `media::NkHevcSliceType::kHevcSliceP` | `media::NkHevcSliceType::NK_HevcSliceType_P` | valeur d'énumération |
| `media::NkImageSeqFormat::BMP` | `media::NkImageSeqFormat::NK_ImageSeqFormat_BMP` | valeur d'énumération |
| `media::NkImageSeqFormat::JPEG` | `media::NkImageSeqFormat::NK_ImageSeqFormat_JPEG` | valeur d'énumération |
| `media::NkImageSeqFormat::PNG` | `media::NkImageSeqFormat::NK_ImageSeqFormat_PNG` | valeur d'énumération |
| `media::NkImageSeqFormat::QOI` | `media::NkImageSeqFormat::NK_ImageSeqFormat_QOI` | valeur d'énumération |
| `media::NkImageSeqFormat::TGA` | `media::NkImageSeqFormat::NK_ImageSeqFormat_TGA` | valeur d'énumération |
| `media::NkMediaContainer::NK_FLAC` | `media::NkMediaContainer::NK_MediaContainer_FLAC` | valeur d'énumération |
| `media::NkMediaContainer::NK_MP3` | `media::NkMediaContainer::NK_MediaContainer_MP3` | valeur d'énumération |
| `media::NkMediaContainer::NK_MP4` | `media::NkMediaContainer::NK_MediaContainer_MP4` | valeur d'énumération |
| `media::NkMediaContainer::NK_OGG` | `media::NkMediaContainer::NK_MediaContainer_OGG` | valeur d'énumération |
| `media::NkMediaContainer::NK_UNKNOWN` | `media::NkMediaContainer::NK_MediaContainer_Unknown` | valeur d'énumération |
| `media::NkMediaContainer::NK_WAV` | `media::NkMediaContainer::NK_MediaContainer_WAV` | valeur d'énumération |
| `media::NkMediaContainer::NK_WEBM` | `media::NkMediaContainer::NK_MediaContainer_WebM` | valeur d'énumération |
| `media::NkMediaTrackType::NK_AUDIO` | `media::NkMediaTrackType::NK_MediaTrackType_Audio` | valeur d'énumération |
| `media::NkMediaTrackType::NK_UNKNOWN` | `media::NkMediaTrackType::NK_MediaTrackType_Unknown` | valeur d'énumération |
| `media::NkMediaTrackType::NK_VIDEO` | `media::NkMediaTrackType::NK_MediaTrackType_Video` | valeur d'énumération |
| `media::NkOpusBandwidth::NK_FB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Fb` | valeur d'énumération |
| `media::NkOpusBandwidth::NK_MB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Mb` | valeur d'énumération |
| `media::NkOpusBandwidth::NK_NB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Nb` | valeur d'énumération |
| `media::NkOpusBandwidth::NK_SWB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Swb` | valeur d'énumération |
| `media::NkOpusBandwidth::NK_WB` | `media::NkOpusBandwidth::NK_OpusBandwidth_Wb` | valeur d'énumération |
| `media::NkOpusMode::NK_CELT_ONLY` | `media::NkOpusMode::NK_OpusMode_Celt_Only` | valeur d'énumération |
| `media::NkOpusMode::NK_HYBRID` | `media::NkOpusMode::NK_OpusMode_Hybrid` | valeur d'énumération |
| `media::NkOpusMode::NK_SILK_ONLY` | `media::NkOpusMode::NK_OpusMode_Silk_Only` | valeur d'énumération |
| `media::NkRecorderCodec::H264` | `media::NkRecorderCodec::NK_RecorderCodec_H264` | valeur d'énumération |
| `media::NkRecorderCodec::MJPEG` | `media::NkRecorderCodec::NK_RecorderCodec_MJPEG` | valeur d'énumération |
| `media::NkVideoCodec::MJPEG` | `media::NkVideoCodec::NK_VideoCodec_MJPEG` | valeur d'énumération |
| `media::NkVideoCodec::MPEG1` | `media::NkVideoCodec::NK_VideoCodec_MPEG1` | valeur d'énumération |
| `media::NkVideoCodec::RAW_BGR` | `media::NkVideoCodec::NK_VideoCodec_Raw_BGR` | valeur d'énumération |
| `media::NkVideoContainer::AVI` | `media::NkVideoContainer::NK_VideoContainer_AVI` | valeur d'énumération |
| `media::NkVideoContainer::ELEMENTARY` | `media::NkVideoContainer::NK_VideoContainer_Elementary` | valeur d'énumération |
| `media::NkVideoContainer::MOV` | `media::NkVideoContainer::NK_VideoContainer_MOV` | valeur d'énumération |
| `media::NkVideoInputFormat::BGR24` | `media::NkVideoInputFormat::NK_VideoInputFormat_BGR24` | valeur d'énumération |
| `media::NkVideoInputFormat::RGB24` | `media::NkVideoInputFormat::NK_VideoInputFormat_RGB24` | valeur d'énumération |
| `media::NkVideoInputFormat::RGBA32` | `media::NkVideoInputFormat::NK_VideoInputFormat_RGBA32` | valeur d'énumération |
| `media::NkVp9FrameType::kVp9KeyFrame` | `media::NkVp9FrameType::NK_Vp9FrameType_Key_Frame` | valeur d'énumération |
| `media::NkVp9FrameType::kVp9NonKeyFrame` | `media::NkVp9FrameType::NK_Vp9FrameType_Non_Key_Frame` | valeur d'énumération |
| `media::NkVp9InterpFilter::kVp9Bilinear` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Bilinear` | valeur d'énumération |
| `media::NkVp9InterpFilter::kVp9Eighttap` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap` | valeur d'énumération |
| `media::NkVp9InterpFilter::kVp9EighttapSharp` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap_Sharp` | valeur d'énumération |
| `media::NkVp9InterpFilter::kVp9EighttapSmooth` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Eight_Tap_Smooth` | valeur d'énumération |
| `media::NkVp9InterpFilter::kVp9Switchable` | `media::NkVp9InterpFilter::NK_Vp9InterpFilter_Switchable` | valeur d'énumération |
| `media::NkVp9ReferenceMode::kVp9CompoundReference` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Compound_Reference` | valeur d'énumération |
| `media::NkVp9ReferenceMode::kVp9ReferenceModeSelect` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Select` | valeur d'énumération |
| `media::NkVp9ReferenceMode::kVp9SingleReference` | `media::NkVp9ReferenceMode::NK_Vp9ReferenceMode_Single_Reference` | valeur d'énumération |
| `media::NkWebmAudioCodec::NONE` | `media::NkWebmAudioCodec::NK_WebmAudioCodec_None` | valeur d'énumération |
| `media::NkWebmAudioCodec::OPUS` | `media::NkWebmAudioCodec::NK_WebmAudioCodec_Opus` | valeur d'énumération |
| `media::NkWebmVideoCodec::NONE` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_None` | valeur d'énumération |
| `media::NkWebmVideoCodec::VP8` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_VP8` | valeur d'énumération |
| `media::NkWebmVideoCodec::VP9` | `media::NkWebmVideoCodec::NK_WebmVideoCodec_VP9` | valeur d'énumération |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_MACROMAN` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Mac_Roman` | valeur d'énumération |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_NONE` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_None` | valeur d'énumération |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_STANDARD` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Standard` | valeur d'énumération |
| `media::pdf::NkPdfFont::NkBaseEnc::NK_ENC_WINANSI` | `media::pdf::NkPdfFont::NkBaseEnc::NK_BaseEnc_Win_Ansi` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_ARRAY` | `media::pdf::NkPdfKind::NK_PdfKind_Array` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_BOOL` | `media::pdf::NkPdfKind::NK_PdfKind_Bool` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_DICT` | `media::pdf::NkPdfKind::NK_PdfKind_Dict` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_INT` | `media::pdf::NkPdfKind::NK_PdfKind_Int` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_NAME` | `media::pdf::NkPdfKind::NK_PdfKind_Name` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_NULL` | `media::pdf::NkPdfKind::NK_PdfKind_Null` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_REAL` | `media::pdf::NkPdfKind::NK_PdfKind_Real` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_REF` | `media::pdf::NkPdfKind::NK_PdfKind_Ref` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_STREAM` | `media::pdf::NkPdfKind::NK_PdfKind_Stream` | valeur d'énumération |
| `media::pdf::NkPdfKind::NK_PDF_STRING` | `media::pdf::NkPdfKind::NK_PdfKind_String` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_ENCRYPTED` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Encrypted` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_OPEN` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Open` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_SIGNATURE` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Signature` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_STRUCTURE` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Structure` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_ERR_XREF` | `media::pdf::NkPdfStatus::NK_PdfStatus_Err_Xref` | valeur d'énumération |
| `media::pdf::NkPdfStatus::NK_PDF_OK` | `media::pdf::NkPdfStatus::NK_PdfStatus_OK` | valeur d'énumération |
| `media::BlocDArticle` | `media::ArticleBlock` | fonction |
| `media::CheminInterdit` | `media::IsPathDisallowed` | fonction |
| `media::CommandeAGarderLArgument` | `media::CommandKeepsArgument` | fonction |
| `media::DossierDe` | `media::FolderOf` | fonction |
| `media::EnvironnementAJeter` | `media::EnvironmentToDrop` | fonction |
| `media::EstPageLisible` | `media::IsReadablePage` | fonction |
| `media::ExtraireEntree` | `media::ExtractEntry` | fonction |
| `media::HoteDe` | `media::HostOf` | fonction |
| `media::LatexVersTexte` | `media::LatexToText` | fonction |
| `media::Lire16` | `media::Read16` | fonction |
| `media::Lire32` | `media::Read32` | fonction |
| `media::LireArchive` | `media::ReadArchive` | fonction |
| `media::LireCatalogueZip` | `media::ReadZipCatalog` | fonction |
| `media::LireEpub` | `media::ReadEpub` | fonction |
| `media::LireFichierBrut` | `media::ReadRawFile` | fonction |
| `media::LireLatex` | `media::ReadLatex` | fonction |
| `media::LireRobots` | `media::ReadRobots` | fonction |
| `media::MemeMot` | `media::SameWord` | fonction |
| `media::PageWebVersTexte` | `media::WebPageToText` | fonction |
| `media::pdf::AjouterUtf8` | `media::pdf::AppendUtf8` | fonction |
| `media::pdf::LireEntier` | `media::pdf::ReadInteger` | fonction |
| `media::pdf::LongueurC` | `media::pdf::CStringLength` | fonction |
| `media::pdf::NkPdfAnalyserColonnesPage` | `media::pdf::NkPdfAnalyzePageColumns` | fonction |
| `media::pdf::NkPdfAnalyserDate` | `media::pdf::NkPdfParseDate` | fonction |
| `media::pdf::NkPdfChaineVersUtf8` | `media::pdf::NkPdfStringToUtf8` | fonction |
| `media::pdf::NkPdfDetecterColonnes` | `media::pdf::NkPdfDetectColumns` | fonction |
| `media::pdf::NkPdfLireInfo` | `media::pdf::NkPdfReadInfo` | fonction |
| `media::pdf::NkPdfPartHorsStructure` | `media::pdf::NkPdfPartOutsideStructure` | fonction |
| `media::RacineDe` | `media::RootOf` | fonction |
| `media::ReleverLiens` | `media::CollectLinks` | fonction |
| `media::ResoudreLien` | `media::ResolveLink` | fonction |
| `media::RessembleADuTexte` | `media::LooksLikeText` | fonction |
| `media::XhtmlVersTexte` | `media::XhtmlToText` | fonction |
| `media::NkAacEncoder::DernierFacteur` | `media::NkAacEncoder::LastFactor` | méthode |
| `media::NkH264Encoder::ActiverProfil` | `media::NkH264Encoder::EnableProfile` | méthode |
| `media::NkH264Encoder::EcrireEnteteTranche` | `media::NkH264Encoder::WriteSliceHeader` | méthode |
| `media::NkH264Encoder::EncoderTrancheI` | `media::NkH264Encoder::EncodeSliceI` | méthode |
| `media::NkH264Encoder::EncoderTrancheP` | `media::NkH264Encoder::EncodeSliceP` | méthode |
| `media::NkH264Encoder::ForcerImageCle` | `media::NkH264Encoder::ForceKeyFrame` | méthode |
| `media::NkH264Encoder::LireProfil` | `media::NkH264Encoder::ReadProfile` | méthode |
| `media::NkH264Encoder::McLumaBorne` | `media::NkH264Encoder::McLumaBounded` | méthode |
| `media::NkH264Encoder::PreparerPlans` | `media::NkH264Encoder::PreparePlanes` | méthode |
| `media::NkH264Encoder::ProfilCourant` | `media::NkH264Encoder::CurrentProfile` | méthode |
| `media::NkH264Encoder::ProfilMaintenantMs` | `media::NkH264Encoder::ProfileNowMs` | méthode |
| `media::NkH264Encoder::RechercheRapide` | `media::NkH264Encoder::FastSearch` | méthode |
| `media::NkH264Encoder::TranchesEffectives` | `media::NkH264Encoder::EffectiveSlices` | méthode |
| `media::NkVideoReader::SelfTestCouleurs` | `media::NkVideoReader::SelfTestColors` | méthode |
| `media::pdf::NkPdfFont::AvaitToUnicode` | `media::pdf::NkPdfFont::HadToUnicode` | méthode |
| `media::pdf::NkPdfFont::NbEntreesUni` | `media::pdf::NkPdfFont::UniEntryCount` | méthode |
| `media::pdf::NkPdfStructIndex::Construire` | `media::pdf::NkPdfStructIndex::Build` | méthode |
| `media::pdf::NkPdfStructIndex::Parcourir` | `media::pdf::NkPdfStructIndex::Walk` | méthode |
| `media::pdf::NkPdfStructIndex::Rang` | `media::pdf::NkPdfStructIndex::Rank` | méthode |
| `media::pdf::NkPdfStructIndex::Taille` | `media::pdf::NkPdfStructIndex::Size` | méthode |
| `media::pdf::NkPdfStructIndex::Valide` | `media::pdf::NkPdfStructIndex::IsValid` | méthode |
| `media::pdf::NkPdfType1::Executer` | `media::pdf::NkPdfType1::Execute` | méthode |
| `media::DiagArchive::catalogueIllisible` | `media::DiagArchive::unreadableCatalog` | champ |
| `media::DiagArchive::decompressionRatee` | `media::DiagArchive::decompressionFailed` | champ |
| `media::DiagArchive::dossiers` | `media::DiagArchive::folders` | champ |
| `media::DiagArchive::mauvaiseExtension` | `media::DiagArchive::badExtension` | champ |
| `media::DiagArchive::pasDuTexte` | `media::DiagArchive::notText` | champ |
| `media::DiagArchive::tropGros` | `media::DiagArchive::tooLarge` | champ |
| `media::EntreeZip::methode` | `media::ZipEntry::method` | champ |
| `media::EntreeZip::nom` | `media::ZipEntry::name` | champ |
| `media::EntreeZip::tailleComp` | `media::ZipEntry::compressedSize` | champ |
| `media::EntreeZip::tailleDecomp` | `media::ZipEntry::uncompressedSize` | champ |
| `media::NkAacEncoder::mDernierFacteur` | `media::NkAacEncoder::mLastFactor` | champ |
| `media::NkAacEncoder::mOuvert` | `media::NkAacEncoder::mOpen` | champ |
| `media::NkAacEncoder::mutationSansFacteurDeux` | `media::NkAacEncoder::mutationWithoutFactorTwo` | champ |
| `media::NkH264Encoder::mDepuisIdr` | `media::NkH264Encoder::mSinceIdr` | champ |
| `media::NkH264Encoder::mForcerIdr` | `media::NkH264Encoder::mForceIdr` | champ |
| `media::NkH264Encoder::mPlanLignes` | `media::NkH264Encoder::mPlaneLines` | champ |
| `media::NkH264Encoder::mPlansPrets` | `media::NkH264Encoder::mPlanesReady` | champ |
| `media::NkH264Encoder::mProfil` | `media::NkH264Encoder::mProfile` | champ |
| `media::NkH264Encoder::mProfilActif` | `media::NkH264Encoder::mProfileActive` | champ |
| `media::NkH264Encoder::mutationPlansArrondi` | `media::NkH264Encoder::mutationRoundedPlanes` | champ |
| `media::NkH264Encoder::mutationRechercheZero` | `media::NkH264Encoder::mutationZeroSearch` | champ |
| `media::NkH264Encoder::Profil::deblocageMs` | `media::NkH264Encoder::Profile::deblockingMs` | champ |
| `media::NkH264Encoder::Profil::mbSautes` | `media::NkH264Encoder::Profile::mbSkipped` | champ |
| `media::NkH264Encoder::Profil::mouvementMs` | `media::NkH264Encoder::Profile::motionMs` | champ |
| `media::NkH264Encoder::Profil::positionsEntieres` | `media::NkH264Encoder::Profile::integerPositions` | champ |
| `media::NkH264Encoder::Profil::residuMs` | `media::NkH264Encoder::Profile::residualMs` | champ |
| `media::NkH264Encoder::Profil::sautMs` | `media::NkH264Encoder::Profile::skipMs` | champ |
| `media::NkH264Encoder::rechercheExhaustive` | `media::NkH264Encoder::exhaustiveSearch` | champ |
| `media::NkH264Encoder::tranches` | `media::NkH264Encoder::slices` | champ |
| `media::NkVideoReaderInfo::matrice` | `media::NkVideoReaderInfo::matrix` | champ |
| `media::NkVideoReaderInfo::pleinePlage` | `media::NkVideoReaderInfo::fullRange` | champ |
| `media::NkVideoRecorder::Item::imageCle` | `media::NkVideoRecorder::Item::keyFrame` | champ |
| `media::PageAspiree::blocsGardes` | `media::CrawledPage::keptBlocks` | champ |
| `media::PageAspiree::blocsJetes` | `media::CrawledPage::droppedBlocks` | champ |
| `media::PageAspiree::texte` | `media::CrawledPage::text` | champ |
| `media::pdf::NkPdfBloc::niveau` | `media::pdf::NkPdfBlock::level` | champ |
| `media::pdf::NkPdfBloc::texte` | `media::pdf::NkPdfBlock::text` | champ |
| `media::pdf::NkPdfDate::aFuseau` | `media::pdf::NkPdfDate::hasTimeZone` | champ |
| `media::pdf::NkPdfDate::annee` | `media::pdf::NkPdfDate::year` | champ |
| `media::pdf::NkPdfDate::brut` | `media::pdf::NkPdfDate::raw` | champ |
| `media::pdf::NkPdfDate::fuseauMin` | `media::pdf::NkPdfDate::timeZoneMinutes` | champ |
| `media::pdf::NkPdfDate::heure` | `media::pdf::NkPdfDate::hour` | champ |
| `media::pdf::NkPdfDate::jour` | `media::pdf::NkPdfDate::day` | champ |
| `media::pdf::NkPdfDate::mois` | `media::pdf::NkPdfDate::month` | champ |
| `media::pdf::NkPdfDate::seconde` | `media::pdf::NkPdfDate::second` | champ |
| `media::pdf::NkPdfDate::valide` | `media::pdf::NkPdfDate::valid` | champ |
| `media::pdf::NkPdfDocColonnes::hauteurMediane` | `media::pdf::NkPdfDocColumns::medianHeight` | champ |
| `media::pdf::NkPdfDocColonnes::multiColonnes` | `media::pdf::NkPdfDocColumns::multiColumn` | champ |
| `media::pdf::NkPdfDocColonnes::pagesAnalysees` | `media::pdf::NkPdfDocColumns::pagesAnalyzed` | champ |
| `media::pdf::NkPdfDocColonnes::pagesMultiColonnes` | `media::pdf::NkPdfDocColumns::multiColumnPages` | champ |
| `media::pdf::NkPdfDocInfo::auteur` | `media::pdf::NkPdfDocInfo::author` | champ |
| `media::pdf::NkPdfDocInfo::createur` | `media::pdf::NkPdfDocInfo::creator` | champ |
| `media::pdf::NkPdfDocInfo::langue` | `media::pdf::NkPdfDocInfo::language` | champ |
| `media::pdf::NkPdfDocInfo::motsCles` | `media::pdf::NkPdfDocInfo::keywords` | champ |
| `media::pdf::NkPdfDocInfo::producteur` | `media::pdf::NkPdfDocInfo::producer` | champ |
| `media::pdf::NkPdfDocInfo::sujet` | `media::pdf::NkPdfDocInfo::subject` | champ |
| `media::pdf::NkPdfDocInfo::titre` | `media::pdf::NkPdfDocInfo::title` | champ |
| `media::pdf::NkPdfFont::mAvaitToUnicode` | `media::pdf::NkPdfFont::mHadToUnicode` | champ |
| `media::pdf::NkPdfFont::mCffIndexe` | `media::pdf::NkPdfFont::mCffIndexed` | champ |
| `media::pdf::NkPdfPageColonnes::gouttiereLargeur` | `media::pdf::NkPdfPageColumns::gutterWidth` | champ |
| `media::pdf::NkPdfPageColonnes::gouttiereX` | `media::pdf::NkPdfPageColumns::gutterX` | champ |
| `media::pdf::NkPdfPageColonnes::multiColonnes` | `media::pdf::NkPdfPageColumns::multiColumn` | champ |
| `media::pdf::NkPdfRenderer::Stats::nSondeCodes` | `media::pdf::NkPdfRenderer::Stats::nProbeCodes` | champ |
| `media::pdf::NkPdfRenderer::Stats::nSondeTable` | `media::pdf::NkPdfRenderer::Stats::nProbeTable` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeCodes` | `media::pdf::NkPdfRenderer::Stats::probeCodes` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeEntrees` | `media::pdf::NkPdfRenderer::Stats::probeEntries` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeFont` | `media::pdf::NkPdfRenderer::Stats::probeFont` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeFontName` | `media::pdf::NkPdfRenderer::Stats::probeFontName` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeTable` | `media::pdf::NkPdfRenderer::Stats::probeTable` | champ |
| `media::pdf::NkPdfRenderer::Stats::sondeTwoByte` | `media::pdf::NkPdfRenderer::Stats::probeTwoByte` | champ |
| `media::pdf::NkPdfRenderer::Stats::tuDeclaree` | `media::pdf::NkPdfRenderer::Stats::tuDeclared` | champ |
| `media::pdf::NkPdfStructIndex::Entree::niveau` | `media::pdf::NkPdfStructIndex::Entry::level` | champ |
| `media::pdf::NkPdfStructIndex::Entree::rang` | `media::pdf::NkPdfStructIndex::Entry::rank` | champ |
| `media::pdf::NkPdfStructIndex::mEntrees` | `media::pdf::NkPdfStructIndex::mEntries` | champ |
| `media::pdf::NkPdfStructIndex::mPageObjets` | `media::pdf::NkPdfStructIndex::mPageObjects` | champ |
| `media::pdf::NkPdfType1::Glyphe::debut` | `media::pdf::NkPdfType1::Glyph::start` | champ |
| `media::pdf::NkPdfType1::Glyphe::longueur` | `media::pdf::NkPdfType1::Glyph::length` | champ |
| `media::pdf::NkPdfType1::Glyphe::nom` | `media::pdf::NkPdfType1::Glyph::name` | champ |
| `media::pdf::NkPdfType1::mEncodage` | `media::pdf::NkPdfType1::mEncoding` | champ |
| `media::pdf::NkPdfType1::mEncodageStandard` | `media::pdf::NkPdfType1::mStandardEncoding` | champ |
| `media::pdf::NkPdfType1::mGlyphes` | `media::pdf::NkPdfType1::mGlyphs` | champ |
| `media::pdf::NkPdfType1::mMatrice` | `media::pdf::NkPdfType1::mMatrix` | champ |
| `media::pdf::NkPdfType1::mPrive` | `media::pdf::NkPdfType1::mPrivate` | champ |
| `media::pdf::NkPdfType1::mSubrDebut` | `media::pdf::NkPdfType1::mSubrStart` | champ |
| `media::pdf::NkPdfType1::mSubrLongueur` | `media::pdf::NkPdfType1::mSubrLength` | champ |
| `media::pdf::NkPdfType1::mValide` | `media::pdf::NkPdfType1::mValid` | champ |
| `media::ReglesAspiration::delaiMs` | `media::CrawlRules::delayMs` | champ |
| `media::ReglesAspiration::longueurMini` | `media::CrawlRules::minLength` | champ |
| `media::ReglesAspiration::profondeurMax` | `media::CrawlRules::maxDepth` | champ |
| `media::NkH264Decoder::sMutationBanc` | `media::NkH264Decoder::sBenchMutation` | variable |
| `media::NkH264Encoder::kPlanMarge` | `media::NkH264Encoder::kPlaneMargin` | variable |
| `media::NkVideoReader::sMutationCouleurs` | `media::NkVideoReader::sColorsMutation` | variable |
| `media::pdf::kNkPdfSeuilHorsStructure` | `media::pdf::kNkPdfOutsideStructureThreshold` | variable |
| `media::pdf::kNkPdfSeuilPagesColonnes` | `media::pdf::kNkPdfColumnPagesThreshold` | variable |
| `NK_MEDIA_ASPIRATEUR_H` | `NK_MEDIA_CRAWLER_H` | macro |

## Les en-têtes renommés

| Ancien chemin | Nouveau chemin |
|---|---|
| `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkAspirateur.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkCrawler.h` |
| `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkPageWeb.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Document/NkWebPage.h` |
| `Kernel/Runtime/NKMedia/src/NKMedia/Pdf/NkPdfColonnes.h` | `Kernel/Runtime/NKMedia/src/NKMedia/Pdf/NkPdfColumns.h` |
