/* *****************************************************************************
*  games/worm/src/Worm.h                                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original Worm.h. Only real change: dropped the `f` suffix     *
*  from every float literal (`1.5f` -> `1.5`, etc.) - this dialect has no     *
*  float-literal suffixes at all (established since the pdxlander port), and  *
*  every one of these macros is only ever used in a float-typed expression    *
*  anyway, so dropping the suffix changes nothing about how the value is      *
*  actually used.                                                            *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef WORM_H
    #define WORM_H

    #define ScaleFactor 1.5
    #define FPSScaleFactor 1.71

    #define ScreenWidth 400
    #define ScreenHeight 240
    #define FPS (int)(60 / FPSScaleFactor)

    #define ObstacleWidth (int)(16 / ScaleFactor)
    #define ObstacleHeight (int)(35 / ScaleFactor)
    #define ObstacleSpaceFromTunnel (int)(10 / ScaleFactor)

    #define PlayerWidthHeight 5
    #define CollectibleWidth (int)(20 / ScaleFactor)
    #define CollectibleHeight (int)(20 / ScaleFactor)
    #define CollectibleSpaceFromTunnel (int)(30 / ScaleFactor)

    #define StartTunnelSpeed 2
    #define StartTunnelPlayableGap (int)(180 / ScaleFactor)
    #define TunnelMinimumPlayableGap (int)(120 / ScaleFactor)
    #define MaxTunnelSpeed 7
    #define OffScreenTunnelSections 3

    #define tunnelSectionWidth 10
    #define tunnelSpacer 16
    #define StartSpeedTarget (int)(50 * 8/tunnelSectionWidth)

    #define ScreenBorderWidth (int)(7 / ScaleFactor)

    #define Gravity (0.15 * FPSScaleFactor)

    #define player_x (int)(250 / ScaleFactor)

    #define MaxGameModes 5

    // names for textures
    #define TextureFullFont 0

    // texture regions for full font texture
    #define FirstRegionFullFont 0

    #define InputDelay 16

    #define maxSeed 101 //99 + 2 specials (0 = random(currenttimemilliseconds, but saves to 0), 1 = random(2, maxseed)

extern PlaydateAPI* pd;
void setPDPtr( PlaydateAPI* p );
int mainLoop( void* ud );
void setupGame( void );
void terminateGame( void );
void registerWormAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
