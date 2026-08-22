#include "sound.h"

PlaydateAPI* g_ycgb_snd_pd = NULL;

bool m_sfxOn = true;
bool m_musicOn = true;

FilePlayer*[2] m_music;
int m_playing = 0;

SamplePlayer* m_samplePlayer;
SamplePlayer* m_loopPlayer;
SamplePlayer* m_footPlayer;
SamplePlayer* m_targetPlayer;
SamplePlayer* m_fallPlayer;
SamplePlayer* m_boomPlayer;
SamplePlayer* m_clackPlayer;
SamplePlayer* m_bellPlayer;
SamplePlayer* m_noPlayer;
SamplePlayer* m_firePlayer;

AudioSample* m_fireSample;
AudioSample* m_chestSample;
AudioSample* m_looseSample;
AudioSample* m_winSample;
AudioSample* m_sawSample;
AudioSample*[3] m_dark;
AudioSample*[4] m_foot;
AudioSample* m_beep;
AudioSample* m_fall;
AudioSample* m_click;
AudioSample* m_debuf;
AudioSample* m_buf;
AudioSample* m_reminder;
AudioSample* m_boom;
AudioSample* m_password;
AudioSample* m_fuse;
AudioSample* m_hit;
AudioSample* m_stairsAudio;
AudioSample* m_targetSound;
AudioSample* m_clackSound;
AudioSample* m_bellSound;
AudioSample* m_noSound;

void music(bool _onoff) {
  m_musicOn = _onoff;
  if (m_musicOn) {
    int _t = 0;
    if (m_dungeon.m_level == 2) _t = 1;
    updateMusic( _t );
  } else {
    if (g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[0])) g_ycgb_snd_pd->sound->fileplayer->stop(m_music[0]);
    if (g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[1])) g_ycgb_snd_pd->sound->fileplayer->stop(m_music[1]);
  }
}

void sfx(bool _onoff) {
  m_sfxOn = _onoff;
  if (!m_sfxOn) {
    stopSounds();
  }
}

void stopSounds(void) {
  sawSound(false);
  fuseSound(false);
  g_ycgb_snd_pd->sound->sampleplayer->setVolume(m_loopPlayer, 1.0, 1.0);
}

void initSound(PlaydateAPI* _pd) {
  g_ycgb_snd_pd = _pd;

  for (int i=0; i<2; ++i) m_music[i] = _pd->sound->fileplayer->newPlayer();
  int result = _pd->sound->fileplayer->loadIntoPlayer(m_music[0], "sounds/8bitDungeonLevel");
  result = result & _pd->sound->fileplayer->loadIntoPlayer(m_music[1], "sounds/8bitDungeonBoss");
  if (m_sfxOn) _pd->sound->fileplayer->play(m_music[0], 0);
  m_playing = 0;

  m_samplePlayer = _pd->sound->sampleplayer->newPlayer();
  m_loopPlayer = _pd->sound->sampleplayer->newPlayer();
  m_footPlayer = _pd->sound->sampleplayer->newPlayer();
  m_targetPlayer = _pd->sound->sampleplayer->newPlayer();
  m_boomPlayer = _pd->sound->sampleplayer->newPlayer();
  m_fallPlayer = _pd->sound->sampleplayer->newPlayer();
  m_clackPlayer = _pd->sound->sampleplayer->newPlayer();
  m_bellPlayer = _pd->sound->sampleplayer->newPlayer();
  m_noPlayer = _pd->sound->sampleplayer->newPlayer();
  m_firePlayer = _pd->sound->sampleplayer->newPlayer();

  m_fireSample = _pd->sound->sample->load("sounds/explosion02");
  m_chestSample = _pd->sound->sample->load("sounds/open01");
  m_looseSample = _pd->sound->sample->load("sounds/jinglelose01");
  m_winSample = _pd->sound->sample->load("sounds/jinglewin01");
  m_dark[2] = _pd->sound->sample->load("sounds/jump00");
  m_dark[1] = _pd->sound->sample->load("sounds/jump03");
  m_dark[0] = _pd->sound->sample->load("sounds/jump01");
  m_fall = _pd->sound->sample->load("sounds/jump03mod");
  m_beep = _pd->sound->sample->load("sounds/menunavigate00");
  m_click = _pd->sound->sample->load("sounds/menunavigate02");
  m_debuf = _pd->sound->sample->load("sounds/herodeath00");
  m_buf = _pd->sound->sample->load("sounds/pickup03");
  m_reminder = _pd->sound->sample->load("sounds/pickup02");
  m_boom = _pd->sound->sample->load("sounds/explosion03");
  m_password = _pd->sound->sample->load("sounds/password");
  m_hit = _pd->sound->sample->load("sounds/hit02");
  m_fuse = _pd->sound->sample->load("sounds/fuse");
  m_sawSample = _pd->sound->sample->load("sounds/buzzsaw");
  m_stairsAudio = _pd->sound->sample->load("sounds/walkdownstairs");
  m_targetSound = _pd->sound->sample->load("sounds/collectpoint02");
  m_clackSound = _pd->sound->sample->load("sounds/menunavigate03");
  m_bellSound = _pd->sound->sample->load("sounds/bell");
  m_noSound = _pd->sound->sample->load("sounds/no");

  m_foot[0] = _pd->sound->sample->load("sounds/footstep1");
  m_foot[1] = _pd->sound->sample->load("sounds/footstep2");
  m_foot[2] = _pd->sound->sample->load("sounds/footstep3");
  m_foot[3] = _pd->sound->sample->load("sounds/footstep4");

  _pd->sound->sampleplayer->setSample(m_targetPlayer, m_targetSound);
  _pd->sound->sampleplayer->setSample(m_boomPlayer, m_boom);
  _pd->sound->sampleplayer->setSample(m_fallPlayer, m_fall);
  _pd->sound->sampleplayer->setSample(m_clackPlayer, m_clackSound);
  _pd->sound->sampleplayer->setSample(m_bellPlayer, m_bellSound);
  _pd->sound->sampleplayer->setSample(m_noPlayer, m_noSound);
  _pd->sound->sampleplayer->setSample(m_firePlayer, m_fireSample);
}

