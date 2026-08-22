/* *****************************************************************************
*  games/sokoban/src/CLevelPackFile.c                                         *
*  --------------------------------------------------------------------------- *
*  Port of the original CLevelPackFile.c. `char`->`int` throughout (strings    *
*  are int-arrays project-wide). `CLevelPackFile_loadFile()` (opened a file    *
*  by NAME and read it before parsing) is DROPPED - every pack is baked into    *
*  the ROM now (leveldata.h), fed directly to `CLevelPackFile_parseText()`     *
*  (unchanged, real parsing logic) via `GameFuncs.c`'s `SelectLevelPack()` -    *
*  see Common.h's own header comment for why dynamic (runtime-added)           *
*  level-pack loading is gone, even though pack BROWSING (among the 19 real,   *
*  baked-in ones) is not.                                                    *
*                                                                              *
*  **`strstr`/`strchr` are hand-rolled here, not from `<string.h>`** -         *
*  confirmed by a real compile error (`identifier "strstr" has not been        *
*  declared`) that Vircon32's real `string.h` simply doesn't provide either     *
*  one (only `strlen`/`strcmp`/`strncmp`/`strcpy`/`strncpy`/`strcat`/          *
*  `strncat`/`itoa`/`ftoa` exist) - confirmed against the real headers at      *
*  `C:\utils\vircon32\DevTools\include\string.h`. Implementations adapted      *
*  from the exact same real, already-shipped, already-working fix in          *
*  `C:\github\sokoban_vircon32\src\CLevelPackFile.h` (a native Vircon32        *
*  Sokoban port solving this identical problem).                             *
***************************************************************************** */

int* strstr(int* haystack, int* needle)
{
    int first = *needle;
    if (!first)
        return haystack;

    while (*haystack)
    {
        if (*haystack == first)
        {
            int* h = haystack + 1;
            int* n = needle + 1;
            while (*n && *h == *n)
            {
                h++;
                n++;
            }
            if (!*n)
                return haystack;
        }
        haystack++;
    }
    return NULL;
}

int* strchr(int* s, int c)
{
    while (*s)
    {
        if (*s == c)
            return s;
        s++;
    }
    return NULL;
}

CLevelPackFile* CLevelPackFile_Create()
{
    CLevelPackFile* Result = (CLevelPackFile*)malloc(sizeof(CLevelPackFile));
    Result->Loaded = false;
    Result->LevelCount = 0;
    memset(Result->author, 0, MAXAUTHORLEN);
    memset(Result->set, 0, MAXSETLEN);
    return Result;
}

void CLevelPackFile_Destroy(CLevelPackFile* LPackFile)
{
    if(LPackFile)
    {
        free(LPackFile);
        LPackFile = NULL;
    }
}

