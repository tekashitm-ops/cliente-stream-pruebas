/* Métodos de la pantalla de juego original que no están en su cabecera. Solo se declaran: si el original
 * les cambiara el nombre, esto compilaría igual y dejaría de funcionar; lo vigila tests/test_menu.py. */
#import "StreamFrameViewController.h"

@interface StreamFrameViewController (LPMenuOriginal)
- (void)returnToMainFrame;
- (void)updateOverlayText:(NSString *)text;
- (void)edgeSwiped:(UIScreenEdgePanGestureRecognizer *)gesture;
@end
