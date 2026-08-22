//
//  enginesound.c
//
#include "enginesound.h"
#include "pd_pointer.h"
#include "rensutils.h"

#define REF_BLIP_HZ 440.0

AudioSample* g_rocketSample = NULL;
SamplePlayer* g_rocketPlayer = NULL;
bool g_rocketPlaying = false;

AudioSample* g_blipSample = NULL;
SamplePlayer* g_blipPlayer = NULL;

void setupEngineSound(void)
{
	g_rocketSample = snd->sample->load("sounds/rocket.wav");
	g_rocketPlayer = snd->sampleplayer->newPlayer();
	snd->sampleplayer->setSample(g_rocketPlayer, g_rocketSample);

	g_blipSample = snd->sample->load("sounds/blip.wav");
	g_blipPlayer = snd->sampleplayer->newPlayer();
	snd->sampleplayer->setSample(g_blipPlayer, g_blipSample);
}

// DIRECT USER PREFERENCE, not a bug fix (session 11, follow-up): the
// continuous rocket/thrust engine hum below was a real, WORKING
// SamplePlayer-based approximation of upstream's original PDSynth
// procedural noise generator (see this game's own README, "PDSynth
// replaced with a real SamplePlayer-based engine-sound module") - it
// played, it looped, it varied pitch/volume with speed, and (once the
// separate "kept playing after a crash" bug just above was fixed) it
// stopped and started at the right moments. Shown the real result running
// in the actual game, the user's own judgment was that the approximation
// itself just doesn't sound good ("i want that audio removed as it sounds
// really bad") - a direct preference call, the same kind of "shown the
// actual tradeoff, the user's real preference differed from what fidelity
// alone would have kept" finding this project has already hit more than
// once (see e.g. games/pdxlander's own thin-line-dashing tradeoff,
// CLAUDE.md). Gutted to a real no-op rather than deleting the whole
// module: `setupEngineSound()`/`stopEngineSound()`/`playRocketSound()`
// (level.c) all still compile and call through cleanly, `g_rocketPlaying`
// simply never becomes true, so stopEngineSound()'s own `if
// (g_rocketPlaying)` guard makes it a no-op automatically - nothing else
// in this game needed to change. `playSelectionBlip()` and every other
// real sound in the game (crash/win/click/launch) are untouched - this is
// specifically about the continuous engine hum, not the whole audio
// system.
void updateEngineSound(float leftVolume, float rightVolume, float speed)
{
}

void stopEngineSound(void)
{
	if (g_rocketPlaying) {
		g_rocketPlaying = false;
		snd->sampleplayer->stop(g_rocketPlayer);
	}
}

void playSelectionBlip(float pitchHz)
{
	float rate = pitchHz / REF_BLIP_HZ;
	snd->sampleplayer->play(g_blipPlayer, 1, rate);
}
