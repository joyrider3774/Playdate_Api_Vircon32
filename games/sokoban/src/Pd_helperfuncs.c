/* *****************************************************************************
*  games/sokoban/src/Pd_helperfuncs.c                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original Pd_helperfuncs.c, trimmed to match the slimmed-down    *
*  Pd_helperfuncs.h (see that file's own header comment for what was dropped   *
*  and why - every drop is dead code, confirmed by grep, not something this    *
*  port's cuts orphaned).                                                     *
*                                                                              *
*  `drawTextColor()` is dead code upstream too (never called anywhere in this  *
*  game), so unlike games/worm/znax (which needed a real behavior-preserving   *
*  rewrite for real call sites), this one is just simplified straight to a     *
*  plain `drawText()` call - same reasoning as those ports (this shim's        *
*  `pushContext` target doesn't support `drawText` at all, so the original     *
*  mask-compositing trick would draw nothing anyway), just with nothing        *
*  actually depending on the result.                                         *
***************************************************************************** */

PlaydateAPI* pd;

void drawText(LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y)
{
    pd->graphics->setFont(font);
    pd->graphics->drawText(text, len, encoding, x, y);
}

void drawTextColor(bool IgnoreBitmapContext, LCDBitmap* BitmapContext, LCDFont* font, int* text, int len, PDStringEncoding encoding, int x, int y, LCDColor color, bool inverted)
{
    pd->graphics->setFont(font);
    pd->graphics->drawText(text, len, encoding, x, y);
}

LCDBitmap* loadImageAtPath(int* path)
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath(int* path)
{
    int* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable(path, &outErr);
    return table;
}

LCDFont* loadFontAtPath(int* path)
{
    int* outErr = NULL;
    LCDFont* fnt = pd->graphics->loadFont(path, &outErr);
    return fnt;
}

bool FileExists(int* Path, bool datapath)
{
    bool result = false;
    FileOptions mode = kFileRead;
    if (datapath)
        mode = kFileReadData;
    SDFile* File = pd->file->open(Path, mode);
    if (File)
    {
        result = true;
        pd->file->close(File);
    }

    return result;
}

void setPDPtr(PlaydateAPI* p)
{
    pd = p;
}
