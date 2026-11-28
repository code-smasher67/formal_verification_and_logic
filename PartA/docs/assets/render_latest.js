/**
 * @file render_latest.js
 * @brief Renders the latest CLI execution results (window.LATEST_RUN) into the HTML report.
 */
(function() {
  function escapeHtml(str) {
    if (typeof str !== 'string') return '';
    return str
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#039;');
  }

  function shorten(str, maxLen) {
    if (typeof str !== 'string') return '';
    if (str.includes('characters in total)') || str.length <= maxLen) return str;
    return str.slice(0, maxLen) + ' ... (' + str.length + ' characters in total)';
  }

  function verifyLabel(entry, okMsg) {
    if (!entry) return '';
    if (entry.skipped) return 'Recursive skipped (depth > --max-depth); iterative verified';
    return entry.match ? okMsg : 'MISMATCH';
  }

  function render() {
    const run = window.LATEST_RUN;
    if (!run || !run.rawFormula) return;

    const shortLabel = run.shortHeading || shorten(run.rawFormula, 48);

    // 1. Header / Intro
    const formulaLede = document.getElementById('formula-lede');
    if (formulaLede) formulaLede.textContent = shortLabel;

    // 2. Task 1: Infix & Prefix
    const t1Infix = document.getElementById('t1-infix');
    if (t1Infix) t1Infix.textContent = shorten(run.formattedInfix || run.rawFormula, 240);

    const t1Prefix = document.getElementById('t1-prefix');
    if (t1Prefix) t1Prefix.textContent = shorten(run.prefix, 300);

    // 3. Task 2: Parse Tree & Stats
    const t2Stats = document.getElementById('t2-stats');
    if (t2Stats && run.stats) {
      t2Stats.textContent = `Nodes: ${run.stats.nodes} (atoms ${run.stats.atoms}, negations ${run.stats.nots}, binary connectives ${run.stats.binaries}), sizeof(Node) = ${run.stats.nodeBytes} bytes`;
    }

    const t2Ascii = document.getElementById('t2-ascii');
    if (t2Ascii && run.treeAscii) {
      t2Ascii.textContent = run.treeAscii;
    }

    const t2Svg = document.getElementById('t2-svg-container');
    if (t2Svg) {
      if (run.treeSvg && run.treeSvg.trim().startsWith('<svg')) {
        t2Svg.innerHTML = run.treeSvg;
        t2Svg.style.setProperty('display', 'block', 'important');
      } else {
        t2Svg.style.setProperty('display', 'none', 'important');
      }
    }

    // 4. Task 3: Traversals
    const t3Body = document.getElementById('t3-table-body');
    if (t3Body && run.traversals) {
      const trav = run.traversals;
      const rows = [
        {
          order: 'In-order',
          impl: 'Recursive',
          output: trav.inorder ? shorten(trav.inorder.recursive, 300) : '',
          verify: verifyLabel(trav.inorder, 'Reproduces infix formula [Identical]')
        },
        {
          order: 'In-order',
          impl: 'Iterative',
          output: trav.inorder ? shorten(trav.inorder.iterative, 300) : '',
          verify: ''
        },
        {
          order: 'Pre-order',
          impl: 'Recursive',
          output: trav.preorder ? shorten(trav.preorder.recursive, 300) : '',
          verify: verifyLabel(trav.preorder, 'Matches Task 1 prefix [Identical]')
        },
        {
          order: 'Pre-order',
          impl: 'Iterative',
          output: trav.preorder ? shorten(trav.preorder.iterative, 300) : '',
          verify: ''
        },
        {
          order: 'Post-order',
          impl: 'Recursive',
          output: trav.postorder ? shorten(trav.postorder.recursive, 300) : '',
          verify: verifyLabel(trav.postorder, 'Reverse Polish notation for bottom-up eval [Identical]')
        },
        {
          order: 'Post-order',
          impl: 'Iterative',
          output: trav.postorder ? shorten(trav.postorder.iterative, 300) : '',
          verify: ''
        }
      ];

      let html = '';
      for (let i = 0; i < rows.length; i += 2) {
        const r1 = rows[i];
        const r2 = rows[i + 1];
        html += `
          <tr>
            <td>${escapeHtml(r1.order)}</td>
            <td>${escapeHtml(r1.impl)}</td>
            <td><code>${escapeHtml(r1.output)}</code></td>
            <td rowspan="2" class="soft">${escapeHtml(r1.verify)}</td>
          </tr>
          <tr>
            <td>${escapeHtml(r2.order)}</td>
            <td>${escapeHtml(r2.impl)}</td>
            <td><code>${escapeHtml(r2.output)}</code></td>
          </tr>
        `;
      }
      t3Body.innerHTML = html;
    }

    // 5. Task 4: Tree Height
    const t4Rec = document.getElementById('t4-rec');
    if (t4Rec && run.height) {
      t4Rec.textContent = run.height.recursiveSkipped ? 'Skipped (depth exceeded)' : run.height.recursive;
    }
    const t4Bfs = document.getElementById('t4-bfs');
    if (t4Bfs && run.height) t4Bfs.textContent = run.height.iterativeBfs;

    const t4Dfs = document.getElementById('t4-dfs');
    if (t4Dfs && run.height) t4Dfs.textContent = run.height.iterativeDfs;

    const t4Convention = document.getElementById('t4-convention');
    if (t4Convention && run.height) {
      t4Convention.innerHTML = `<strong>Height Convention:</strong> ${escapeHtml(run.height.convention || '')}`;
    }

    // 6. Task 5: Truth Table
    const t5Wrap = document.getElementById('t5-table-wrap');
    const t5Summary = document.getElementById('t5-summary');
    if (t5Wrap && run.truthTable) {
      const tt = run.truthTable;
      if (!tt.computed) {
        t5Wrap.innerHTML = `<p class="soft">Truth table evaluation skipped: formula atom count exceeds <code>--max-atoms</code> limit.</p>`;
        if (t5Summary) t5Summary.textContent = 'Truth table not computed for this formula.';
      } else {
        const atoms = tt.atoms || [];
        let tableHtml = '<table class="data tt-table"><thead><tr>';
        for (const a of atoms) {
          tableHtml += `<th>${escapeHtml(a)}</th>`;
        }
        tableHtml += `<th>${escapeHtml(shortLabel)}</th></tr></thead><tbody>`;

        const rows = tt.rows || [];
        for (const row of rows) {
          tableHtml += '<tr>';
          if (row.vals) {
            for (const v of row.vals) {
              tableHtml += `<td><span class="${v ? 't' : 'f'}">${v ? 'T' : 'F'}</span></td>`;
            }
          }
          tableHtml += `<td><span class="${row.res ? 't' : 'f'}">${row.res ? 'T' : 'F'}</span></td></tr>`;
        }
        tableHtml += '</tbody></table>';
        t5Wrap.innerHTML = tableHtml;

        if (t5Summary) {
          let summaryText = `Total rows evaluated: ${tt.totalRows} &middot; Satisfying: ${tt.trueRows} &middot; Falsifying: ${tt.falseRows} &middot; Semantic status: <strong>${escapeHtml(tt.verdict || '')}</strong>`;
          if (tt.totalRows > rows.length) {
            summaryText += ` &middot; <span class="soft">(browser preview capped at first ${rows.length} rows; complete ${tt.totalRows}-row table streamed via CLI / <code>--tt-file</code>)</span>`;
          }
          t5Summary.innerHTML = summaryText;
        }
      }
    }
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', render);
  } else {
    render();
  }
})();
