import { createCell, createNotebook, notebookText, parseNotebook, textOutput } from './notebook-document.mjs';
import notebookMath from './notebook-math.mjs';
import MarkdownIt from './vendor/markdown-it.esm.min.mjs';

const cells = document.querySelector('#cells');
const status = document.querySelector('#status');
const fileStatus = document.querySelector('#file-status');
const notebookName = document.querySelector('#notebook-name');
const runAll = document.querySelector('#run-all');
const reset = document.querySelector('#reset');
const addCode = document.querySelector('#add-code');
const addMarkdown = document.querySelector('#add-markdown');
const openNotebook = document.querySelector('#open-notebook');
const saveNotebook = document.querySelector('#save-notebook');
const saveLisp = document.querySelector('#save-lisp');
const fileInput = document.querySelector('#notebook-file');
const template = document.querySelector('#cell');

const localKey = `utilisp-notebook-v2:${location.pathname}`;
const legacyKey = `utilisp-notebook-v1:${location.pathname}`;
const defaultFilename = 'notebook.ipynb';
const starters = [
  '(defun factorial (n)\n  (cond ((<= n 1) 1)\n        (t (times n (factorial (difference n 1))))))',
  '(factorial 25)',
];

const markdown = new MarkdownIt({ html: false }).use(notebookMath);
const renderImage = markdown.renderer.rules.image;
markdown.renderer.rules.image = (tokens, index, options, env, renderer) => {
  const token = tokens[index];
  const src = token.attrGet('src');
  if (src.startsWith('attachment:')) {
    let name;
    try { name = decodeURIComponent(src.slice('attachment:'.length)); } catch {}
    const attachment = typeof name === 'string' && env.attachments && Object.hasOwn(env.attachments, name)
      ? env.attachments[name]
      : undefined;
    for (const type of ['image/png', 'image/jpeg', 'image/gif', 'image/webp']) {
      const data = notebookText(attachment?.[type])?.replace(/\s/g, '');
      if (data && /^[A-Za-z0-9+/]+={0,2}$/.test(data)) {
        token.attrSet('src', `data:${type};base64,${data}`);
        return renderImage(tokens, index, options, env, renderer);
      }
    }
    return markdown.utils.escapeHtml(token.content);
  }
  token.attrSet('loading', 'lazy');
  token.attrSet('referrerpolicy', 'no-referrer');
  return renderImage(tokens, index, options, env, renderer);
};

const cellData = new WeakMap();
let { notebook, filename, dirty } = restoreNotebook();
let activeCell;
let worker;
let ready = false;
let sequence = 0;
let pending;
let runningAll = false;
let opening = false;

function setStatus(message, state) {
  status.textContent = message;
  status.dataset.state = state;
}

function setFileStatus(message, error = false) {
  fileStatus.textContent = message;
  fileStatus.dataset.error = String(error);
  fileStatus.hidden = !message;
}

function updateButtons() {
  const busy = Boolean(pending) || runningAll || opening;
  const hasCode = notebook.cells.some((cell) => cell.cell_type === 'code');
  runAll.disabled = !ready || busy || !hasCode;
  openNotebook.disabled = busy;
  addCode.disabled = busy;
  addMarkdown.disabled = busy;
  saveNotebook.disabled = opening;
  saveLisp.disabled = opening || !hasCode;
  reset.disabled = opening;
  reset.textContent = pending ? '停止して再起動' : '処理系を再起動';
  for (const view of cells.children) {
    const { metadata } = cellData.get(view);
    view.querySelector('.run').disabled = !ready || busy;
    view.querySelector('.compile').disabled = !ready || busy;
    view.querySelector('.move-up').disabled = busy || !view.previousElementSibling;
    view.querySelector('.move-down').disabled = busy || !view.nextElementSibling;
    view.querySelector('.delete').disabled = busy || metadata.editable === false || metadata.deletable === false;
    view.querySelector('textarea').readOnly = busy || metadata.editable === false;
  }
}

