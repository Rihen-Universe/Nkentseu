// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkCocoaCameraBackend.mm
// =============================================================================
// Description :
//   Le corps du dorsal macOS de la capture caméra (AVFoundation).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#import <AVFoundation/AVFoundation.h>
#import <CoreVideo/CoreVideo.h>
#import <CoreMedia/CoreMedia.h>

#include "NkCocoaCameraBackend.h"
#include "NKCamera/NkCameraSystem.h"

// ---------------------------------------------------------------------------
// Delegate ObjC qui reçoit les frames
// ---------------------------------------------------------------------------

@interface NkAVDelegate : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate>
@property(nonatomic, assign) nkentseu::NkCocoaCameraBackend *backend;
@end

@implementation NkAVDelegate

- (void)captureOutput:(AVCaptureOutput *)output
	didOutputSampleBuffer:(CMSampleBufferRef)sampleBuffer
		   fromConnection:(AVCaptureConnection *)connection {
	if (self.backend)
		self.backend->OnSampleBuffer((__bridge void *)sampleBuffer);
}

@end

// ---------------------------------------------------------------------------
// (18/12/2026) Les caméras vidéo de la machine, UNE liste pour l'énumération ET pour l'ouverture (l'index
// de l'une est celui de l'autre). Avant : « [AVCaptureDevice devicesWithMediaType:AVMediaTypeVideo] », dépréciée depuis
// macOS 10.15 (deux avertissements, run de CI 50337035261). Sa remplaçante : AVCaptureDeviceDiscoverySession, qui
// demande les GENRES de caméra. Pour garder ce que rendait l'ancienne (toutes les caméras vidéo) : la caméra intégrée,
// les externes (USB, virtuelles), et selon le système la caméra de continuité (iPhone, macOS 14) et la vue du bureau
// (macOS 13). Le genre « externe » a changé de nom en macOS 14 (ExternalUnknown, déprécié, devient External) : chaque
// nom n'est employé que là où il n'est pas déprécié, selon la cible minimale et le SDK.
// ---------------------------------------------------------------------------
static NSArray<AVCaptureDevice *> *NkCamerasVideoMac() {
	NSMutableArray<AVCaptureDeviceType> *genres =
		[NSMutableArray arrayWithObject:AVCaptureDeviceTypeBuiltInWideAngleCamera];
#if defined(__MAC_14_0) && __MAC_OS_X_VERSION_MIN_REQUIRED >= __MAC_14_0
	// Cible minimale macOS 14 ou plus : les noms neufs existent toujours.
	[genres addObject:AVCaptureDeviceTypeExternal];
	[genres addObject:AVCaptureDeviceTypeContinuityCamera];
#elif defined(__MAC_14_0) && __MAC_OS_X_VERSION_MAX_ALLOWED >= __MAC_14_0
	// SDK 14 ou plus, cible plus ancienne (12.0 en CI) : le nom neuf là où le système le connaît, l'ancien ailleurs.
	if (@available(macOS 14.0, *)) {
		[genres addObject:AVCaptureDeviceTypeExternal];
		[genres addObject:AVCaptureDeviceTypeContinuityCamera];
	} else {
		[genres addObject:AVCaptureDeviceTypeExternalUnknown];
	}
#else
	// SDK antérieur à 14 : seul l'ancien nom existe (déprécié en 14 seulement).
	[genres addObject:AVCaptureDeviceTypeExternalUnknown];
#endif
#if defined(__MAC_13_0) && __MAC_OS_X_VERSION_MAX_ALLOWED >= __MAC_13_0
	if (@available(macOS 13.0, *)) {
		[genres addObject:AVCaptureDeviceTypeDeskViewCamera];
	}
#endif
	AVCaptureDeviceDiscoverySession *recherche =
		[AVCaptureDeviceDiscoverySession discoverySessionWithDeviceTypes:genres
															   mediaType:AVMediaTypeVideo
																position:AVCaptureDevicePositionUnspecified];
	return recherche.devices;
}

namespace nkentseu {

	NkCocoaCameraBackend::NkCocoaCameraBackend() = default;

	NkCocoaCameraBackend::~NkCocoaCameraBackend() {
		Shutdown();
	}

	bool NkCocoaCameraBackend::Init() {
		return true;
	}

	void NkCocoaCameraBackend::Shutdown() {
		StopStreaming();
	}

	// ---------------------------------------------------------------------------

