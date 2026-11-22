'use strict';
// Pure report decoding and bounded recording; no process or device access.
const ObserverCore = (() => {
  function decode(bytes, maximum = 128) {
    if (!bytes || !bytes.length || bytes.length > maximum) return null;
    const reports = [];
    for (let p = 0; p < bytes.length;) {
      const id = bytes[p], size = id === 4 ? 13 : id === 3 ? 7 : id === 10 ? 5 : 0;
      if (!size || p + size > bytes.length) return null;
      if (id === 4) {
        const keys = [];
        for (let i = 0; i < 6; ++i) {
          const key = bytes[p + 1 + 2 * i] | bytes[p + 2 + 2 * i] << 8;
          if (key) keys.push(key);
        }
        reports.push({id, keys});
      } else if (id === 3) {
        reports.push({id, flags: bytes[p + 1], units: bytes[p + 2] | bytes[p + 3] << 8 |
          bytes[p + 4] << 16 | bytes[p + 5] << 24, tail: bytes[p + 6]});
      } else reports.push({id, bytes: Array.from(bytes.slice(p + 1, p + size))});
      p += size;
    }
    return reports;
  }
  function selection(reports, before, selectedKeys) {
    let held = before.slice();
    const edges = [];
    for (let reportIndex = 0; reportIndex < reports.length; ++reportIndex) {
      const report = reports[reportIndex];
      if (report.id !== 4) continue;
      const next = selectedKeys.filter(key => report.keys.includes(key));
      for (const key of selectedKeys) if (held.includes(key) !== next.includes(key))
        edges.push({key, down: next.includes(key), reportIndex});
      held = next;
    }
    return {before: before.slice(), after: held, edges};
  }
  function selectedReport(reports, selectedKeys) {
    return reports.some(report => report.id === 4 && report.keys.some(key => selectedKeys.includes(key)));
  }
  function recorder(limits, send, clock, cleanup) {
    const started = clock();
    let stopped = false, sequence = 0, records = 0, callbacks = 0, dropped = 0;
    const output = (kind, data) => {
      const epochMs = clock();
      send({...data, probe: 'speed-editor-input-v1', kind, epochMs,
        relativeMs: epochMs - started, sequence: ++sequence});
    };
    const stop = (reason, truncated = false) => {
      if (stopped) return;
      stopped = true;
      let cleanupErrors = [];
      try { cleanupErrors = cleanup() || []; } catch (error) { cleanupErrors = [String(error)]; }
      output('stopped', {reason, truncated, records, callbacks, dropped, cleanupErrors});
    };
    const status = () => ({stopped, records, callbacks, dropped});
    return {
      status,
      stop,
      record(kind, data = {}) {
        if (stopped) return false;
        if (records >= limits.records) { ++dropped; stop('record-limit', true); return false; }
        ++records; output(kind, data);
        if (records >= limits.records) stop('record-limit', true);
        return !stopped;
      },
      callback() {
        if (stopped) return false;
        if (clock() - started >= limits.durationMs) { stop('duration-limit', true); return false; }
        if (callbacks >= limits.callbacks) { ++dropped; stop('callback-limit', true); return false; }
        ++callbacks; return true;
      }
    };
  }
  return {decode, selection, selectedReport, recorder};
})();
if (typeof module !== 'undefined') module.exports = ObserverCore;
