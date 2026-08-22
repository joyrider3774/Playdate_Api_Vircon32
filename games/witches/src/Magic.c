// Magic.c - 魔法
//

// 内部関数
//
void MagicUnload(Magic* magic);
void MagicDraw(Magic* magic);
void MagicShot(Magic* magic);
void MagicCalcRect(Magic* magic);

// 内部変数
//
int*[6] magicAnimationNames = {
    "Idle0", "Idle1", "Idle2", "Idle3", "Idle4", "Idle5",
};


// 魔法を初期化する
//
void MagicInitialize(void)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (sizeof (Magic) > kActorBlockSize) {
        playdate->system->error("magic actor size is over.");
    }
}

// 魔法を読み込む
//
void MagicLoad(float x, float y, float angle)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    Magic* magic = (Magic*)ActorLoad((ActorFunction*)&MagicShot, kGamePriorityMagic);
    if (magic == NULL) {
        playdate->system->error("magic actor is not loaded.");
    }

    ActorSetUnload(&magic->actor, (ActorFunction*)&MagicUnload);
    ActorSetTag(&magic->actor, kGameTagMagic);

    magic->position.x = x;
    magic->position.y = y;

    magic->vector.x = (float)kMagicSpeed * sin(angle);
    magic->vector.y = (float)-kMagicSpeed * cos(angle);

    magic->rotation = (float)IocsGetRandomRange(NULL, 0, 359);

    MagicCalcRect(magic);
}

// 魔法を解放する
//
void MagicUnload(Magic* magic)
{
}

// 魔法を描画する
//
void MagicDraw(Magic* magic)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    AsepriteDrawRotatedSpriteAnimation(&magic->animation, (int)magic->position.x, (int)magic->position.y, magic->rotation, 0.5, 0.5, 1.0, 1.0, kDrawModeXOR);
}

// 魔法が飛ぶ
//
void MagicShot(Magic* magic)
{
    PlaydateAPI* playdate = IocsGetPlaydate();
    if (playdate == NULL) {
        return;
    }

    if (magic->actor.state == 0) {
        AsepriteStartSpriteAnimation(&magic->animation, "magic", magicAnimationNames[IocsGetRandomRange(NULL, 0, 5)], true);
        ++magic->actor.state;
    }

    bool unload = false;

    for (int cycle = 0; cycle < kMagicCycle; cycle++) {
        magic->position.x += magic->vector.x;
        magic->position.y += magic->vector.y;
        if (BackIsDarkThenLight((int)magic->position.x, (int)magic->position.y)) {
            unload = true;
        }
    }
    if (magic->position.x <= (float)kMagicRangeLeft || magic->position.x >= (float)kMagicRangeRight || magic->position.y <= (float)kMagicRangeTop || magic->position.y >= (float)kMagicRangeBottom) {
        unload = true;
    }
    if (unload) {
        ActorUnload(&magic->actor);
        return;
    }

    MagicCalcRect(magic);

    AsepriteUpdateSpriteAnimation(&magic->animation);

    ActorSetDraw(&magic->actor, (ActorFunction*)&MagicDraw, kGameOrderMagic);
}

// 矩形を計算する
//
void MagicCalcRect(Magic* magic)
{
    magic->rect.left = (int)magic->position.x + kMagicRectLeft;
    magic->rect.top = (int)magic->position.y + kMagicRectTop;
    magic->rect.right = (int)magic->position.x + kMagicRectRight;
    magic->rect.bottom = (int)magic->position.y + kMagicRectBottom;
}
