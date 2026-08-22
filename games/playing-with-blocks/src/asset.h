/* *****************************************************************************
*  games/playing-with-blocks/src/asset.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original src/asset.h. `const char*` -> `int*` throughout       *
*  (strings are plain int-arrays on this platform, and `const` is dropped     *
*  project-wide - matches every other port's own asset.h-equivalent).         *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef ASSET_H
    #define ASSET_H

// Load an image file into a Bitmap reference
LCDBitmap* assetLoadBitmap( int* path );

// Load a font file into a Font reference
LCDFont* assetLoadFont( int* path );

// Load an audio file into an AudioSample reference
AudioSample* assetLoadSample( int* path );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
