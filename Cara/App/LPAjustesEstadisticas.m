#import "LPAjustesEstadisticas.h"
#import "LPDemo.h"

#import "DataManager.h"

static BOOL LPEnDemo;

@implementation LPAjustesEstadisticas

+ (BOOL)activasCon:(id<LPPuente>)puente {
    if ([puente isKindOfClass:[LPDemo class]]) {
        return LPEnDemo;
    }
    return [[[DataManager alloc] init] getSettings].statsOverlay;
}

/* El motor solo sabe guardarlo todo junto: lo demás se deja como estaba. */
+ (void)poner:(BOOL)activas con:(id<LPPuente>)puente {
    if ([puente isKindOfClass:[LPDemo class]]) {
        LPEnDemo = activas;
        return;
    }
    DataManager *datos = [[DataManager alloc] init];
    TemporarySettings *antes = [datos getSettings];
    [datos saveSettingsWithBitrate:[antes.bitrate integerValue]
                         framerate:[antes.framerate integerValue]
                            height:[antes.height integerValue]
                             width:[antes.width integerValue]
                    resolutionMode:antes.resolutionMode
                       audioConfig:[antes.audioConfig integerValue]
                  onscreenControls:[antes.onscreenControls integerValue]
                     optimizeGames:antes.optimizeGames
                   multiController:antes.multiController
                   swapABXYButtons:antes.swapABXYButtons
                         audioOnPC:antes.playAudioOnPC
                    preferredCodec:antes.preferredCodec
                    useFramePacing:antes.useFramePacing
                         enableHdr:antes.enableHdr
                 absoluteTouchMode:antes.absoluteTouchMode
                      statsOverlay:activas
                  videoScalingMode:antes.videoScalingMode];
}

@end
