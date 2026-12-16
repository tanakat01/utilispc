const cells = document.querySelector('#cells');
const status = document.querySelector('#status');
const runAll = document.querySelector('#run-all');
const reset = document.querySelector('#reset');
const localKey = `utilisp-notebook-v1:${location.pathname}`;
const template = document.querySelector('#cell');
const starters = [
  '(defun factorial (n)\n  (cond ((<= n 1) 1)\n        (t (times n (factorial (difference n 1))))))',
  '(factorial 25)',
];

let worker;
let ready = false;
let sequence = 0;
let pending;
let runningAll = false;

function setStatus(message, state) {
  status.textContent = message;
  status.dataset.state = state;
}

function updateButtons() {
  runAll.disabled = !ready || Boolean(pending) || runningAll;
  reset.textContent = pending ? '停止して再起動' : '処理系を再起動';
  for (const cell of cells.children) {
    cell.querySelector('.run').disabled = runAll.disabled;
    cell.querySelector('.compile').disabled = runAll.disabled;
    cell.querySelector('.delete').disabled = Boolean(pending) || runningAll;
  }
}

function values() {
  return [...cells.querySelectorAll('textarea')].map((editor) => editor.value);
}

function saveLocally() {
  try { localStorage.setItem(localKey, JSON.stringify(values())); } catch {}
}

function restoreSources() {
  try {
    const saved = JSON.parse(localStorage.getItem(localKey));
    if (Array.isArray(saved) && saved.length && saved.every((source) => typeof source === 'string')) {
      return saved;
    }
  } catch {}
  return starters;
}

function showOutput(cell, text, error = false) {
  const output = cell.querySelector('.output');
  output.textContent = text;
  output.hidden = !text;
  output.dataset.error = String(error);
}

function clearFiles(cell) {
  const downloads = cell.querySelector('.downloads');
  downloads.querySelectorAll('a').forEach((link) => URL.revokeObjectURL(link.href));
  downloads.replaceChildren();
  downloads.hidden = true;
}

function addFile(target, name, contents) {
  const link = document.createElement('a');
  link.href = URL.createObjectURL(new Blob([contents], { type: 'text/plain;charset=utf-8' }));
  link.download = name;
  link.textContent = name;
  target.append(link);
  target.hidden = false;
  return link;
}

function newCell(source = '') {
  const cell = template.content.firstElementChild.cloneNode(true);
  const editor = cell.querySelector('textarea');
  editor.value = source;
  editor.addEventListener('input', saveLocally);
  editor.addEventListener('keydown', (event) => {
    if (event.key === 'Enter' && event.shiftKey && !event.isComposing) {
      event.preventDefault();
      if (!runAll.disabled) execute(cell);
    }
  });
  cell.querySelector('.run').addEventListener('click', () => execute(cell));
  cell.querySelector('.compile').addEventListener('click', () => execute(cell, 'compile'));
  cell.querySelector('.delete').addEventListener('click', () => {
    clearFiles(cell);
    cell.remove();
    if (!cells.children.length) newCell().focus();
    saveLocally();
  });
  cells.append(cell);
  updateButtons();
  return editor;
}

function execute(cell, mode = 'evaluate') {
  if (!ready || pending) return Promise.resolve(false);
  const source = cell.querySelector('textarea').value;
  if (!source.trim()) return Promise.resolve(true);

  return new Promise((resolve) => {
    const id = ++sequence;
    pending = { cell, id, resolve };
    cell.querySelector('.execution').textContent = '[*]';
    showOutput(cell, '');
    clearFiles(cell);
    setStatus(mode === 'compile' ? 'C を生成中' : '実行中', 'busy');
    updateButtons();
    worker.postMessage({ id, source, mode });
  });
}

function completePending(text, failed) {
  if (!pending) return;
  const { cell, id, resolve } = pending;
  cell.querySelector('.execution').textContent = `[${id}]`;
  showOutput(cell, text, failed);
  pending = undefined;
  updateButtons();
  resolve(!failed);
}

function startKernel() {
  ready = false;
  worker?.terminate();
  completePending('実行を停止しました。処理系の状態を初期化します。', true);
  sequence = 0;
  for (const cell of cells.children) cell.querySelector('.execution').textContent = '[ ]';
  setStatus('処理系を起動中', 'busy');
  updateButtons();
  worker = new Worker(new URL('./kernel.js', import.meta.url), { type: 'module' });
  const handleFailure = (message) => {
    ready = false;
    completePending(message, true);
    setStatus(`処理系エラー · ${message}`, 'error');
    updateButtons();
  };
  worker.addEventListener('error', (event) => handleFailure(event.message || 'Worker の起動に失敗しました'));
  worker.addEventListener('message', ({ data }) => {
    if (data.type === 'ready') {
      ready = true;
      setStatus('実行できます', 'ready');
      updateButtons();
    } else if (data.type === 'fatal') {
      handleFailure(data.message);
    } else if (data.type === 'result' && pending?.id === data.id) {
      if (data.status === 0) {
        const downloads = pending.cell.querySelector('.downloads');
        for (const [name, contents] of Object.entries(data.files)) addFile(downloads, name, contents);
      }
      completePending(data.output, data.status !== 0);
      setStatus('実行できます', 'ready');
    }
  });
}

runAll.addEventListener('click', async () => {
  runningAll = true;
  updateButtons();
  for (const cell of cells.children) {
    if (!await execute(cell)) break;
  }
  runningAll = false;
  updateButtons();
});
document.querySelector('#add').addEventListener('click', () => {
  newCell().focus();
  saveLocally();
});
document.querySelector('#save').addEventListener('click', () => {
  const link = addFile(document.createElement('div'), 'notebook.l', values().join('\n\n') + '\n');
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
});
reset.addEventListener('click', startKernel);
restoreSources().forEach(newCell);
startKernel();
