/* *****************************************************************************
*  Playdate_Api_Vircon32: "shim/pd_impl_file.h"                                *
*  --------------------------------------------------------------------------- *
*  Real implementation of playdate_file, scoped by hardware reality           *
*  (CLAUDE.md point 3): Vircon32 has NO filesystem, only ONE fixed-size        *
*  memory-card block (memcard.h: card_read_data/card_write_data, raw          *
*  offset+size, no directories at all).                                       *
*                                                                              *
*  UPGRADED (session 5) from a single-virtual-file shim to a real ON-CARD      *
*  DIRECTORY of up to PD_FILE_MAX_NAMED_FILES independently-named files, each  *
*  in its own fixed PD_FILE_SLOT_SIZE-word slot - open/read/write/seek/tell/   *
*  close/flush/stat/unlink/rename/listfiles all address files BY NAME now,    *
*  not "the one file regardless of what name was asked for". The directory    *
*  itself (name + used-flag + length per slot) is persisted ON the card, so    *
*  names survive across power cycles, not just within one run.                *
*                                                                              *
*  Remaining, permanent limits (flat namespace, no real filesystem exists):    *
*   - Fixed capacity: PD_FILE_MAX_NAMED_FILES files, each capped at            *
*     PD_FILE_SLOT_SIZE words - a save that would need more files or more      *
*     space than that needs the constants raised (and a bigger card region     *
*     budgeted) rather than being a bug to fix in the code.                    *
*   - No real directories - `path` is just a flat name; `mkdir` always fails, *
*     `listfiles`'s `path` argument is ignored (lists every named file that    *
*     exists, there's no hierarchy to filter by).                             *
*   - No file timestamps (`FileStat`'s `m_year`/etc. are always 0).           *
***************************************************************************** */

// *****************************************************************************
    #ifndef PD_IMPL_FILE_H
    #define PD_IMPL_FILE_H

    #include "../include/pd_api.h"
    #include "misc.h"
    #include "string.h"
    #include "memcard.h"
// *****************************************************************************


#define PD_FILE_MAX_NAMED_FILES 8
#define PD_FILE_SLOT_SIZE 1024
#define PD_FILE_NAME_MAXLEN 32

// directory entry, per slot i, at card offset i*PD_FILE_DIR_ENTRY_SIZE:
//   words[0..31]  name (null-terminated within PD_FILE_NAME_MAXLEN words)
//   word[32]      used flag (1/0)
//   word[33]      length (valid word count of this slot's data)
#define PD_FILE_DIR_ENTRY_SIZE (PD_FILE_NAME_MAXLEN + 2)
#define PD_FILE_DIR_SIZE (PD_FILE_MAX_NAMED_FILES * PD_FILE_DIR_ENTRY_SIZE)
#define PD_FILE_DATA_OFFSET PD_FILE_DIR_SIZE

struct SDFile
{
    bool inUse;
    bool forWriting;
    int* buffer; // malloc'd, grows as needed while writing
    int capacity;
    int length;   // valid word count
    int position; // read/write cursor
    int slot;     // which on-card named-file slot this is - -1 until first flush, for a brand new write-mode file
    int[PD_FILE_NAME_MAXLEN] name;
};

SDFile[PD_FILE_MAX_NAMED_FILES] g_pd_filePool; // pool for OPEN handles, independent of on-card slot count

// -----------------------------------------------------------------------------

int pd_impl_file_findSlotByName( int* name )
{
    if( !card_is_connected() ) return -1;

    for( int i = 0; i < PD_FILE_MAX_NAMED_FILES; i++ )
    {
        int[2] meta;
        card_read_data( meta, i * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );
        if( meta[0] == 0 ) continue;

        int[PD_FILE_NAME_MAXLEN] storedName;
        card_read_data( storedName, i * PD_FILE_DIR_ENTRY_SIZE, PD_FILE_NAME_MAXLEN );

        if( strcmp( storedName, name ) == 0 ) return i;
    }

    return -1;
}

int pd_impl_file_findFreeSlot()
{
    for( int i = 0; i < PD_FILE_MAX_NAMED_FILES; i++ )
    {
        int[2] meta;
        card_read_data( meta, i * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );
        if( meta[0] == 0 ) return i;
    }

    return -1;
}