	NkVector<NkCameraDevice> NkCocoaCameraBackend::EnumerateDevices() {
		NkVector<NkCameraDevice> result;
		// (18/12/2026) Avant : [AVCaptureDevice devicesWithMediaType:AVMediaTypeVideo] (dépréciée).
		NSArray<AVCaptureDevice *> *devs = NkCamerasVideoMac();
		uint32 idx = 0;
		for (AVCaptureDevice *d in devs) {
			NkCameraDevice dev;
			dev.index = idx++;
			dev.id = [[d uniqueID] UTF8String];
			dev.name = [[d localizedName] UTF8String];
			if (d.position == AVCaptureDevicePositionFront)
				dev.facing = NkCameraFacing::NK_CameraFacing_Front;
			else if (d.position == AVCaptureDevicePositionBack)
				dev.facing = NkCameraFacing::NK_CameraFacing_Back;
			else
				dev.facing = NkCameraFacing::NK_CameraFacing_External;

			// Modes
			for (AVCaptureDeviceFormat *fmt in d.formats) {
				CMVideoDimensions dim = CMVideoFormatDescriptionGetDimensions(fmt.formatDescription);
				NkCameraDevice::Mode mode;
				mode.width = static_cast<uint32>(dim.width);
				mode.height = static_cast<uint32>(dim.height);
				mode.fps = 30;
				mode.format = NkPixelFormat::NK_PixelFormat_BGRA8;
				if (mode.width > 0 && mode.height > 0)
					dev.modes.PushBack(mode);
			}
			result.PushBack(dev);
		}
		return result;
	}

	// ---------------------------------------------------------------------------

	bool NkCocoaCameraBackend::StartStreaming(const NkCameraConfig &config) {
		// Sélectionner le device (la même liste qu'EnumerateDevices : l'index se correspond)
		// (18/12/2026) Avant : [AVCaptureDevice devicesWithMediaType:AVMediaTypeVideo] (dépréciée).
		NSArray<AVCaptureDevice *> *devs = NkCamerasVideoMac();
		if (config.deviceIndex >= (uint32)devs.count) {
			mLastError = "Device index out of range";
			return false;
		}
		AVCaptureDevice *device = devs[config.deviceIndex];

		NSError *err = nil;
		AVCaptureDeviceInput *input = [AVCaptureDeviceInput deviceInputWithDevice:device error:&err];
		if (!input) {
			mLastError = [[err localizedDescription] UTF8String];
			return false;
		}

		// Session
		AVCaptureSession *session = [[AVCaptureSession alloc] init];
		[session beginConfiguration];
		[session addInput:input];

		// Output BGRA
		AVCaptureVideoDataOutput *output = [[AVCaptureVideoDataOutput alloc] init];
		output.videoSettings = @{(NSString *)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA)};
		output.alwaysDiscardsLateVideoFrames = YES;

		NkAVDelegate *delegate = [[NkAVDelegate alloc] init];
		delegate.backend = this;
		dispatch_queue_t q = dispatch_queue_create("nk.camera.capture", DISPATCH_QUEUE_SERIAL);
		[output setSampleBufferDelegate:delegate queue:q];

		[session addOutput:output];
		[session commitConfiguration];
		[session startRunning];

		mSession = const_cast<void *>(CFBridgingRetain(session));
		mInput = const_cast<void *>(CFBridgingRetain(input));
		mOutput = const_cast<void *>(CFBridgingRetain(output));
		mDelegate = const_cast<void *>(CFBridgingRetain(delegate));

