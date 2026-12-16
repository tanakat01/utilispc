import createUtilisp from './utilisp.mjs';

let output = [];
let runtime;
const inputPath = '/tmp/notebook-cell.l';

async function start() {
  runtime = await createUtilisp({
    print: (line) => output.push(line),
    printErr: (line) => output.push(line),
    stdin: () => null,
  });
  if (runtime.ccall('utilisp_web_init', 'number', [], []) !== 0) {
    throw new Error(output.join('\n') || '処理系の初期化に失敗しました');
  }
  self.postMessage({ type: 'ready' });
}

self.onmessage = ({ data: { id, source, mode } }) => {
  output = [];
  try {
    const compile = mode === 'compile';
    if (compile) {
      runtime.FS.writeFile('/tmp/notebook-source.l', source + '\n');
      for (const path of ['/tmp/notebook.c', '/tmp/notebook.h']) {
        if (runtime.FS.analyzePath(path).exists) runtime.FS.unlink(path);
      }
    }
    const cell = compile ? '(compfile-c "/tmp/notebook-source.l" "/tmp/notebook")' : source;
    runtime.FS.writeFile(inputPath, cell + '\n');
    let status = runtime.ccall('utilisp_web_eval', 'number', [], []);
    const files = {};
    if (compile && status === 0) {
      for (const name of ['notebook.c', 'notebook.h']) {
        if (!runtime.FS.analyzePath(`/tmp/${name}`).exists) {
          output.push('C ファイルが生成されませんでした');
          status = 1;
          break;
        }
        files[name] = runtime.FS.readFile(`/tmp/${name}`, { encoding: 'utf8' });
      }
    }
    self.postMessage({ type: 'result', id, status, output: output.join('\n'), files });
  } catch (error) {
    self.postMessage({ type: 'fatal', message: [...output, String(error)].join('\n') });
  }
};

start().catch((error) => self.postMessage({ type: 'fatal', message: String(error) }));