SDFile* pd_impl_file_open( int* name, FileOptions mode )
{
    SDFile* file = NULL;
    for( int i = 0; i < PD_FILE_MAX_NAMED_FILES; i++ )
    {
        if( !g_pd_filePool[i].inUse )
        {
            file = &g_pd_filePool[i];
            break;
        }
    }
    if( file == NULL ) return NULL; // too many files open at once

    file->inUse = true;
    file->position = 0;
    strncpy( file->name, name, PD_FILE_NAME_MAXLEN - 1 );

    bool wantsWrite = (mode & kFileWrite) != 0 || (mode & kFileAppend) != 0;

    if( wantsWrite )
    {
        file->forWriting = true;
        file->capacity = 256;
        file->buffer = (int*)malloc( file->capacity );
        file->length = 0;
        file->slot = pd_impl_file_findSlotByName( name ); // -1 if this name doesn't exist on card yet

        if( (mode & kFileAppend) != 0 && file->slot >= 0 )
        {
            int[2] meta;
            card_read_data( meta, file->slot * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );
            int existingLen = meta[1];
            if( existingLen < 0 || existingLen > PD_FILE_SLOT_SIZE ) existingLen = 0;

            if( existingLen > file->capacity )
            {
                free( file->buffer );
                file->capacity = existingLen;
                file->buffer = (int*)malloc( file->capacity );
            }

            if( existingLen > 0 )
              card_read_data( file->buffer, PD_FILE_DATA_OFFSET + file->slot * PD_FILE_SLOT_SIZE, existingLen );

            file->length = existingLen;
            file->position = existingLen;
        }
    }
    else
    {
        file->forWriting = false;
        file->slot = pd_impl_file_findSlotByName( name );

        if( file->slot < 0 )
        {
            file->inUse = false; // no such file - real open() for read fails
            return NULL;
        }

        int[2] meta;
        card_read_data( meta, file->slot * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );
        int len = meta[1];
        if( len < 0 || len > PD_FILE_SLOT_SIZE ) len = 0;

        file->capacity = len;
        if( file->capacity < 1 ) file->capacity = 1;
        file->buffer = (int*)malloc( file->capacity );
        file->length = len;

        if( len > 0 )
          card_read_data( file->buffer, PD_FILE_DATA_OFFSET + file->slot * PD_FILE_SLOT_SIZE, len );
    }

    return file;
}

int pd_impl_file_write( SDFile* file, void* buf, int len )
{
    if( file == NULL || !file->forWriting || len <= 0 ) return -1;

    while( file->position + len > file->capacity )
    {
        int newCapacity = file->capacity * 2;
        int* newBuffer = (int*)malloc( newCapacity );
        memcpy( newBuffer, file->buffer, file->length );
        free( file->buffer );
        file->buffer = newBuffer;
        file->capacity = newCapacity;
    }

    memcpy( file->buffer + file->position, (int*)buf, len );
    file->position = file->position + len;
    if( file->position > file->length ) file->length = file->position;

    return len;
}

int pd_impl_file_read( SDFile* file, void* buf, int len )
{
    if( file == NULL || file->forWriting ) return -1;

    int remaining = file->length - file->position;
    int toRead = len;
    if( toRead > remaining ) toRead = remaining;
    if( toRead <= 0 ) return 0;

    memcpy( (int*)buf, file->buffer + file->position, toRead );
    file->position = file->position + toRead;
    return toRead;
}

int pd_impl_file_flush( SDFile* file )
{
    if( file == NULL || !file->forWriting ) return -1;
    if( !card_is_connected() ) return -1;

    if( file->slot < 0 )
    {
        file->slot = pd_impl_file_findFreeSlot();
        if( file->slot < 0 ) return -1; // directory full - no room for a new named file

        int[PD_FILE_NAME_MAXLEN] nameBuf;
        for( int i = 0; i < PD_FILE_NAME_MAXLEN; i++ )
          nameBuf[i] = 0;
        strncpy( nameBuf, file->name, PD_FILE_NAME_MAXLEN - 1 );
        card_write_data( nameBuf, file->slot * PD_FILE_DIR_ENTRY_SIZE, PD_FILE_NAME_MAXLEN );

        int[1] usedFlag;
        usedFlag[0] = 1;
        card_write_data( usedFlag, file->slot * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 1 );
    }

    int savedLen = file->length;
    if( savedLen > PD_FILE_SLOT_SIZE ) savedLen = PD_FILE_SLOT_SIZE; // truncate to the slot's fixed capacity

    int[1] lenBuf;
    lenBuf[0] = savedLen;
    card_write_data( lenBuf, file->slot * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN + 1, 1 );

    if( savedLen > 0 )
      card_write_data( file->buffer, PD_FILE_DATA_OFFSET + file->slot * PD_FILE_SLOT_SIZE, savedLen );

    return 0;
}

