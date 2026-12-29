
/* WASM 引擎 worker：搜索在后台跑，主线程不被冻结；定期回传临时盘与统计 */
(function () {
  'use strict';

  const SIZE = 15;
  let M = null, PTR = 0, curGen = -1;

  // 由 api.cpp 的 tick() 每 65536 节点回调一次，向主线程推送实时画面与统计
  self.__gomokuTick = function () {
    if (curGen < 0 || !M) { return; }

    M.ccall('gomoku_snapshot', null, ['number', 'number'], [PTR, SIZE * SIZE]);
    const cells = new Int32Array(M.HEAP32.buffer, PTR, SIZE * SIZE).slice();
    const lo = M.ccall('gomoku_live_score_lo', 'number', [], []) >>> 0;
    const hi = M.ccall('gomoku_live_score_hi', 'number', [], []) | 0;

    self.postMessage({
      t: 'tick',
      gen: curGen,
      cells: cells,
      depth: M.ccall('gomoku_live_depth', 'number', [], []),
      score: hi * 4294967296 + lo,
      ms: M.ccall('gomoku_live_ms', 'number', [], [])
    });
  };

  createGomoku().then(function (m) {
    M = m;
    PTR = M._malloc(SIZE * SIZE * 4);
    self.postMessage({ t: 'ready' });

    self.onmessage = function (e) {
      const d = e.data;
      if (!d || d.t !== 'search' || curGen >= 0) { return; }

      curGen = d.gen;
      new Int32Array(M.HEAP32.buffer, PTR, SIZE * SIZE).set(d.cells);
      M.ccall('gomoku_set_board', null, ['number', 'number'], [PTR, SIZE * SIZE]);

      const t0 = performance.now();
      const depth = M.ccall('gomoku_ai', 'number', ['number', 'number'], [d.side, d.ms]);
      const x = M.ccall('gomoku_last_x', 'number', [], []);
      const y = M.ccall('gomoku_last_y', 'number', [], []);
      const lo = M.ccall('gomoku_score_lo', 'number', [], []) >>> 0;
      const hi = M.ccall('gomoku_score_hi', 'number', [], []) | 0;

      self.postMessage({
        t: 'done',
        gen: curGen,
        x: x, y: y, depth: depth,
        score: hi * 4294967296 + lo,
        ms: Math.round(performance.now() - t0)
      });
      curGen = -1;
    };
  }).catch(function (err) {
    self.postMessage({ t: 'error', err: String(err) });
  });
})();