function saveLocally() {
  try {
    localStorage.setItem(localKey, JSON.stringify({ notebook, filename, dirty }));
    return true;
  } catch {
    setFileStatus('ブラウザに自動保存できませんでした。「ノートブックを保存」でファイルに保存してください。', true);
    return false;
  }
}

function markChanged() {
  dirty = true;
  saveLocally();
}

function restoreNotebook() {
  try {
    const saved = JSON.parse(localStorage.getItem(localKey));
    if (saved) {
      return {
        notebook: parseNotebook(saved.notebook),
        filename: typeof saved.filename === 'string' && saved.filename ? saved.filename : defaultFilename,
        dirty: Boolean(saved.dirty),
      };
    }
  } catch {}
  try {
    const saved = JSON.parse(localStorage.getItem(legacyKey));
    if (Array.isArray(saved) && saved.every((source) => typeof source === 'string')) {
      return { notebook: createNotebook(saved.map((source) => createCell('code', source))),
        filename: defaultFilename, dirty: true };
    }
  } catch {}
  return { notebook: createNotebook(starters.map((source) => createCell('code', source))),
    filename: defaultFilename, dirty: false };
}

function selectCell(view) {
  if (view === activeCell) return;
  activeCell?.classList.remove('active');
  activeCell = view;
  activeCell?.classList.add('active');
}

function showOutput(view, text, error = false) {
  const output = view.querySelector('.output');
  output.textContent = text;
  output.hidden = !text;
  output.dataset.error = String(error);
}

function showExecution(view, cell) {
  view.querySelector('.cell-label').textContent = `[${cell.execution_count ?? ' '}]`;
  showOutput(view, textOutput(cell.outputs), cell.outputs.some(({ output_type }) => output_type === 'error'));
}

function renderMarkdown(view) {
  const preview = view.querySelector('.markdown-preview');
  const cell = cellData.get(view);
  preview.innerHTML = markdown.render(cell.source, { attachments: cell.attachments });
  preview.hidden = !cell.source.trim() && view.dataset.editing === 'true';
}

function showMarkdown(view, previewing) {
  const editor = view.querySelector('textarea');
  view.dataset.editing = String(!previewing);
  editor.hidden = previewing;
  view.querySelector('.preview-toggle').textContent = previewing ? '編集' : '完了';
  renderMarkdown(view);
  if (!previewing) editor.focus();
}

function clearFiles(view) {
  const downloads = view.querySelector('.downloads');
  downloads.querySelectorAll('a').forEach((link) => URL.revokeObjectURL(link.href));
  downloads.replaceChildren();
  downloads.hidden = true;
}

function fileLink(name, contents, type = 'text/plain;charset=utf-8') {
  const link = document.createElement('a');
  link.href = URL.createObjectURL(new Blob([contents], { type }));
  link.download = name;
  link.textContent = name;
  return link;
}

function download(name, contents, type) {
  const link = fileLink(name, contents, type);
  document.body.append(link);
  link.click();
  link.remove();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}

