const cellTypes = new Set(['code', 'markdown', 'raw']);
const cellIdPattern = /^[a-zA-Z0-9_-]{1,64}$/;

function newCellId() {
  return Array.from(crypto.getRandomValues(new Uint8Array(8)),
    (byte) => byte.toString(16).padStart(2, '0')).join('');
}

function isRecord(value) {
  return value !== null && typeof value === 'object' && !Array.isArray(value);
}

export function notebookText(value) {
  if (typeof value === 'string') return value;
  if (Array.isArray(value) && value.every((line) => typeof line === 'string')) {
    return value.join('');
  }
  return undefined;
}

export function createCell(type, source = '') {
  const cell = { id: newCellId(), cell_type: type, metadata: {}, source };
  if (type === 'code') {
    cell.execution_count = null;
    cell.outputs = [];
  }
  return cell;
}

export function createNotebook(cells = []) {
  return {
    nbformat: 4,
    nbformat_minor: 5,
    metadata: {
      kernelspec: { name: 'utilisp', display_name: 'UtiLisp/C', language: 'lisp' },
      language_info: { name: 'lisp', file_extension: '.l', mimetype: 'text/x-lisp' },
    },
    cells,
  };
}

export function parseNotebook(value) {
  if (!isRecord(value) || value.nbformat !== 4 ||
      !Number.isInteger(value.nbformat_minor) || value.nbformat_minor < 0 ||
      !isRecord(value.metadata) || !Array.isArray(value.cells)) {
    throw new Error('Jupyter Notebook 形式（バージョン 4）のファイルを選んでください。');
  }

  const seenIds = new Set();
  const cells = value.cells.map((cell, index) => {
    const source = notebookText(cell?.source);
    if (!isRecord(cell) || !cellTypes.has(cell.cell_type) ||
        !isRecord(cell.metadata) || source === undefined) {
      throw new Error(`${index + 1} 番目のセルを読み込めません。`);
    }
    if (cell.cell_type === 'code' &&
        (!Array.isArray(cell.outputs) || !cell.outputs.every(isRecord) ||
         (cell.execution_count !== null &&
          !(Number.isInteger(cell.execution_count) && cell.execution_count >= 0)))) {
      throw new Error(`${index + 1} 番目のコードセルの実行履歴を読み込めません。`);
    }

    let id = cell.id;
    if (typeof id !== 'string' || !cellIdPattern.test(id) || seenIds.has(id)) {
      do { id = newCellId(); } while (seenIds.has(id));
    }
    seenIds.add(id);
    return { ...cell, id, source };
  });
  return { ...value, nbformat_minor: Math.max(5, value.nbformat_minor), cells };
}

export function textOutput(outputs) {
  const parts = [];
  for (const output of outputs) {
    if (output.output_type === 'stream') {
      parts.push(notebookText(output.text) ?? '');
    } else if (output.output_type === 'error') {
      const traceback = Array.isArray(output.traceback)
        ? output.traceback.filter((line) => typeof line === 'string').join('\n')
        : '';
      parts.push((traceback || notebookText(output.evalue) || '') + '\n');
    } else {
      const text = notebookText(output.data?.['text/plain']);
      if (text !== undefined) parts.push(text + '\n');
    }
  }
  return parts.join('');
}
