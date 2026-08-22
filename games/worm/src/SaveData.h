/* *****************************************************************************
*  games/worm/src/SaveData.h                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original SaveData.h. `typedef struct SaveData {...} SaveData;`  *
*  (a tagged struct) -> bare, non-typedef'd tag (VIRCON32_C_DIALECT.md's       *
*  "struct is a definition-only keyword" rule). Otherwise unchanged - the     *
*  real `pd->file->open/read/write/close` calls already match this shim's own *
*  real (named, multi-file) memcard-backed save API 1:1, see                  *
*  shim/pd_impl_file.h.                                                       *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef SAVEDATA_H
    #define SAVEDATA_H

struct SaveData
{
    int[MaxGameModes*maxSeed] highScores;
};

SaveData save;

void LoadSavedData()
{
    for( int i = 0; i < MaxGameModes * maxSeed; i++ )
        save.highScores[i] = 0;
    SDFile* Fp;
    Fp = pd->file->open( "worm.dat", kFileReadData );
    if( Fp )
    {
        pd->file->read( Fp, &save, sizeof( SaveData ) );
        pd->file->close( Fp );
    }
}

void SaveSavedData()
{
    SDFile* Fp;
    Fp = pd->file->open( "worm.dat", kFileWrite );
    if( Fp )
    {
        pd->file->write( Fp, &save, sizeof( SaveData ) );
        pd->file->close( Fp );
    }
}

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