function createCellView(cell) {
  const view = template.content.firstElementChild.cloneNode(true);
  const editor = view.querySelector('textarea');
  const run = view.querySelector('.run');
  const compile = view.querySelector('.compile');
  const previewToggle = view.querySelector('.preview-toggle');
  const moveUp = view.querySelector('.move-up');
  const moveDown = view.querySelector('.move-down');
  const isCode = cell.cell_type === 'code';
  const isMarkdown = cell.cell_type === 'markdown';
  cellData.set(view, cell);
  view.dataset.type = cell.cell_type;
  editor.value = cell.source;
  editor.setAttribute('aria-label', isCode ? 'UtiLisp コード' : isMarkdown ? 'Markdown テキスト' : 'Raw テキスト');
  view.querySelector('.run-gutter').hidden = compile.hidden = !isCode;
  previewToggle.hidden = !isMarkdown;
  if (isCode) {
    showExecution(view, cell);
  } else {
    view.querySelector('.cell-label').textContent = isMarkdown ? 'Markdown' : 'Raw';
  }
  if (isMarkdown) {
    view.dataset.editing = 'true';
    view.querySelector('.markdown-preview').addEventListener('dblclick', () => {
      if (editor.hidden) showMarkdown(view, false);
    });
  }

  view.addEventListener('focusin', () => selectCell(view));
  view.addEventListener('pointerdown', () => selectCell(view));
  editor.addEventListener('input', () => {
    cell.source = editor.value;
    if (isMarkdown) renderMarkdown(view);
    markChanged();
  });
  view.addEventListener('keydown', async (event) => {
    if (event.target !== editor && event.target !== view) return;
    if (event.key !== 'Enter' || event.isComposing || event.altKey) return;
    const modified = event.metaKey || event.ctrlKey;
    const advance = event.shiftKey && !modified;
    if (!advance && !(modified && !event.shiftKey)) return;
    if (isMarkdown) {
      event.preventDefault();
      showMarkdown(view, true);
      if (advance) focusNextCell(view);
      else previewToggle.focus();
    } else if (isCode) {
      event.preventDefault();
      if (!run.disabled && await execute(view) && advance && activeCell === view) focusNextCell(view);
    }
  });
  run.addEventListener('click', () => execute(view));
  compile.addEventListener('click', () => execute(view, 'compile'));
  previewToggle.addEventListener('click', () => showMarkdown(view, !editor.hidden));
  moveUp.addEventListener('click', () => moveCell(view, -1, moveUp, moveDown));
  moveDown.addEventListener('click', () => moveCell(view, 1, moveDown, moveUp));
  view.querySelector('.delete').addEventListener('click', () => {
    const nextCell = view.nextElementSibling ?? view.previousElementSibling;
    clearFiles(view);
    notebook.cells.splice(notebook.cells.indexOf(cell), 1);
    view.remove();
    selectCell(nextCell);
    if (!nextCell) {
      insertCell('code');
      return;
    }
    updateButtons();
    nextCell.querySelector('button:not([hidden]):not(:disabled)')?.focus();
    markChanged();
  });
  return view;
}

function moveCell(view, offset, button, fallback) {
  const adjacent = offset < 0 ? view.previousElementSibling : view.nextElementSibling;
  const cell = cellData.get(view);
  const index = notebook.cells.indexOf(cell);
  notebook.cells.splice(index, 1);
  notebook.cells.splice(index + offset, 0, cell);
  cells.insertBefore(view, offset < 0 ? adjacent : adjacent.nextElementSibling);
  selectCell(view);
  updateButtons();
  (button.disabled ? fallback : button).focus();
  markChanged();
}

function focusNextCell(view) {
  const next = view.nextElementSibling;
  if (next) next.focus();
  else if (!addCode.disabled) insertCell('code');
  else view.focus();
}

function insertCell(type) {
  const cell = createCell(type);
  const view = createCellView(cell);
  const index = activeCell ? notebook.cells.indexOf(cellData.get(activeCell)) + 1 : notebook.cells.length;
  notebook.cells.splice(index, 0, cell);
  cells.insertBefore(view, cells.children[index] ?? null);
  updateButtons();
  view.querySelector('textarea').focus();
  markChanged();
}

function replaceCellViews(nextNotebook) {
  const views = document.createDocumentFragment();
  for (const cell of nextNotebook.cells) {
    const view = createCellView(cell);
    if (cell.cell_type === 'markdown' && cell.source.trim()) showMarkdown(view, true);
    views.append(view);
  }
  selectCell(undefined);
  for (const view of cells.children) clearFiles(view);
  cells.replaceChildren(views);
}

function execute(view, mode = 'evaluate') {
  if (!ready || pending || opening) return Promise.resolve(false);
  const cell = cellData.get(view);
  if (cell.cell_type !== 'code' || !cell.source.trim()) return Promise.resolve(true);

  return new Promise((resolve) => {
    const id = ++sequence;
    pending = { view, cell, id, resolve };
    view.querySelector('.cell-label').textContent = '[*]';
    showOutput(view, '');
    clearFiles(view);
    setStatus(mode === 'compile' ? 'C を生成中' : '実行中', 'busy');
    updateButtons();
    worker.postMessage({ id, source: cell.source, mode });
  });
}

