/**
 * The FT8/FT4 page module: the Worker script over ft8.wasm (ft8_wasm.c). The messages are in
 * docs/plan_page_digital_modes.md, "Contract". GPL-3.0-or-later.
 *
 * Audio is placed by its t0 into UTC periods; what never arrives stays silence. A period is decoded as soon
 * as each pass has its audio, so decodes come before it ends.
 *
 * A change to an over is made on the revision the request names as `base`, the one the page holds. The codec
 * only changes what it last made, so for any other revision the steps that led to `base` are run again.
 */

const RATE = 12000;
const RECORD_BYTES = 52;
const TEXT_BYTES = 64;
const PROGRESS_EVERY = RATE;
const DEFAULT_DEPTH = 2;

// at: the samples of the period a pass needs. FT8's three are jt9's, FT4's one is all it reads.
const MODES = {
  FT8: { ft4: 0, length: 15 * RATE, passes: [41, 47, 50].map((nzhsym) => ({ at: nzhsym * 3456, nzhsym })) },
  FT4: { ft4: 1, length: 7.5 * RATE, passes: [{ at: 21 * 3456, nzhsym: 0 }] },
};

function startFt8Module(scope) {
  let wasm = null;
  let failed = false;
  let config = null;
  let period = null; // { index, audio, end, pass, heard }
  let received = 0;
  let reported = 0;
  let nextId = 0;
  let over = null; // { id, mode, revs: rev -> the codec calls that make it } of the current over
  let held = null; // the revision in the codec's buffers
  let toldSlot = null; // the t of the last slot event

  const event = (name, data) => scope.postMessage({ t: 'event', name, data });

  const fail = (error) => {
    failed = true;
    event('module-error', { message: String(error?.message || error).slice(0, 200) });
  };

  const progress = () => {
    reported = received;
    event('progress', { consumed: received });
  };

  const cString = (at, size) => {
    const bytes = new Uint8Array(wasm.memory.buffer, at, size);
    const end = bytes.indexOf(0);
    return new TextDecoder().decode(bytes.slice(0, end < 0 ? size : end));
  };

  const hhmmss = (ms) => {
    const s = Math.floor(ms / 1000) % 86400;
    return Math.floor(s / 3600) * 10000 + (Math.floor(s / 60) % 60) * 100 + (s % 60);
  };

  const periodStart = () => (period.index * MODES[config.mode].length * 1000) / RATE;

  const decode = ({ nzhsym }) => {
    const { ft4 } = MODES[config.mode];
    const t = periodStart();
    const depth = [1, 2, 3].includes(config.options.depth) ? config.options.depth : DEFAULT_DEPTH;
    new Float32Array(wasm.memory.buffer, wasm.ftw_audio(), period.end).set(period.audio.subarray(0, period.end));
    const mycall = new Uint8Array(wasm.memory.buffer, wasm.ftw_mycall(), 13);
    mycall.fill(0);
    mycall.set(new TextEncoder().encode(config.myCall).subarray(0, mycall.length - 1));

    const count = wasm.ftw_decode(ft4, period.end, nzhsym, depth, config.lowHz, config.highHz, config.rx, hhmmss(t));
    if (count < 0) throw new Error('the decoder has no memory');

    for (let i = 0; i < count; i++) {
      const at = wasm.ftw_results() + i * RECORD_BYTES;
      const text = cString(at + 12, 40);
      if (!text || period.heard.has(text)) continue;
      period.heard.add(text);
      const result = new DataView(wasm.memory.buffer, at, 12);
      nextId += 1;
      event('decode', {
        id: nextId, t, hz: result.getFloat32(4, true), db: result.getInt32(8, true), text, final: true,
        dt: result.getFloat32(0, true),
      });
    }
  };

  const runPasses = (end) => {
    const { passes } = MODES[config.mode];
    while (period.pass < passes.length && end >= passes[period.pass].at) {
      decode(passes[period.pass++]);
      if (period.pass === passes.length) tellSlot();
    }
  };

  // Says a period has been listened to, decodes or none. Not for a sliver that only the forced passes of a gap
  // read, and not again when a reset makes a period anew from the rest of its audio.
  const tellSlot = () => {
    const t = periodStart();
    if (period.end < MODES[config.mode].passes[0].at || t === toldSlot) return;
    toldSlot = t;
    event('slot', { t });
  };

  const place = (samples, first) => {
    const { length } = MODES[config.mode];
    let done = 0;
    while (done < samples.length) {
      const index = Math.floor((first + done) / length);
      const offset = first + done - index * length;
      const count = Math.min(length - offset, samples.length - done);
      // More than a period back is the clock having been set, not an overlap.
      if (period && index < period.index - 1) period = null;
      if (!period || index > period.index) {
        // A gap may have taken the end of the period, and with it the later passes. Only the next period makes
        // up for that: after a longer silence the decodes would show stations from long ago as just heard.
        if (period && index === period.index + 1) runPasses(Infinity);
        period = { index, audio: new Float32Array(length), end: 0, pass: 0, heard: new Set() };
      }
      if (index === period.index) {
        period.audio.set(samples.subarray(done, done + count), offset);
        period.end = Math.max(period.end, offset + count);
        runPasses(period.end);
      }
      done += count;
    }
  };

  const configure = (value) => {
    if (config && config.mode !== value.mode) period = null;
    config = value;
  };

  const run = ({ bytes, hz, from }) => {
    const buffer = new Uint8Array(wasm.memory.buffer, wasm.ftw_text(), TEXT_BYTES);
    buffer.fill(0);
    buffer.set(bytes);
    return wasm.ftw_encode(MODES[config.mode].ft4, hz, from);
  };

  // The over's audio from `from` on, or why there is none. An over is wanted whole and the codec makes it
  // whole, so a piece is a slice of it.
  const synthesise = ({ id, rev, base, from, count, text, hz }) => {
    if (!config) return 'no mode set yet';
    const before = over?.id === id && over.mode === config.mode ? over.revs.get(base) : undefined;
    if (from > 0 && !before) return 'the over to change is gone';
    const bytes = new TextEncoder().encode(String(text));
    // Cut or ended early by a NUL, the codec would read another text than the one asked for.
    if (bytes.length >= TEXT_BYTES || bytes.includes(0)) return 'this text cannot be sent';

    const step = { bytes, hz, from };
    let steps = [step];
    // The next piece of a revision is that revision, not a change on top of it.
    if (from > 0) steps = rev === base ? before : [...before, step];
    const onBase = from > 0 && rev !== base && held === base;
    held = null;
    let length = 0;
    for (const call of onBase ? [step] : steps) {
      length = run(call);
      if (length === -1) return 'this text cannot be sent as written';
      if (length < 0) return `the encoder failed (${length})`;
    }
    if (over?.id !== id || over.mode !== config.mode) over = { id, mode: config.mode, revs: new Map() };
    over.revs.set(rev, steps);
    held = rev;
    const samples = new Float32Array(wasm.memory.buffer, wasm.ftw_samples(), length).slice(from, from + count);
    return { samples, done: from + samples.length >= length };
  };

  const encode = (data) => {
    const { id, rev, from } = data;
    const piece = synthesise(data);
    if (typeof piece === 'string') {
      event('encode-error', { id, rev, message: piece });
      return;
    }
    const { samples, done } = piece;
    scope.postMessage({ t: 'audio', samples, about: { id, rev, from, begun: 0, done } }, [samples.buffer]);
  };

  const request = (name, data) => {
    if (name === 'reset') {
      period = null;
      event('reset-done', { id: data.id });
      progress();
    } else if (name === 'encode') {
      encode(data);
    }
  };

  const init = async (bytes) => {
    const module = await WebAssembly.compile(bytes);
    // WASI file calls it never makes, and the notice that memory grew.
    const imports = {};
    for (const { module: from, name } of WebAssembly.Module.imports(module)) (imports[from] ??= {})[name] = () => 0;
    const { exports } = await WebAssembly.instantiate(module, imports);
    exports._initialize?.();
    wasm = exports;
    scope.postMessage({ t: 'ready' });
  };

  scope.addEventListener('message', ({ data: message }) => {
    if (failed || !message) return;
    try {
      if (message.t === 'init') init(message.wasm).catch(fail);
      else if (message.t === 'config') configure(message.value);
      else if (message.t === 'audio') {
        received += message.samples.length;
        if (config) place(message.samples, Math.round((message.about.t0 * RATE) / 1000));
        if (received - reported >= PROGRESS_EVERY) progress();
      } else if (message.t === 'request') request(message.name, message.data);
    } catch (error) {
      fail(error);
    }
  });
}

startFt8Module(globalThis);