int pd_impl_file_close( SDFile* file )
{
    if( file == NULL ) return -1;

    if( file->forWriting )
      pd_impl_file_flush( file );

    free( file->buffer );
    file->inUse = false;
    return 0;
}

int pd_impl_file_tell( SDFile* file )
{
    if( file == NULL ) return -1;
    return file->position;
}

int pd_impl_file_seek( SDFile* file, int pos, int whence )
{
    if( file == NULL ) return -1;

    if( whence == SEEK_SET ) file->position = pos;
    else if( whence == SEEK_CUR ) file->position = file->position + pos;
    else if( whence == SEEK_END ) file->position = file->length + pos;

    if( file->position < 0 ) file->position = 0;
    return 0;
}

// -----------------------------------------------------------------------------
//   directory-level operations (now real, backed by the on-card directory)
// -----------------------------------------------------------------------------

int[32] g_pd_file_err = "no filesystem on this platform";

int* pd_impl_file_geterr()
{
    return g_pd_file_err;
}

int pd_impl_file_stat( int* path, FileStat* stat )
{
    if( stat == NULL ) return -1;

    int slotIdx = pd_impl_file_findSlotByName( path );
    if( slotIdx < 0 ) return -1;

    int[2] meta;
    card_read_data( meta, slotIdx * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );

    stat->isdir = 0;
    stat->size = meta[1];
    stat->m_year = 0;
    stat->m_month = 0;
    stat->m_day = 0;
    stat->m_hour = 0;
    stat->m_minute = 0;
    stat->m_second = 0;
    return 0;
}

int pd_impl_file_unlink( int* name, int recursive )
{
    if( !card_is_connected() ) return -1;

    int slotIdx = pd_impl_file_findSlotByName( name );
    if( slotIdx < 0 ) return -1;

    int[1] usedFlag;
    usedFlag[0] = 0;
    card_write_data( usedFlag, slotIdx * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 1 );
    return 0;
}

int pd_impl_file_rename( int* from, int* to )
{
    if( !card_is_connected() ) return -1;

    int slotIdx = pd_impl_file_findSlotByName( from );
    if( slotIdx < 0 ) return -1;
    if( pd_impl_file_findSlotByName( to ) >= 0 ) return -1; // destination name already taken

    int[PD_FILE_NAME_MAXLEN] nameBuf;
    for( int i = 0; i < PD_FILE_NAME_MAXLEN; i++ )
      nameBuf[i] = 0;
    strncpy( nameBuf, to, PD_FILE_NAME_MAXLEN - 1 );
    card_write_data( nameBuf, slotIdx * PD_FILE_DIR_ENTRY_SIZE, PD_FILE_NAME_MAXLEN );
    return 0;
}

// `path` is ignored beyond existing/not (flat namespace, no hierarchy to
// filter by - see file header)
int pd_impl_file_listfiles( int* path, FileListCallback* callback, void* userdata, int showhidden )
{
    if( !card_is_connected() || callback == NULL ) return -1;

    for( int i = 0; i < PD_FILE_MAX_NAMED_FILES; i++ )
    {
        int[2] meta;
        card_read_data( meta, i * PD_FILE_DIR_ENTRY_SIZE + PD_FILE_NAME_MAXLEN, 2 );
        if( meta[0] == 0 ) continue;

        int[PD_FILE_NAME_MAXLEN] nameBuf;
        card_read_data( nameBuf, i * PD_FILE_DIR_ENTRY_SIZE, PD_FILE_NAME_MAXLEN );
        callback( nameBuf, userdata );
    }

    return 0;
}

// no directory concept exists on this platform at all - always fails, not a
// stub to "fill in" (see file header)
int pd_impl_file_mkdir( int* path )
{
    return -1;
}


// -----------------------------------------------------------------------------
//   wiring
// -----------------------------------------------------------------------------

void pd_impl_file_init( PlaydateAPI* api )
{
    api->file->geterr = &pd_impl_file_geterr;

    api->file->listfiles = &pd_impl_file_listfiles;
    api->file->stat = &pd_impl_file_stat;
    api->file->mkdir = &pd_impl_file_mkdir;
    api->file->unlink = &pd_impl_file_unlink;
    api->file->rename = &pd_impl_file_rename;

    api->file->open = &pd_impl_file_open;
    api->file->close = &pd_impl_file_close;
    api->file->read = &pd_impl_file_read;
    api->file->write = &pd_impl_file_write;
    api->file->flush = &pd_impl_file_flush;
    api->file->tell = &pd_impl_file_tell;
    api->file->seek = &pd_impl_file_seek;
}


// *****************************************************************************
    #endif
// *****************************************************************************