function completePending(text, failed) {
  if (!pending) return;
  const { view, cell, id, resolve } = pending;
  pending = undefined;
  cell.execution_count = id;
  cell.outputs = failed
    ? [{ output_type: 'error', ename: 'UtiLispError', evalue: text, traceback: [] }]
    : text ? [{ output_type: 'stream', name: 'stdout', text: text + '\n' }] : [];
  showExecution(view, cell);
  updateButtons();
  markChanged();
  resolve(!failed);
}

function startKernel() {
  ready = false;
  worker?.terminate();
  completePending('実行を停止しました。処理系の状態を初期化します。', true);
  sequence = 0;
  setStatus('処理系を起動中', 'busy');
  updateButtons();
  const currentWorker = new Worker(new URL('./kernel.js', import.meta.url), { type: 'module' });
  worker = currentWorker;
  const handleFailure = (message) => {
    if (worker !== currentWorker) return;
    ready = false;
    completePending(message, true);
    setStatus(`処理系エラー · ${message}`, 'error');
    updateButtons();
  };
  currentWorker.addEventListener('error', (event) => handleFailure(event.message || 'Worker の起動に失敗しました'));
  currentWorker.addEventListener('message', ({ data }) => {
    if (worker !== currentWorker) return;
    if (data.type === 'ready') {
      ready = true;
      setStatus('実行できます', 'ready');
      updateButtons();
    } else if (data.type === 'fatal') {
      handleFailure(data.message);
    } else if (data.type === 'result' && pending?.id === data.id) {
      if (data.status === 0) {
        const downloads = pending.view.querySelector('.downloads');
        for (const [name, contents] of Object.entries(data.files)) downloads.append(fileLink(name, contents));
        downloads.hidden = !downloads.children.length;
      }
      completePending(data.output, data.status !== 0);
      setStatus('実行できます', 'ready');
    }
  });
}

runAll.addEventListener('click', async () => {
  runningAll = true;
  updateButtons();
  try {
    for (const view of cells.children) {
      if (cellData.get(view).cell_type === 'code' && !await execute(view)) break;
    }
  } finally {
    runningAll = false;
    updateButtons();
  }
});
addCode.addEventListener('click', () => insertCell('code'));
addMarkdown.addEventListener('click', () => insertCell('markdown'));
openNotebook.addEventListener('click', () => fileInput.click());
fileInput.addEventListener('change', async () => {
  const [file] = fileInput.files;
  fileInput.value = '';
  if (!file || pending || runningAll || opening) return;
  opening = true;
  updateButtons();
  setFileStatus('ノートブックを読み込み中');
  try {
    const next = parseNotebook(JSON.parse(await file.text()));
    if (dirty && !window.confirm('ファイルに保存していない変更があります。別のノートブックで置き換えますか？')) {
      setFileStatus('');
      return;
    }
    replaceCellViews(next);
    notebook = next;
    filename = /\.ipynb$/i.test(file.name) ? file.name : file.name + '.ipynb';
    notebookName.textContent = filename;
    dirty = false;
    startKernel();
    if (saveLocally()) setFileStatus(`${filename} を読み込みました`);
  } catch (error) {
    const message = error instanceof SyntaxError ? 'JSON として読み込めないファイルです。' : error.message;
    setFileStatus(`読み込みに失敗しました。 ${message}`, true);
  } finally {
    opening = false;
    updateButtons();
  }
});
saveNotebook.addEventListener('click', () => {
  download(filename, JSON.stringify(notebook, null, 2) + '\n', 'application/x-ipynb+json');
  dirty = false;
  if (saveLocally()) setFileStatus(`${filename} を保存しました`);
});
saveLisp.addEventListener('click', () => {
  const source = notebook.cells.filter((cell) => cell.cell_type === 'code')
    .map((cell) => cell.source).join('\n\n');
  download(filename.replace(/\.ipynb$/i, '') + '.l', source + '\n');
});
reset.addEventListener('click', startKernel);
notebookName.textContent = filename;
replaceCellViews(notebook);
startKernel();
