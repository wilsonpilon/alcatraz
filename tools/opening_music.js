"use strict";

const FRAMES_PER_BEAT = 34;
const BEATS_PER_BAR = 4;
const EIGHTH_NOTE_FRAMES = FRAMES_PER_BEAT / 2;
const BAR_FRAMES = FRAMES_PER_BEAT * BEATS_PER_BAR;
const TOTAL_FRAMES = 1 + BAR_FRAMES * 8;
const OPLL_CLOCK_DIVISOR = 49716;
const OPLL_FNUM_SCALE = 1 << 19;

const chordRoots = [40, 36, 43, 38, 40, 36, 45, 47];
const bassIntervals = [0, 0, 7, 0];
const guitarRiffs = [
    [0, 0, 7, 10, 7, 0, 3, 7],
    [0, 0, 7, 3, 7, 0, 10, 7],
    [0, 0, 7, 10, 7, 0, 3, 10],
    [0, 0, 7, 3, 10, 0, 7, 3],
];
function opllPitch(midiNote) {
    const frequency = 440 * 2 ** ((midiNote - 69) / 12);
    for (let block = 0; block <= 7; ++block) {
        const fnum = Math.round(
            frequency * OPLL_FNUM_SCALE /
                (OPLL_CLOCK_DIVISOR * 2 ** block),
        );
        if (fnum >= 256 && fnum <= 511)
            return { fnum, block };
    }
    throw new RangeError(`OPLL note out of range: ${midiNote}`);
}

function psgPeriod(midiNote) {
    const frequency = 440 * 2 ** ((midiNote - 69) / 12);
    const period = Math.round(111860 / frequency);
    if (period < 1 || period > 0x0FFF)
        throw new RangeError(`PSG note out of range: ${midiNote}`);
    return period;
}

function createOpeningTrack() {
    const timeline = new Map();
    let order = 0;

    function write(frame, chip, register, value, priority = 1) {
        if (!timeline.has(frame))
            timeline.set(frame, []);
        timeline.get(frame).push({ chip, register, value, priority, order: order++ });
    }

    function fmNote(frame, duration, channel, midiNote, instrument, volume) {
        const { fnum, block } = opllPitch(midiNote);
        const offset = channel - 1;
        const control = 0x10 | (block << 1) | ((fnum >> 8) & 1);

        write(frame, 2, 0x30 + offset, (instrument << 4) | volume);
        write(frame, 2, 0x10 + offset, fnum & 0xFF);
        write(frame, 2, 0x20 + offset, control, 2);
        write(frame + duration, 2, 0x20 + offset, control & ~0x10, 0);
    }

    function psgGuitar(frame, duration, midiNote) {
        const period = psgPeriod(midiNote);
        write(frame, 1, 0, period & 0xFF);
        write(frame, 1, 1, (period >> 8) & 0x0F);
        write(frame, 1, 8, 3);
        write(frame + duration, 1, 8, 0, 0);
    }

    function snareOrHat(frame, volume, noisePeriod) {
        write(frame, 1, 6, noisePeriod);
        write(frame, 1, 9, volume);
        write(frame + (volume >= 10 ? 4 : 3), 1, 9, 0, 0);
    }

    write(0, 1, 7, 0x2E);
    write(0, 1, 6, 12);
    write(0, 1, 8, 0);
    write(0, 1, 9, 0);
    for (let bar = 0; bar < chordRoots.length; ++bar) {
        const start = 1 + bar * BAR_FRAMES;
        const root = chordRoots[bar];
        const riff = guitarRiffs[bar % guitarRiffs.length];

        for (let beat = 0; beat < BEATS_PER_BAR; ++beat) {
            const frame = start + beat * FRAMES_PER_BEAT;
            const bassNote = root - 12 + bassIntervals[beat];
            fmNote(frame, 29, 2, bassNote, 13, 5);
            fmNote(frame, 29, 5, bassNote + 12, 14, 7);
            fmNote(frame + 2, 26, 4, root + 19 + riff[beat * 2], 15, 7);
            if (beat === 0 || beat === 2)
                fmNote(frame, 7, 6, 28, 13, 1);
        }

        for (let slot = 0; slot < riff.length; ++slot) {
            const interval = riff[slot];
            const frame = start + slot * EIGHTH_NOTE_FRAMES;
            fmNote(frame, 15, 1, root + 12 + interval, 15, 3);
            if (slot % 2 === 0)
                psgGuitar(frame, 12, root + 24 + interval);

            const backbeat = slot === 2 || slot === 6;
            snareOrHat(frame, backbeat ? 10 : 3, backbeat ? 5 : 13);
        }

        for (const beat of [0, 2])
            fmNote(start + beat * FRAMES_PER_BEAT, 30, 3, root + 19, 15, 6);
    }

    const events = [];
    let currentFrame = 0;
    for (const frame of [...timeline.keys()].sort((left, right) => left - right)) {
        let wait = frame - currentFrame;
        while (wait > 255) {
            events.push(0, 255);
            currentFrame += 255;
            wait -= 255;
        }
        if (wait > 0) {
            events.push(0, wait);
            currentFrame = frame;
        }
        const writes = timeline.get(frame).sort(
            (left, right) => left.priority - right.priority || left.order - right.order,
        );
        if (writes.length >= 32)
            throw new RangeError(`Too many simultaneous writes at frame ${frame}.`);
        for (const event of writes)
            events.push(event.chip, event.register, event.value);
    }

    let remaining = TOTAL_FRAMES - currentFrame;
    while (remaining > 255) {
        events.push(0, 255);
        remaining -= 255;
    }
    if (remaining > 0)
        events.push(0, remaining);
    events.push(0xFF);

    if (events.length > 5632)
        throw new RangeError("Opening track exceeds the title-screen VRAM cache.");

    const header = Buffer.alloc(8);
    header.write("ALCM", 0, "ascii");
    header[4] = 1;
    header.writeUInt16LE(events.length, 6);
    return Buffer.concat([header, Buffer.from(events)]);
}

module.exports = createOpeningTrack;