void updateMusic(int _status) {
  if (!m_musicOn) return;

  if (_status == 0) {
    if (g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[1])) g_ycgb_snd_pd->sound->fileplayer->stop(m_music[1]);
    if (!g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[0])) g_ycgb_snd_pd->sound->fileplayer->play(m_music[0], 0);
  } else if (_status == 1) {
    if (g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[0]))  g_ycgb_snd_pd->sound->fileplayer->stop(m_music[0]);
    if (!g_ycgb_snd_pd->sound->fileplayer->isPlaying(m_music[1])) g_ycgb_snd_pd->sound->fileplayer->play(m_music[1], 0);
  }
}


void deinitSound() {
}

void noSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->play(m_noPlayer, 1, 1.0);
}

void fireSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->play(m_firePlayer, 1, 1.0);
}

void chestSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_chestSample);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void looseSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_looseSample);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void winSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_winSample);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void footSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_footPlayer, m_foot[rand() % 4]);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_footPlayer, 1, 1.0);
}

void stairsSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_stairsAudio);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void hitSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_hit);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void sawSound(bool _start) {
  if (_start && m_sfxOn) {
    g_ycgb_snd_pd->sound->sampleplayer->setSample(m_loopPlayer, m_sawSample);
    g_ycgb_snd_pd->sound->sampleplayer->play(m_loopPlayer, 0, 1.0);
  } else {
    g_ycgb_snd_pd->sound->sampleplayer->stop(m_loopPlayer);
  }
}

void sawVolume(float _v) {
  if (_v > 1.0) _v = 1.0;
  if (_v < 0.0) _v = 0.0;
  g_ycgb_snd_pd->sound->sampleplayer->setVolume(m_loopPlayer, _v, _v);
}

void darkSound(int _n) {
  if (!m_sfxOn) return;
  if (_n > 2) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_dark[_n]);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void beepSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_beep);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void clickSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_click);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void debufSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_debuf);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void bufSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_buf);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void reminderSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_reminder);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void boomSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->play(m_boomPlayer, 1, 1.0);
}

void fallSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->play(m_fallPlayer, 1, 1.0);
}

void passwordSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->setSample(m_samplePlayer, m_password);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_samplePlayer, 1, 1.0);
}

void fuseSound(bool _start) {
  if (_start && m_sfxOn) {
    g_ycgb_snd_pd->sound->sampleplayer->setSample(m_loopPlayer, m_fuse);
    g_ycgb_snd_pd->sound->sampleplayer->play(m_loopPlayer, 0, 1.0);
    g_ycgb_snd_pd->sound->sampleplayer->setVolume(m_loopPlayer, 1.0, 1.0);
  } else {
    g_ycgb_snd_pd->sound->sampleplayer->stop(m_loopPlayer);
  }
}

void targetSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->stop(m_targetPlayer);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_targetPlayer, 1, 1.0);
}

void clackSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->stop(m_clackPlayer);
  g_ycgb_snd_pd->sound->sampleplayer->play(m_clackPlayer, 1, 1.0);
}

void bellSound() {
  if (!m_sfxOn) return;
  g_ycgb_snd_pd->sound->sampleplayer->play(m_bellPlayer, 1, 1.0);
}
