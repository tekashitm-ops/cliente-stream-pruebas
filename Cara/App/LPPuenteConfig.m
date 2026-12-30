/* Copia de -prepareToStreamApp: de Limelight/ViewControllers/MainFrameViewController.m
 * (Moonlight iOS, Copyright (c) 2014 Moonlight Stream; licencia GPLv3, LICENSE.txt).
 * Cambios: recibe juego y ventana, devuelve la configuración y no lleva lo del Apple TV.
 * No se retoca aquí: tests/test_config_copia.py falla si las dos copias dejan de ser iguales. */
#import "LPPuenteConfig.h"
#import "TemporaryApp.h"
#import "TemporarySettings.h"
#import "DataManager.h"
#import "ControllerSupport.h"
#import "Utils.h"

#import <AVFoundation/AVFoundation.h>
#import <VideoToolbox/VideoToolbox.h>

#include <Limelight.h>

@implementation LPPuenteConfig

+ (StreamConfiguration *)configuracionPara:(TemporaryApp *)app ventana:(UIWindow *)ventana {
    StreamConfiguration* _streamConfig = [[StreamConfiguration alloc] init];
    _streamConfig.host = app.host.activeAddress;
    _streamConfig.httpsPort = app.host.httpsPort;
    _streamConfig.appID = app.id;
    _streamConfig.appName = app.name;
    _streamConfig.serverCert = app.host.serverCert;
    _streamConfig.serverId = app.host.serverId;
    
    DataManager* dataMan = [[DataManager alloc] init];
    TemporarySettings* streamSettings = [dataMan getSettings];
    
    _streamConfig.frameRate = [streamSettings.framerate intValue];
    // Don't stream more FPS than the display can show. The main screen isn't
    // necessarily the one we're on (like with the inner display of iPhone Duo).
    UIScreen* screen = ventana.windowScene.screen ?: [UIScreen mainScreen];
    if (_streamConfig.frameRate > screen.maximumFramesPerSecond) {
        _streamConfig.frameRate = (int)screen.maximumFramesPerSecond;
        Log(LOG_W, @"Clamping FPS to maximum refresh rate: %d", _streamConfig.frameRate);
    }
    
    if (streamSettings.resolutionMode == RESOLUTION_MODE_FULL ||
        streamSettings.resolutionMode == RESOLUTION_MODE_SAFE_AREA) {
        // Match the display we're about to stream on
        CGSize displayResolution = [Utils getDisplayResolutionForWindow:ventana
                                                               safeArea:streamSettings.resolutionMode == RESOLUTION_MODE_SAFE_AREA];
        _streamConfig.width = displayResolution.width;
        _streamConfig.height = displayResolution.height;
        Log(LOG_I, @"Matching display resolution: %dx%d", _streamConfig.width, _streamConfig.height);
    }
    else {
        _streamConfig.height = [streamSettings.height intValue];
        _streamConfig.width = [streamSettings.width intValue];
    }
    
    _streamConfig.bitRate = [streamSettings.bitrate intValue];
    _streamConfig.optimizeGameSettings = streamSettings.optimizeGames;
    _streamConfig.playAudioOnPC = streamSettings.playAudioOnPC;
    _streamConfig.useFramePacing = streamSettings.useFramePacing;
    _streamConfig.swapABXYButtons = streamSettings.swapABXYButtons;
    
    // multiController must be set before calling getConnectedGamepadMask
    _streamConfig.multiController = streamSettings.multiController;
    _streamConfig.gamepadMask = [ControllerSupport getConnectedGamepadMask:_streamConfig];
    
    // Probe for supported channel configurations
    int physicalOutputChannels = (int)[AVAudioSession sharedInstance].maximumOutputNumberOfChannels;
    Log(LOG_I, @"Audio device supports %d channels", physicalOutputChannels);
    
    int numberOfChannels = MIN([streamSettings.audioConfig intValue], physicalOutputChannels);
    Log(LOG_I, @"Selected number of audio channels %d", numberOfChannels);
    if (numberOfChannels >= 8) {
        _streamConfig.audioConfiguration = AUDIO_CONFIGURATION_71_SURROUND;
    }
    else if (numberOfChannels >= 6) {
        _streamConfig.audioConfiguration = AUDIO_CONFIGURATION_51_SURROUND;
    }
    else {
        _streamConfig.audioConfiguration = AUDIO_CONFIGURATION_STEREO;
    }
    
    _streamConfig.serverCodecModeSupport = app.host.serverCodecModeSupport;
    
    switch (streamSettings.preferredCodec) {
        case CODEC_PREF_AV1:
            if (VTIsHardwareDecodeSupported(kCMVideoCodecType_AV1)) {
                _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_AV1_MAIN8;
            }
            // Fall-through
            
        case CODEC_PREF_AUTO:
        case CODEC_PREF_HEVC:
            if (VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC)) {
                _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_H265;
            }
            // Fall-through
            
        case CODEC_PREF_H264:
            _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_H264;
            break;
    }
    
    // HEVC is supported if the user wants it (or it's required by the chosen resolution) and the SoC supports it
    if ((_streamConfig.width > 4096 || _streamConfig.height > 4096 || streamSettings.enableHdr) && VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC)) {
        _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_H265;
        
        // HEVC Main10 is supported if the user wants it and the display supports it
        if (streamSettings.enableHdr && (AVPlayer.availableHDRModes & AVPlayerHDRModeHDR10) != 0) {
            _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_H265_MAIN10;
        }
    }
    
    // Add the AV1 Main10 format if AV1 and HDR are both enabled and supported
    if ((_streamConfig.supportedVideoFormats & VIDEO_FORMAT_MASK_AV1) && streamSettings.enableHdr &&
        VTIsHardwareDecodeSupported(kCMVideoCodecType_AV1) && (AVPlayer.availableHDRModes & AVPlayerHDRModeHDR10) != 0) {
        _streamConfig.supportedVideoFormats |= VIDEO_FORMAT_AV1_MAIN10;
    }
    
    return _streamConfig;
}

@end
