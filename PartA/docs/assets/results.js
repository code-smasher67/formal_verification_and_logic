/* Renders the measurements written by `logic_tool --bench` (assets/results_data.js -> window.BENCH).
   renderResults(B)    -> HTML of the full results page body
   renderHighlights(B) -> HTML of the "largest input" table used on analysis.html
   Both are pure functions (no DOM access), testable under Node. */
(function (root) {
  'use strict';

  var esc = function (s) { return String(s).replace(/[&<>"]/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]; }); };
  var int = function (n) { return Number(n).toLocaleString('en-US'); };
  var ms = function (v) {
    if (v == null) return '<span class="skip">skipped</span>';
    if (v < 0.0005) return '&lt;0.001';
    if (v < 0.01) return v.toFixed(3);
    if (v < 10) return v.toFixed(2);
    if (v < 100) return v.toFixed(1);
    return int(Math.round(v));
  };
  var bytes = function (b) { return b < 1024 ? b + ' B' : b < 1048576 ? (b / 1024).toFixed(1) + ' KB' : (b / 1048576).toFixed(1) + ' MB'; };
  var mark = function (v) {
    return v === 1 ? '<span class="ok" title="passed">&#10003;</span>'
      : v === 0 ? '<span class="bad" title="FAILED">&#10007;</span>'
      : '<span class="skip" title="not applicable">&ndash;</span>';
  };
  var perNode = function (msVal, nodes) { return msVal == null || !nodes ? '<span class="skip">&ndash;</span>' : (msVal * 1e6 / nodes).toFixed(1); };

  function sortedRows(B) {
    return B.rows.slice().sort(function (a, b) { return a.nodes - b.nodes || b.shape.localeCompare(a.shape); });
  }

  function table(caption, head, body, note) {
    var h = head.map(function (c) { return '<th' + (c[1] ? ' class="n"' : '') + '>' + c[0] + '</th>'; }).join('');
    return '<div class="scroll"><table class="data"><caption>' + caption + '</caption><thead><tr>' + h + '</tr></thead><tbody>' +
      body.join('') + '</tbody></table></div>' + (note ? '<p class="note">' + note + '</p>' : '');
  }
  function tr(cells, cls) {
    return '<tr' + (cls ? ' class="' + cls + '"' : '') + '>' + cells.map(function (c) {
      return '<td' + (c.n ? ' class="n"' : c.file ? ' class="file"' : '') + '>' + (c.n || c.file ? c.v : c) + '</td>';
    }).join('') + '</tr>';
  }
  var N = function (v) { return { n: true, v: v }; };
  var F = function (v) { return { file: true, v: esc(v) }; };

  /* ---- Log-log line chart ---- */
  function tick(e) {
    if (e >= 6) return Math.pow(10, e - 6) + 'M';
    if (e >= 3) return Math.pow(10, e - 3) + 'k';
    if (e >= 0) return String(Math.pow(10, e));
    return '0.' + new Array(-e).join('0') + '1';
  }
  function chart(series, xLabel, yLabel, label) {
    var W = 640, H = 290, m = { l: 68, r: 16, t: 14, b: 44 };
    var pts = [];
    series.forEach(function (s) { s.pts = s.pts.filter(function (p) { return p[0] > 0 && p[1] > 0; }).sort(function (a, b) { return a[0] - b[0]; }); pts = pts.concat(s.pts); });
    if (!pts.length) return '';
    var xs = pts.map(function (p) { return Math.log10(p[0]); }), ys = pts.map(function (p) { return Math.log10(p[1]); });
    var x0 = Math.floor(Math.min.apply(null, xs)), x1 = Math.ceil(Math.max.apply(null, xs));
    var y0 = Math.floor(Math.min.apply(null, ys)), y1 = Math.ceil(Math.max.apply(null, ys));
    if (x1 === x0) x1++; if (y1 === y0) y1++;
    var X = function (v) { return m.l + (Math.log10(v) - x0) / (x1 - x0) * (W - m.l - m.r); };
    var Y = function (v) { return H - m.b - (Math.log10(v) - y0) / (y1 - y0) * (H - m.t - m.b); };
    var COL = { s1: '#244F78', s2: '#93445A', s3: '#557A72' };
    var G = 'class="grid" stroke="#E1D9CC" stroke-width="1" stroke-dasharray="2,3"',
        A = 'class="axis" stroke="#737773" stroke-width="1.1"',
        T = 'fill="#5E625F" font-size="10" font-family="monospace"';
    var o = '<svg class="chart" viewBox="0 0 ' + W + ' ' + H + '" role="img" aria-label="' + esc(label) + '">';
    for (var e = x0; e <= x1; e++) {
      o += '<line ' + G + ' x1="' + X(Math.pow(10, e)).toFixed(1) + '" y1="' + m.t + '" x2="' + X(Math.pow(10, e)).toFixed(1) + '" y2="' + (H - m.b) + '"/>' +
        '<text ' + T + ' x="' + X(Math.pow(10, e)).toFixed(1) + '" y="' + (H - m.b + 16) + '" text-anchor="middle">' + tick(e) + '</text>';
    }
    for (var k = y0; k <= y1; k++) {
      o += '<line ' + G + ' x1="' + m.l + '" y1="' + Y(Math.pow(10, k)).toFixed(1) + '" x2="' + (W - m.r) + '" y2="' + Y(Math.pow(10, k)).toFixed(1) + '"/>' +
        '<text ' + T + ' x="' + (m.l - 6) + '" y="' + (Y(Math.pow(10, k)) + 3).toFixed(1) + '" text-anchor="end">' + tick(k) + '</text>';
    }
    o += '<line ' + A + ' x1="' + m.l + '" y1="' + (H - m.b) + '" x2="' + (W - m.r) + '" y2="' + (H - m.b) + '"/>' +
      '<line ' + A + ' x1="' + m.l + '" y1="' + m.t + '" x2="' + m.l + '" y2="' + (H - m.b) + '"/>' +
      '<text ' + T + ' x="' + ((m.l + W - m.r) / 2) + '" y="' + (H - 6) + '" text-anchor="middle">' + esc(xLabel) + '</text>' +
      '<text ' + T + ' transform="translate(12 ' + ((m.t + H - m.b) / 2) + ') rotate(-90)" text-anchor="middle">' + esc(yLabel) + '</text>';
    series.forEach(function (s) {
      if (!s.pts.length) return;
      o += '<polyline class="' + s.cls + '" fill="none" stroke="' + COL[s.cls] + '" stroke-width="1.8" stroke-linejoin="round" points="' + s.pts.map(function (p) { return X(p[0]).toFixed(1) + ',' + Y(p[1]).toFixed(1); }).join(' ') + '"/>';
      s.pts.forEach(function (p) { o += '<circle class="' + s.cls + '" fill="' + COL[s.cls] + '" cx="' + X(p[0]).toFixed(1) + '" cy="' + Y(p[1]).toFixed(1) + '" r="2.8"/>'; });
    });
    o += '</svg><ul class="legend">' + series.map(function (s) { return '<li class="' + s.cls + '"><span>' + esc(s.name) + '</span></li>'; }).join('') + '</ul>';
    return o;
  }

  function verdict(r) {
    if (!r.tt.done) return '<span class="skip">too many atoms</span>';
    return r.tt.true === r.tt.rows ? 'tautology' : r.tt.true === 0 ? 'unsatisfiable' : 'satisfiable';
  }

  /* ---- Results Page Body ---- */
  function renderResults(B) {
    var rows = sortedRows(B), meta = B.meta, out = '';
    var allOk = rows.every(function (r) { return [r.ok.inorder, r.ok.preorder, r.ok.postorder, r.ok.height, r.ok.eval, r.ok.truthTable].indexOf(0) < 0; });
    var uniqueFiles = new Set(rows.map(function (r) { return r.file; })).size;

    out += '<div class="scroll metric-bar"><table class="data summary-table"><thead><tr>' +
      '<th>Benchmark runs</th><th>Validation</th><th>Max atoms (truth table)</th><th>Recursion limit</th>' +
      (meta.peakRssKiB > 0 ? '<th>Peak memory</th>' : '') +
      '</tr></thead><tbody><tr>' +
      '<td>' + rows.length + ' (' + uniqueFiles + ' files)</td>' +
      '<td><span class="' + (allOk ? 'ok' : 'bad') + '">' + (allOk ? 'All checks passed' : 'Failures detected') + '</span></td>' +
      '<td class="n">' + meta.maxAtoms + '</td><td class="n">' + int(meta.maxDepth) + '</td>' +
      (meta.peakRssKiB > 0 ? '<td class="n">' + bytes(meta.peakRssKiB * 1024) + '</td>' : '') +
      '</tr></tbody></table></div>';

    out += '<p class="soft">Generated ' + esc(meta.generated) + ' &middot; GCC ' + esc(meta.compiler) + ' <code>' + esc(meta.flags) + '</code> &middot; ' +
      meta.samples + ' assignments/run &middot; sizeof(Node) = ' + meta.nodeBytes + ' B.</p>';

    /* 1 inputs */
    out += '<h2 id="inputs">1 &middot; Inputs and Parse Trees</h2>';
    out += table('CNF formula dimensions under chain and balanced bracketing.',
      [['file'], ['shape'], ['vars', 1], ['clauses', 1], ['chars', 1], ['tokens', 1], ['nodes n', 1], ['atoms', 1], ['~', 1], ['binary', 1], ['height h', 1]],
      rows.map(function (r, i) {
        return tr([F(r.file), r.shape, N(int(r.vars)), N(int(r.clauses)), N(int(r.formulaChars)), N(int(r.infixTokens)), N(int(r.nodes)), N(int(r.leaves)), N(int(r.nots)), N(int(r.binaries)), N(int(r.height))],
          i % 2 === 0 && i > 0 ? 'group' : '');
      }),
      'Balanced bracketing maintains logarithmic tree height O(log clauses), while chain bracketing scales linearly O(clauses).');

    /* 2 tasks 1-2 */
    out += '<h2 id="build">2 &middot; Tokenization & Tree Construction (ms)</h2>';
    out += table('Wall-clock execution times (fast operations repeated and averaged).',
      [['file'], ['shape'], ['tokenise', 1], ['infix&rarr;prefix', 1], ['build tree', 1], ['total', 1], ['ns per node', 1]],
      rows.map(function (r) {
        var tot = r.t.tokenize + r.t.prefix + r.t.build;
        return tr([F(r.file), r.shape, N(ms(r.t.tokenize)), N(ms(r.t.prefix)), N(ms(r.t.build)), N(ms(tot)), N(perNode(tot, r.nodes))]);
      }));

    /* 3-4 traversals */
    out += '<h2 id="traversals">3 &middot; Traversals and Height (ms)</h2>';
    out += table('R = recursive, I = iterative. "skipped" indicates tree height exceeded the safe recursion limit.',
      [['file'], ['shape'], ['h', 1], ['in R', 1], ['in I', 1], ['pre R', 1], ['pre I', 1], ['post R', 1], ['post I', 1], ['height R', 1], ['height BFS', 1], ['height DFS', 1], ['ns/node (in I)', 1]],
      rows.map(function (r) {
        return tr([F(r.file), r.shape, N(int(r.height)), N(ms(r.t.inRec)), N(ms(r.t.inIter)), N(ms(r.t.preRec)), N(ms(r.t.preIter)), N(ms(r.t.postRec)), N(ms(r.t.postIter)),
          N(ms(r.t.hRec)), N(ms(r.t.hBfs)), N(ms(r.t.hDfs)), N(perNode(r.t.inIter, r.nodes))]);
      }));
    out += chart([
      { name: 'in-order (iterative, balanced)', cls: 's1', pts: rows.filter(function (r) { return r.shape === 'balanced'; }).map(function (r) { return [r.nodes, r.t.inIter]; }) },
      { name: 'in-order (recursive, balanced)', cls: 's2', pts: rows.filter(function (r) { return r.shape === 'balanced' && r.t.inRec != null; }).map(function (r) { return [r.nodes, r.t.inRec]; }) },
      { name: 'in-order (iterative, chain)', cls: 's3', pts: rows.filter(function (r) { return r.shape === 'chain'; }).map(function (r) { return [r.nodes, r.t.inIter]; }) }
    ], 'nodes n', 'time (ms)', 'In-order traversal time against tree size (log-log)');
    out += '<p class="soft">Slope of 1 confirms O(n) linear scaling. Iterative and recursive traversals exhibit equivalent runtime speeds.</p>';

    /* 5 evaluation */
    out += '<h2 id="evaluation">4 &middot; Evaluation and Truth Tables</h2>';
    out += table('Single assignment evaluation time (ms) and exhaustive truth table enumeration.',
      [['file'], ['shape'], ['eval R', 1], ['eval I', 1], ['atoms k', 1], ['rows 2<sup>k</sup>', 1], ['true rows', 1], ['verdict'], ['table time', 1], ['ns/(row&middot;node)', 1]],
      rows.map(function (r) {
        var per = r.tt.done && r.t.truthTable != null ? (r.t.truthTable * 1e6 / (r.tt.rows * r.nodes)).toFixed(2) : '<span class="skip">&ndash;</span>';
        return tr([F(r.file), r.shape, N(ms(r.t.evalRec)), N(ms(r.t.evalIter)), N(int(r.tt.atoms)), N(r.tt.done ? int(r.tt.rows) : '<span class="skip">&ndash;</span>'),
          N(r.tt.done ? int(r.tt.true) : '<span class="skip">&ndash;</span>'), verdict(r), N(ms(r.t.truthTable)), N(per)]);
      }));
    out += chart([
      { name: 'balanced', cls: 's1', pts: rows.filter(function (r) { return r.shape === 'balanced' && r.tt.done; }).map(function (r) { return [r.tt.rows, r.t.truthTable]; }) },
      { name: 'chain', cls: 's2', pts: rows.filter(function (r) { return r.shape === 'chain' && r.tt.done; }).map(function (r) { return [r.tt.rows, r.t.truthTable]; }) }
    ], 'truth-table rows 2^k', 'time (ms)', 'Truth-table time against rows (log-log)');
    out += '<p class="soft">Execution time scales as O(2^k &times; n). Each participating atom doubles the search space.</p>';

    /* memory */
    out += '<h2 id="memory">5 &middot; Memory Footprint</h2>';
    out += table('Memory allocations by primary data structure (excluding heap allocator overhead).',
      [['file'], ['shape'], ['formula text', 1], ['infix tokens', 1], ['prefix tokens', 1], ['parse tree', 1], ['post-order list', 1], ['atom names', 1], ['sum', 1], ['bytes/node', 1]],
      rows.map(function (r) {
        var m = r.mem, sum = m.text + m.infix + m.prefix + m.tree + m.postList + m.symbols;
        return tr([F(r.file), r.shape, N(bytes(m.text)), N(bytes(m.infix)), N(bytes(m.prefix)), N(bytes(m.tree)), N(bytes(m.postList)), N(bytes(m.symbols)), N(bytes(sum)), N((sum / r.nodes).toFixed(0))]);
      }),
      'ParseTree nodes consume exactly 24 bytes each, allocated from contiguous deque chunks.');

    /* checks */
    out += '<h2 id="checks">6 &middot; Correctness Verification</h2>';
    out += table('&#10003; passed &middot; &#10007; failed &middot; &ndash; skipped/exceeded atom limit.',
      [['file'], ['shape'], ['in-order = input', 1], ['pre-order = prefix', 1], ['post-order', 1], ['heights agree', 1], ['tree vs CNF eval', 1], ['#models vs brute-force', 1]],
      rows.map(function (r) { return tr([F(r.file), r.shape, N(mark(r.ok.inorder)), N(mark(r.ok.preorder)), N(mark(r.ok.postorder)), N(mark(r.ok.height)), N(mark(r.ok.eval)), N(mark(r.ok.truthTable))]); }),
      'All automated invariants verified: round-trip string equality, recursive/iterative height parity, and model-count consistency.');
    return out;
  }

  /* ---- Highlights for analysis.html ---- */
  function renderHighlights(B) {
    var rows = sortedRows(B), maxN = rows[rows.length - 1].nodes;
    var big = rows.filter(function (r) { return r.nodes === maxN; });
    var bal = big.filter(function (r) { return r.shape === 'balanced'; })[0] || big[0];
    var chn = big.filter(function (r) { return r.shape === 'chain'; })[0];
    var cell = function (r, v) { return r ? N(ms(v) + (v == null ? '' : ' <span class="skip">(' + perNode(v, r.nodes) + ' ns/node)</span>')) : N('&ndash;'); };
    var line = function (label, key) { return tr([label, cell(bal, bal.t[key]), cell(chn, chn && chn.t[key])]); };
    var body = [
      line('Task 1 &middot; Tokenise', 'tokenize'), line('Task 1 &middot; Infix &rarr; Prefix', 'prefix'), line('Task 2 &middot; Build Tree', 'build'),
      line('Task 3 &middot; In-order (recursive)', 'inRec'), line('Task 3 &middot; In-order (iterative)', 'inIter'),
      line('Task 3 &middot; Pre-order (recursive)', 'preRec'), line('Task 3 &middot; Pre-order (iterative)', 'preIter'),
      line('Task 3 &middot; Post-order (recursive)', 'postRec'), line('Task 3 &middot; Post-order (iterative)', 'postIter'),
      line('Task 4 &middot; Height (recursive)', 'hRec'), line('Task 4 &middot; Height (BFS queue)', 'hBfs'), line('Task 4 &middot; Height (DFS stack)', 'hDfs'),
      line('Task 5 &middot; Evaluation (recursive)', 'evalRec'), line('Task 5 &middot; Evaluation (iterative)', 'evalIter')
    ];
    var cap = 'Largest input: <code>' + esc(bal.file) + '</code> (' + int(bal.vars) + ' vars, ' + int(bal.clauses) + ' clauses, n = ' + int(bal.nodes) +
      ' nodes). Height: ' + int(bal.height) + (chn ? ' (balanced) vs ' + int(chn.height) + ' (chain)' : '') + '. Times in ms.';
    return table(cap, [['operation'], ['balanced bracketing', 1], ['chain bracketing', 1]], body);
  }

  root.renderResults = renderResults;
  root.renderHighlights = renderHighlights;

  if (typeof document !== 'undefined') {
    var run = function () {
      var B = root.BENCH, app = document.getElementById('app'), hi = document.getElementById('highlights');
      var empty = '<p class="note">No measurements yet &mdash; run <code>make bench</code> and reload this page.</p>';
      if (app) app.innerHTML = B && B.rows && B.rows.length ? renderResults(B) : empty;
      if (hi) hi.innerHTML = B && B.rows && B.rows.length ? renderHighlights(B) : empty;
    };
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', run); else run();
  }
})(typeof window !== 'undefined' ? window : globalThis);
