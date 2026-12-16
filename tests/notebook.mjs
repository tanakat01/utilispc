import assert from 'node:assert/strict';
import { webcrypto } from 'node:crypto';
import test from 'node:test';
import { createCell, createNotebook, parseNotebook, textOutput } from '../web/notebook-document.mjs';
import notebookMath from '../web/notebook-math.mjs';
import MarkdownIt from '../web/vendor/markdown-it.esm.min.mjs';

globalThis.crypto ??= webcrypto;

test('round trips Markdown, code, raw cells, metadata and saved output', () => {
  const input = {
    nbformat: 4,
    nbformat_minor: 4,
    metadata: { title: 'テスト' },
    cells: [
      { cell_type: 'markdown', metadata: {}, source: ['# 説明\n', '本文'],
        attachments: { 'a.png': { 'image/png': 'AAAA' } } },
      { cell_type: 'code', metadata: { tags: ['example'] }, source: '(plus 1 2)',
        execution_count: 2,
        outputs: [{ output_type: 'execute_result', execution_count: 2,
          data: { 'text/plain': '3', 'text/html': '<b>3</b>' }, metadata: {} }] },
      { cell_type: 'raw', metadata: {}, source: ['Raw\n'] },
    ],
  };
  const notebook = parseNotebook(input);
  assert.equal(notebook.nbformat_minor, 5);
  assert.deepEqual(notebook.cells.map((cell) => cell.source), ['# 説明\n本文', '(plus 1 2)', 'Raw\n']);
  assert.deepEqual(notebook.cells[0].attachments, input.cells[0].attachments);
  assert.deepEqual(notebook.cells[1].outputs, input.cells[1].outputs);
  assert.deepEqual(notebook.metadata, input.metadata);
  assert.equal(new Set(notebook.cells.map((cell) => cell.id)).size, 3);
  assert.deepEqual(parseNotebook(JSON.parse(JSON.stringify(notebook))), notebook);
});

test('preserves existing IDs, repairs duplicates, and rejects malformed notebooks', () => {
  const code = { ...createCell('code', '(plus 1 2)'), id: 'valid_id' };
  const notebook = parseNotebook(createNotebook([code, { ...code }, createCell('markdown', '注記')]));
  assert.equal(notebook.cells[0].id, code.id);
  assert.notEqual(notebook.cells[1].id, code.id);
  assert.throws(() => parseNotebook({ ...notebook, nbformat: 3 }), /バージョン 4/);
  assert.throws(() => parseNotebook(createNotebook([{ ...code, source: [0] }])), /1 番目/);
  assert.throws(() => parseNotebook(createNotebook([{ ...code, outputs: {} }])), /実行履歴/);
});

test('renders text, retains error line breaks, and skips HTML-only output', () => {
  assert.equal(textOutput([
    { output_type: 'stream', text: ['ready\n', '42\n'] },
    { output_type: 'display_data', data: { 'text/html': '<script>throw 1</script>' } },
    { output_type: 'execute_result', data: { 'text/plain': 'result' } },
    { output_type: 'error', traceback: ['line 1', 'line 2'] },
  ]), 'ready\n42\nresult\nline 1\nline 2\n');
});

test('Markdown renders inline and display equations with preserved LaTeX', () => {
  const markdown = new MarkdownIt({ html: false }).use(notebookMath);
  const html = markdown.render('式は $ x_0 = x_1 + 1$ です。\n\n$$\n\\frac{1}{2}\n$$\n');
  assert.match(html, /<msub>/);
  assert.match(html, /x_0 = x_1 \+ 1/);
  assert.match(html, /class="katex-display"/);
  assert.match(html, /<mfrac>/);
  assert.match(markdown.render(String.raw`別の書き方は \(x^2\) です。`), /<msup>/);
});

test('leaves literal dollars and code intact, and confines invalid or untrusted TeX', () => {
  const markdown = new MarkdownIt({ html: false }).use(notebookMath);
  const html = markdown.render('\\$5 と `$x=1$`\n\n```\n$$ 1+1 $$\n```\n');
  assert.doesNotMatch(html, /class="katex/);
  assert.match(html, /\$5/);
  assert.match(html, /<code>\$x=1\$<\/code>/);
  assert.match(markdown.render(String.raw`$\frac{1}$ のあと $2+3$。`), /class="katex-error".*class="katex"/s);
  assert.doesNotMatch(markdown.render(String.raw`$\href{javascript:alert(1)}{link}$`), /href=/);
});