		mWidth = config.width;
		mHeight = config.height;
		mFPS = config.fps;
		mState = NkCameraState::NK_CameraState_Streaming;
		return true;
	}

	void NkCocoaCameraBackend::StopStreaming() {
		StopVideoRecord();
		if (mSession) {
			AVCaptureSession *session = (__bridge AVCaptureSession *)mSession;
			[session stopRunning];
			CFBridgingRelease(mSession);
			mSession = nullptr;
		}
		mState = NkCameraState::NK_CameraState_Closed;
	}

	// ---------------------------------------------------------------------------

	void NkCocoaCameraBackend::OnSampleBuffer(void *sampleBuf) {
		CMSampleBufferRef sb = (__bridge CMSampleBufferRef)sampleBuf;
		CVImageBufferRef ib = CMSampleBufferGetImageBuffer(sb);
		if (!ib)
			return;

		CVPixelBufferLockBaseAddress(ib, kCVPixelBufferLock_ReadOnly);
		uint8 *ptr = static_cast<uint8 *>(CVPixelBufferGetBaseAddress(ib));
		size_t stride = CVPixelBufferGetBytesPerRow(ib);
		size_t w = CVPixelBufferGetWidth(ib);
		size_t h = CVPixelBufferGetHeight(ib);

		NkCameraFrame frame;
		frame.width = static_cast<uint32>(w);
		frame.height = static_cast<uint32>(h);
		frame.stride = static_cast<uint32>(stride);
		frame.format = NkPixelFormat::NK_PixelFormat_BGRA8;
		frame.frameIndex = mFrameIdx++;
		frame.data.Resize(static_cast<usize>(stride * h));
		memcpy(frame.data.Data(), ptr, stride * h);

		CVPixelBufferUnlockBaseAddress(ib, kCVPixelBufferLock_ReadOnly);

		{
			threading::NkScopedLock<threading::NkMutex> lk(mMutex);
			mLastFrame = frame;
			mHasFrame = true;
		}
		if (mFrameCb)
			mFrameCb(frame);
	}

	bool NkCocoaCameraBackend::GetLastFrame(NkCameraFrame &out) {
		threading::NkScopedLock<threading::NkMutex> lk(mMutex);
		if (!mHasFrame)
			return false;
		out = mLastFrame;
		return true;
	}

	bool NkCocoaCameraBackend::CapturePhoto(NkPhotoCaptureResult &res) {
		threading::NkScopedLock<threading::NkMutex> lk(mMutex);
		if (!mHasFrame) {
			res.success = false;
			return false;
		}
		res.frame = mLastFrame;
		res.success = true;
		return true;
	}

	bool NkCocoaCameraBackend::CapturePhotoToFile(const NkString &path) {
		NkPhotoCaptureResult res;
		if (!CapturePhoto(res))
			return false;
		return NkCameraSystem::SaveFrameToFile(res.frame, path);
	}

	bool NkCocoaCameraBackend::StartVideoRecord(const NkVideoRecordConfig &config) {
		if (config.mode == NkVideoRecordConfig::Mode::NK_Mode_Image_Sequence_Only) {
			mLastError = "IMAGE_SEQUENCE_ONLY mode is not implemented on Cocoa backend yet";
			return false;
		}

		// Utiliser AVAssetWriter pour H.264
		NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:config.outputPath.CStr()]];
		NSError *err = nil;
		AVAssetWriter *writer = [[AVAssetWriter alloc] initWithURL:url fileType:AVFileTypeMPEG4 error:&err];
		if (!writer) {
			mLastError = [[err localizedDescription] UTF8String];
			return false;
		}

		NSDictionary *settings = @{
			AVVideoCodecKey : AVVideoCodecTypeH264,
			AVVideoWidthKey : @(mWidth),
			AVVideoHeightKey : @(mHeight),
			AVVideoCompressionPropertiesKey : @{AVVideoAverageBitRateKey : @(config.bitrateBps)}
		};
		AVAssetWriterInput *input = [AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo
																	   outputSettings:settings];
		input.expectsMediaDataInRealTime = YES;
		[writer addInput:input];
		[writer startWriting];
		[writer startSessionAtSourceTime:kCMTimeZero];

		mAssetWriter = const_cast<void *>(CFBridgingRetain(writer));
		mAssetInput = const_cast<void *>(CFBridgingRetain(input));
		mRecordStart = NkChrono::Now();
		mRecording = true;
		mState = NkCameraState::NK_CameraState_Recording;
		return true;
	}

	void NkCocoaCameraBackend::StopVideoRecord() {
		if (!mRecording)
			return;
		mRecording = false;
		if (mAssetWriter) {
			AVAssetWriter *writer = (__bridge AVAssetWriter *)mAssetWriter;
			CFBridgingRelease(mAssetWriter);
			mAssetWriter = nullptr;
			AVAssetWriterInput *input = (__bridge AVAssetWriterInput *)mAssetInput;
			CFBridgingRelease(mAssetInput);
			mAssetInput = nullptr;
			[input markAsFinished];
			[writer finishWritingWithCompletionHandler:^{
			}];
			mAssetWriter = nullptr;
			mAssetInput = nullptr;
		}
		if (mState == NkCameraState::NK_CameraState_Recording)
			mState = NkCameraState::NK_CameraState_Streaming;
	}

	bool NkCocoaCameraBackend::IsRecording() const {
		return mRecording;
	}

	float NkCocoaCameraBackend::GetRecordingDurationSeconds() const {
		if (!mRecording)
			return 0.f;
		return static_cast<float>((NkChrono::Now() - mRecordStart).seconds);
	}

	bool NkCocoaCameraBackend::SetAutoFocus(bool e) {
		// TODO: via AVCaptureDevice lock/configure
		(void)e;
		return false;
	}

	bool NkCocoaCameraBackend::SetTorch(bool e) {
		(void)e;
		return false;
	}

	bool NkCocoaCameraBackend::SetZoom(float z) {
		(void)z;
		return false;
	}

	bool NkCocoaCameraBackend::GetOrientation(NkCameraOrientation &out) {
#if defined(MAC_OS_X_VERSION_10_15) && MAC_OS_X_VERSION_MIN_REQUIRED >= MAC_OS_X_VERSION_10_15
		// CMMotionManager disponible sur macOS 10.15+ avec capteur de mouvement
		// (uniquement sur MacBook avec capteur)
		// Fallback: utiliser NSEvent pour la rotation trackpad
#endif
		(void)out;
		return false; // macOS desktop n'a pas d'IMU standard
	}
} // namespace nkentseu
