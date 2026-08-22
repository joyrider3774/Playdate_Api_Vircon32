/* *****************************************************************************
*  games/blockdude/src/Pd_helperfuncs.h                                       *
*  --------------------------------------------------------------------------- *
*  Port of the original pd_helperfuncs.h, trimmed to just the three asset-load *
*  wrappers actually still needed. `DrawBitmapSrcRec`/`DrawBitmapScaledSrcRec`  *
*  are dropped - both real call sites were level-editor-only (LevelBitmap      *
*  cropping and the "create pack" name-entry screen, both cut - see            *
*  README's "Scope" section), and this shim's `pushContext` target doesn't     *
*  support `drawBitmap` of a ROM-texture source anyway (the same class of      *
*  limitation `games/rubido`/`games/sokoban` already hit and fixed by          *
*  registering real `LCDBitmapTable`s instead - not needed here since this     *
*  game's own `CWorldPart_Draw` already used `getTableBitmap` from the start). *
*  `logPower` (battery-monitoring telemetry) is dropped - `BatteryMonitoring`  *
*  is compile-time `false` upstream too, dead code even in the real game.      *
***************************************************************************** */

#ifndef PD_HELPERFUNCS_H
#define PD_HELPERFUNCS_H

LCDFont* loadFontAtPath(int* path);
LCDBitmap* loadImageAtPath(int* path);
LCDBitmapTable* loadBitmapTableAtPath(int* path);

#endif
