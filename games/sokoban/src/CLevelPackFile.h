/* *****************************************************************************
*  games/sokoban/src/CLevelPackFile.h                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original CLevelPackFile.h. `MAXLEVELS` reduced from 2250 to     *
*  700 - the largest of the 18 baked-in packs (`696`, see leveldata.h) has     *
*  694 levels; 2250 was sized for arbitrary user-installed packs this         *
*  platform can no longer load at all (see Common.h's own header comment).    *
*  `Levels[MAXLEVELS][MAXITEMCOUNT]` is still the single largest allocation    *
*  in this whole project (~988,700 words, ~3.95MB of Vircon32's 16MB total     *
*  RAM / ~2MWord malloc heap per VIRCON32_C_DIALECT.md section 3) - a real,    *
*  deliberate cost accepted for real level data, not an oversight; nothing     *
*  else in this game allocates anywhere close to as much. Dropped the         *
*  redundant `typedef struct X X;` lines (this dialect's own "struct is a     *
*  definition-only keyword" rule, established since pdxlander - the bare tag   *
*  is directly usable as a type once defined, no typedef needed) and          *
*  `CLevelPackFile_loadFile()`'s prototype (file-based loading - dropped       *
*  along with dynamic level-pack support, see CLevelPackFile.c).              *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef CLEVELPACKFILE_H
    #define CLEVELPACKFILE_H

    #define MAXLEVELS 700
    #define MAXITEMCOUNT (NrOfCols*NrOfRows) + 2

    #define MAXCOMMENTLEN 150
    #define MAXSETLEN 50
    #define MAXAUTHORLEN 75
    #define MAXTITLELEN 50
    #define MAXLEVELFIELDDATALEN 2000
    #define MAXLEVELFIELDLEN 100
    #define MAXLINELEN 500

    #define LPWall 35          //'#'
    #define LPSpot 46          //'.'
    #define LPPlayer 64        //'@'
    #define LPBox 36           //'$'
    #define LPPlayerOnSpot 43  //'+'
    #define LPBoxOnSpot 42     //'*'
    #define LPFloor 32         //' '

struct LevelPart
{
    int id;
    int x;
    int y;
};

struct LevelMeta
{
    int minx;
    int miny;
    int maxx;
    int maxy;
    int parts;
    int[MAXAUTHORLEN] author;
    int[MAXCOMMENTLEN] comments;
    int[MAXTITLELEN] title;
};

struct CLevelPackFile
{
    LevelPart[MAXLEVELS][MAXITEMCOUNT] Levels;
    LevelMeta[MAXLEVELS] LevelsMeta;
    int[MAXAUTHORLEN] author;
    int[MAXSETLEN] set;
    int LevelCount;
    bool Loaded;
};

CLevelPackFile* CLevelPackFile_Create( void );
void CLevelPackFile_Destroy( CLevelPackFile* LevelPackFile );
bool CLevelPackFile_parseText( CLevelPackFile* LevelPackFile, int* text, int maxWidth, int maxHeight, bool MetaOnly );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
