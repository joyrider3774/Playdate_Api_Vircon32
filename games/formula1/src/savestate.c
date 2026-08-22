/* *****************************************************************************
*  games/formula1/src/savestate.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original savestate.c, using the exact same conversion this     *
*  project already proved out for `games/waternet/src/savestate.c` (an       *
*  almost byte-for-byte identical upstream design - saveTime/header/check    *
*  encrypted-XOR + `pd->file` read/write/close/flush) - see that file's own   *
*  header comment for the same reasoning, repeated here for this game's own  *
*  (smaller) field set:                                                      *
*                                                                              *
*   - `unsigned int encrypt(unsigned int filepos, unsigned int time, void*    *
*     data, unsigned int size, bool returnOriginalPos)` -> plain `int`        *
*     params/return (`unsigned` isn't a keyword on this platform at all -     *
*     VIRCON32_C_DIALECT.md SS2).                                              *
*   - `const unsigned char key[keySize] = {...}` -> `const int[keySize] key   *
*     = {...}` (array-declarator order; no byte type exists here, every      *
*     array element is already a full word).                                 *
*   - `*((unsigned char*)(data)+i) ^= key[...]` -> `*((int*)(data)+i) ^=      *
*     key[...]` - this is NOT a workaround, it's the SAME idiom upstream      *
*     used, just with the byte-pointer cast swapped for a word-pointer cast:  *
*     pointer arithmetic already steps by whole words on this platform, so    *
*     `(int*)(data)+i` walks exactly one `int` (= one `sizeof()` unit) per    *
*     step, and every field this function is ever called on (`saveTime`,     *
*     `header`, `check`, `hiScore`) is already word-sized, so the XOR         *
*     "encryption" is now genuinely per-word instead of per-byte - a          *
*     harmless behavior change since this cipher has no cross-platform        *
*     compatibility requirement (it only ever reads back what THIS shim's     *
*     own `pd->file` wrote, to Vircon32's own separate memory-card format,    *
*     never anything from a real Playdate device).                            *
*   - `char header[16];` -> `char[16] header;` (array-declarator order;       *
*     `char` itself is accepted as a plain `int` alias on this compiler       *
*     version - VIRCON32_C_DIALECT.md SS2 - so this line needed no other       *
*     change).                                                                *
*   - Dropped the `#ifndef _WIN32` guard around `pd->file->flush()` - that    *
*     macro is never defined on this platform anyway, so the guard was       *
*     always a no-op here; simplified to an unconditional flush, matching     *
*     `games/rubido/src/pd_helperfuncs.c`'s own identical simplification.     *
*   - No `%s`/`%u` format-string calls anywhere in this file to begin with    *
*     (every `pd->system->error(...)`/`logToConsole(...)` call here already   *
*     took either a fixed string or a single dynamic string straight from     *
*     `pd->file->geterr()`) - so, unlike most other ports, this file needed   *
*     ZERO `formatString`/variadic-logging rewrites.                          *
***************************************************************************** */
#include "string.h"
#include "commonvars.h"

char[16] header;
int check;
int saveTime;
int hiScore;
int valid;

int encrypt(int filepos, int time, void* data, int size, bool returnOriginalPos)
{
    #define keySize 21
    const int[keySize] key = { 0x58, 0x030, 0x49, 0x53, 0x67, 0x68, 0x68, 0x41, 0x4E, 0x36, 0x78, 0x69, 0x75, 0x33, 0x70, 0x58, 0x42, 0x78, 0x76, 0x46, 0x5C };
    for (int i = 0; i < size; i++)
    {
        *((int*)(data)+i) ^= key[(filepos + i + time) % keySize];
    }

    if (returnOriginalPos)
    {
        return filepos;
    }
    else
    {
        return filepos + size;
    }
}

