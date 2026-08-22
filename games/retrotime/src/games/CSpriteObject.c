/* *****************************************************************************
*  games/retrotime/src/games/CSpriteObject.c                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original CSpriteObject.c - unchanged except for zero-          *
*  initializing the new `bgBandVisible` field (see CSpriteObject.h's own      *
*  header comment).                                                           *
***************************************************************************** */

void Initialize_CSpriteObject( CSpriteObject* SpriteObject )
{
	SpriteObject->alive = false;
	SpriteObject->vel.x = 0;
	SpriteObject->vel.y = 0;
	SpriteObject->pos.x = 0;
	SpriteObject->pos.y = 0;
	SpriteObject->tz.x = 0;
	SpriteObject->tz.y = 0;
	SpriteObject->spr = NULL;
	SpriteObject->healthpoints = 0;
	SpriteObject->freeze = 0;
	SpriteObject->state = 0;
	SpriteObject->stateticks = 0;
	SpriteObject->rowtype = 0;
	SpriteObject->id = 0;
	SpriteObject->force = 0.0;
	SpriteObject->speed = 0.0;
	SpriteObject->curforce = 0.0;
	SpriteObject->floory = 0;
	SpriteObject->jumpdown = 0;
	SpriteObject->group = 0;
	SpriteObject->row = 0;
	SpriteObject->bgBandVisible = false;
}
