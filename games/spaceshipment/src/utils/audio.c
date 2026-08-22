//
// audio.c
//
#include "audio.h"
#include "pd_pointer.h"

AudioSample* g_clickSound = NULL;
SamplePlayer* g_clickSoundPlayer = NULL;

void playClickSound(void)
{
	if (g_clickSoundPlayer == NULL) {
		g_clickSound = snd->sample->load("sounds/ui_click.wav");
		g_clickSoundPlayer = snd->sampleplayer->newPlayer();
		snd->sampleplayer->setSample(g_clickSoundPlayer, g_clickSound);
		snd->sampleplayer->setVolume(g_clickSoundPlayer, 0.5, 0.5);
	}

	snd->sampleplayer->play(g_clickSoundPlayer, 1, 1.0);
}

void playSample(SamplePlayer* player, AudioSample* sample)
{
	snd->sampleplayer->setSample(player, sample);
	snd->sampleplayer->play(player, 1, 1.0);
}