void loadSaveState(void)
{
    SDFile* saveStateFile = pd->file->open("savestate.srm", kFileReadData);
    //does not exist
    if (saveStateFile == NULL)
        return;

    int ret = pd->file->read(saveStateFile, &saveTime, sizeof(saveTime));
    if (ret == -1)
    {
        valid = 0;
        pd->system->error("Error reading header from savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    encrypt(0, 0, &saveTime, sizeof(saveTime), false);

    ret = pd->file->read(saveStateFile, header, sizeof(header));
    if (ret == -1)
    {
        valid = 0;
        pd->system->error("Error reading header from savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    int pos = encrypt(0, saveTime, header, sizeof(header), false);

    ret = pd->file->read(saveStateFile, &check, sizeof(check));
    if (ret == -1)
    {
        valid = 0;
        pd->system->error("Error reading hiscore from savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    pos = encrypt(pos, saveTime, &check, sizeof(check), false);

    ret = pd->file->read(saveStateFile, &hiScore, sizeof(hiScore));
    if (ret == -1)
    {
        valid = 0;
        pd->system->error("Error reading hiscore from savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    pos = encrypt(pos, saveTime, &hiScore, sizeof(hiScore), false);

    ret = pd->file->close(saveStateFile);
    if (ret == -1)
    {
        valid = 0;
        pd->system->error("Error closing savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
}

void saveSaveState(void)
{

    valid = 1;
    check = (hiScore % 97);

    SDFile* saveStateFile = pd->file->open("savestate.srm", kFileWrite);
    if (saveStateFile == NULL)
    {
        pd->system->error("Couldn't open savestate file for writing!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }

    saveTime = pd->system->getCurrentTimeMilliseconds();

    encrypt(0, 0, &saveTime, sizeof(saveTime), true);
    int ret = pd->file->write(saveStateFile, &saveTime, sizeof(saveTime));
    if (ret == -1)
    {
        encrypt(0, 0, &saveTime, sizeof(saveTime), true);
        pd->system->error("Error writing header to savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    encrypt(0, 0, &saveTime, sizeof(saveTime), true);

    int pos = encrypt(0, saveTime, header, sizeof(header), true);
    ret = pd->file->write(saveStateFile, header, sizeof(header));
    if (ret == -1)
    {

        pos = encrypt(0, saveTime, header, sizeof(header), false);
        pd->system->error("Error writing header to savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    pos = encrypt(0, saveTime, header, sizeof(header), false);

    pos = encrypt(pos, saveTime, &check, sizeof(check), true);
    ret = pd->file->write(saveStateFile, &check, sizeof(check));
    if (ret == -1)
    {

        pos = encrypt(pos, saveTime, &check, sizeof(check), false);
        pd->system->error("Error writing header to savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    pos = encrypt(pos, saveTime, &check, sizeof(check), false);

    pos = encrypt(pos, saveTime, &hiScore, sizeof(hiScore), true);
    ret = pd->file->write(saveStateFile, &hiScore, sizeof(hiScore));
    if (ret == -1)
    {
        pos = encrypt(pos, saveTime, &hiScore, sizeof(hiScore), false);
        pd->system->error("Error writing hiScore to savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
    pos = encrypt(pos, saveTime, &hiScore, sizeof(hiScore), false);

    ret = pd->file->flush(saveStateFile);
    if (ret == -1)
    {
        pd->system->error("Error flushing savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }

    ret = pd->file->close(saveStateFile);
    if (ret == -1)
    {
        pd->system->error("Error closing savesate file!");
        pd->system->logToConsole(pd->file->geterr());
        return;
    }
}

void validateSaveState(void)
{
    if ((hiScore % 97) != check)
    {
        hiScore = 0;
        valid = 0;
    }

    if ((strcmp(header, "formula1_001") != 0) || !valid)
    {
        valid = 0;
        strcpy(header, "formula1_001");
    }

    if (!valid)
    {
        saveSaveState();
    }
}

void initSaveState(void)
{
    valid = 1;
    hiScore = 0;
    check = 1;
    loadSaveState();
    validateSaveState();
}

int getHiScore(void)
{
    return hiScore;
}

void setHiScore(int value)
{
    hiScore = value;
    saveSaveState();
}
