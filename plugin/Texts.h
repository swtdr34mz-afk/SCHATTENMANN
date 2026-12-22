/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "GAIN", u8"How much the band lifts or lowers the note." },
    { "HARMONIC", u8"What it follows: the fundamental, or its 2nd to 6th harmonic." },
    { "WIDTH", u8"The width of the band in octaves." },
    { "SENSE", u8"How sure it must be. Left: only clear notes. Right: takes a chance." },
    { "RANGE", u8"Where it looks for the note: BASS, MID, HIGH or ALL." },
    { "ATTACK", u8"How fast the band comes in on a new note." },
    { "RELEASE", u8"How slowly it leaves when the note is gone." },
    { "SOURCE", u8"AUDIO: it hears the note. MIDI: it takes it from the keys, exact and at once." },
    { "MIX", u8"Dry to wet." },
    { "DISPLAY", u8"The dotted line is the note, the bright one the band that follows it." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"An EQ band that follows the note being played. A bass gets the same weight on every note, a voice keeps its body.", u8"" },
    { 'H', u8"On his heels in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a bass, a lead or a voice: one note at a time (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Turn GAIN. Every note gets it, wherever it goes." },
    { 'R', u8"STEP 3", u8"Try HARMONIC 2nd or 3rd to bring a bass out on small speakers." },
    { 'H', u8"AUDIO or MIDI", u8"" },
    { 'P', u8"AUDIO needs one note at a time. For chords, or for an exact lead, route the MIDI track to it and set SOURCE to MIDI (PRO). When it is not sure, the band stays put and fades out - it never jumps around.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