bool CLevelPackFile_parseText(CLevelPackFile *LPackFile, int* text, int maxWidth, int maxHeight, bool MetaOnly)
{
    int[MAXLINELEN] line = "";
    int[MAXLEVELFIELDLEN] levelField = "";
    int[MAXLEVELFIELDDATALEN] levelFieldValue = "";
    int linepos;
    int* pchar = text;
    int* pdoublepoint;
    int* pset;
    int* pauthor;
    int y;
    bool inlevel = false;
    LPackFile->LevelCount = 0;
    memset(LPackFile->author, 0, MAXAUTHORLEN);
    memset(LPackFile->set, 0, MAXSETLEN);
    LevelMeta* levelMeta = &(LPackFile->LevelsMeta)[LPackFile->LevelCount];
    while(*pchar)
    {
        linepos = 0;
        while((*pchar != '\n') && (*pchar != 0))
        {
            if((*pchar != '\r') && (linepos < MAXLINELEN-1))
            {
                if((*pchar >= 'A') && (*pchar <= 'Z'))
                {
                    line[linepos++] = *pchar + 32;
                }
                else
                    line[linepos++] = *pchar;
            }
            pchar++;
        }

        if(*pchar == 0)
            break;

        pchar++;

        line[linepos] = 0;

        if(LPackFile->LevelCount == 0)
        {
            if(!LPackFile->set[0])
            {
                pset = strstr(line, "set:");
                if(pset)
                {
                    pset+= 4;
                    while(*pset == ' ')
                        pset++;
                    strncpy(LPackFile->set, pset, MAXSETLEN-1);
                }
            }

            if(!LPackFile->author[0])
            {
                pauthor = strstr(line, "author:");
                if(pauthor)
                {
                    pauthor+= 7;
                    while(*pauthor == ' ')
                        pauthor++;
                    strncpy(LPackFile->author, pauthor, MAXAUTHORLEN-1);
                }
            }
        }

        //found double point while in a level start a metadata field
        pdoublepoint = strstr(line, ":");
        if(inlevel && pdoublepoint)
        {
            if(levelField[0])
            {
                int* ptmp = levelFieldValue;
                while(*ptmp == ' ')
                    ptmp++;
                if (strcmp(levelField, "title") == 0)
                {
                    strncpy(levelMeta->title, ptmp, MAXTITLELEN-1);
                }
                else
                {
                    if (strcmp(levelField, "author") == 0)
                    {
                        strncpy(levelMeta->author, ptmp, MAXAUTHORLEN-1);
                    }
                    else
                    {
                        if (strcmp(levelField, "comment") == 0)
                        {
                            strncpy(levelMeta->comments, ptmp, MAXCOMMENTLEN-1);
                        }
                    }
                }
            }
            memset(levelFieldValue, 0, MAXLEVELFIELDDATALEN);
            memset(levelField, 0, MAXLEVELFIELDLEN);
            strncpy(levelField, line, pdoublepoint - &line[0]);
            strncpy(levelFieldValue, pdoublepoint +1, MAXLEVELFIELDDATALEN - 1);
            continue;
        }

        //we are in a level but found no empty line and no doublepoint then we are then in a multiline metadata field just append its value
        if(inlevel && linepos && !pdoublepoint && (levelField[0]))
        {
            if(levelFieldValue[0])
                strcat(levelFieldValue, "\n");
            strcat(levelFieldValue, line);
            continue;
        }

        //we are in a level and found a empty line then assume level end
        if(inlevel && !linepos)
        {
            if(levelField[0])
            {
                int* ptmp = levelFieldValue;
                while(*ptmp == ' ')
                    ptmp++;
                if (strcmp(levelField, "title") == 0)
                {
                    strncpy(levelMeta->title, ptmp, MAXTITLELEN-1);
                }
                else
                {
                    if (strcmp(levelField, "author") == 0)
                    {
                        strncpy(levelMeta->author, ptmp, MAXAUTHORLEN-1);
                    }
                    else
                    {
                        if (strcmp(levelField, "comment") == 0)
                        {
                            strncpy(levelMeta->comments, ptmp, MAXCOMMENTLEN-1);
                        }
                    }
                }
            }
            //clear them for if condition above conerning level start
            memset(levelFieldValue, 0, MAXLEVELFIELDDATALEN);
            memset(levelField, 0, MAXLEVELFIELDLEN);
            inlevel = false;
            if((levelMeta->maxx+1 <= maxWidth) &&
                (levelMeta->maxy+1 <= maxHeight))
            {
                LPackFile->LevelCount++;
                //don't exceed limits
                if (LPackFile->LevelCount >= MAXLEVELS)
                    return true;
                levelMeta = &(LPackFile->LevelsMeta)[LPackFile->LevelCount];
            }
            continue;
        }

        //we are not in a level and found a wall and no doublepoint and we are not in a levelfield then assume levelstart
        if (!inlevel && !pdoublepoint && (!levelField[0]))
        {
            if (strchr(line, LPWall))
            {
                if (MetaOnly)
                    return true;
                inlevel=true;
                y = 0;
                levelMeta->minx = NrOfCols;
                levelMeta->miny = NrOfRows;
                levelMeta->maxx = 0;
                levelMeta->maxy = 0;
                memset(levelMeta->author, 0, MAXAUTHORLEN);
                memset(levelMeta->title, 0, MAXTITLELEN);
                memset(levelMeta->comments, 0, MAXCOMMENTLEN);
                levelMeta->parts = 0;
            }
        }

        //we are in level and not in a level meta field
        if(inlevel && (!levelField[0]))
        {
            for(int x = 0; x < linepos; x++)
            {
                if (line[x] == LPFloor)
                    continue;
                //DON'T EXCEED MAX ITEMCOUNT!
                if(levelMeta->parts+2 >= MAXITEMCOUNT)
                {
                    levelMeta->maxx = 1000;
                    break;
                }
                LevelPart* levelPart = &(LPackFile->Levels[LPackFile->LevelCount][LPackFile->LevelsMeta[LPackFile->LevelCount].parts]);

                switch(line[x])
                {
                    case LPWall:
                        if(x < levelMeta->minx)
                            levelMeta->minx = x;
                        if(x > levelMeta->maxx)
                            levelMeta->maxx = x;
                        if(y < levelMeta->miny)
                            levelMeta->miny = y;
                        if(y > levelMeta->maxy)
                            levelMeta->maxy = y;
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDWall;
                        levelMeta->parts++;
                        break;
                    case LPBox:
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDBox;
                        levelMeta->parts++;
                        break;
                    case LPBoxOnSpot:
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDSpot;
                        levelMeta->parts++;

                        levelPart = &LPackFile->Levels[LPackFile->LevelCount][levelMeta->parts];

                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDBox;
                        levelMeta->parts++;
                        break;
                    case LPSpot:
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDSpot;
                        levelMeta->parts++;
                        break;
                    case LPPlayerOnSpot:
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDSpot;
                        levelMeta->parts++;

                        levelPart = &LPackFile->Levels[LPackFile->LevelCount][levelMeta->parts];

                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDPlayer;
                        levelMeta->parts++;
                        break;
                    case LPPlayer:
                        levelPart->x = x;
                        levelPart->y = y;
                        levelPart->id = IDPlayer;
                        levelMeta->parts++;
                        break;
                }
            }
            y++;
        }
    }
    return LPackFile->LevelCount > 0;
}
