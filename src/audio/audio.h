// audio.h - sound effects and loops (a thin wrapper around miniaudio).
// The game must run fine WITHOUT sound: if there is no audio device or the files
// are missing, every function below simply does nothing.
#pragma once

// One-shot sounds.
// Slide = a mirror gliding along its rail, TerminalOpen / TerminalWrong = the Level 2 terminal,
// PowerUp = the laser powering on after a correct answer.
enum class Sfx { MirrorClick, DoorSlide, Success, Slide, TerminalOpen, TerminalWrong, PowerUp };

// Starts the audio engine, loads the sounds and starts the ambient loop.
// Safe to call even if audio is not available (it prints one line and carries on).
void audioInit();

// Stops everything and releases the audio device. Safe to call more than once.
void audioShutdown();

// True if sound is actually working.
bool audioAvailable();

// Plays a one-shot sound now.
void audioPlay(Sfx sfx);

// Laser hum loop: on while a level is being played, off otherwise. Calling it every
// frame with the same value is fine (the loop is only started or stopped when the value changes).
void audioSetLaserHum(bool on);
