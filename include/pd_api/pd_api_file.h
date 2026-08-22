/* *****************************************************************************
*  Playdate_Api_Vircon32: "pd_api_file.h"                                      *
*  --------------------------------------------------------------------------- *
*  Stub of the real playdate_file subsystem. BREADTH-FIRST STUB PASS - see     *
*  CLAUDE.md and pd_api_sys.h's header comment for the field-typedef pattern.  *
*                                                                              *
*  CLAUDE.md point 3: Vircon32 has NO filesystem at all - only one fixed-size  *
*  memory-card block (memcard.h: card_read_data/card_write_data, raw          *
*  offset+size, no names/directories). The struct shape below is kept ABI-    *
*  complete (every real function exists, right signature) so this compiles     *
*  and nothing is silently missing, but the REAL implementation behind it      *
*  (next phase, not this one) can only ever be a fixed, build-time-known set   *
*  of `embedded` ROM assets for reads plus one fixed-layout memcard region     *
*  for writes - not a general filesystem. `listfiles`/arbitrary dynamic paths  *
*  have no real answer; expect them to always report empty/failure.           *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef PD_API_FILE_H
    #define PD_API_FILE_H

    #include "pd_api_core.h"
// *****************************************************************************


struct SDFile;

typedef int FileOptions;
#define kFileRead     1
#define kFileReadData 2
#define kFileWrite    4
#define kFileAppend   8

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

struct FileStat
{
    int isdir;
    int size;
    int m_year;
    int m_month;
    int m_day;
    int m_hour;
    int m_minute;
    int m_second;
};

// callback signature (must be typedef'd before use, see pd_api_sys.h header comment)
typedef void(int*, void*) FileListCallback;                          // (path, userdata)

typedef int*(void) File_GetErrFunc;

typedef int(int*, FileListCallback*, void*, int) File_ListFilesFunc; // (path, callback, userdata, showhidden)
typedef int(int*, FileStat*) File_StatFunc;
typedef int(int*) File_MkdirFunc;
typedef int(int*, int) File_UnlinkFunc;                              // (name, recursive)
typedef int(int*, int*) File_RenameFunc;                             // (from, to)

typedef SDFile*(int*, FileOptions) File_OpenFunc;
typedef int(SDFile*) File_CloseFunc;
typedef int(SDFile*, void*, int) File_ReadFunc;
typedef int(SDFile*, void*, int) File_WriteFunc;
typedef int(SDFile*) File_FlushFunc;
typedef int(SDFile*) File_TellFunc;
typedef int(SDFile*, int, int) File_SeekFunc;

struct playdate_file
{
    File_GetErrFunc* geterr;

    File_ListFilesFunc* listfiles;
    File_StatFunc* stat;
    File_MkdirFunc* mkdir;
    File_UnlinkFunc* unlink;
    File_RenameFunc* rename;

    File_OpenFunc* open;
    File_CloseFunc* close;
    File_ReadFunc* read;
    File_WriteFunc* write;
    File_FlushFunc* flush;
    File_TellFunc* tell;
    File_SeekFunc* seek;
};


// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
