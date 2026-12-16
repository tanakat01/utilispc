import assert from 'node:assert/strict';
import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const { default: createUtilisp } = await import(pathToFileURL(resolve(process.argv[2])).href);
let output = [];
const runtime = await createUtilisp({
  print: (line) => output.push(line),
  printErr: (line) => output.push(line),
  stdin: () => null,
});
assert.equal(runtime.ccall('utilisp_web_init', 'number', [], []), 0, output.join('\n'));

function cell(source, expectedStatus = 0) {
  output = [];
  runtime.FS.writeFile('/tmp/notebook-cell.l', source + '\n');
  const status = runtime.ccall('utilisp_web_eval', 'number', [], []);
  assert.equal(status, expectedStatus, output.join('\n'));
  return output.join('\n');
}

cell('(defun fact (n) (cond ((<= n 1) 1) (t (times n (fact (difference n 1))))))');
assert.equal(cell('(fact 25)'), '15511210043330985984000000');
assert.match(cell('(car 5)', 1), /illegal argument type/);
assert.match(cell('(character "")', 1), /illegal argument type/);
assert.match(cell('(list 1', 1), /illegal object read/);
assert.equal(cell('(plus 6 7)'), '13');
assert.match(cell('(compile fact)', 1), /use compfile-c/);
assert.equal(cell('(fact 5)'), '120');
assert.equal(cell('(times 40845998 79996857569315650336094310061574721 844745260314373695374092568 -15)'),
  '-41403729437713236987547245902146920407250123682358287039239697787114160');
cell("(setq ref (reference (vector 4 '(11 22 33 44)) 2))\n(gc)");
assert.equal(cell('(list (deref ref) (vref (referred-vector ref) 1))'), '(33 22)');
cell('(extendheapK 32768)');
assert.equal(cell('(deref ref)'), '33');
assert.equal(cell('(catch (quote done) (throw (quote done) (fact 5)))'), '120');
runtime.FS.writeFile('/tmp/source.l', '(defun square (x) (times x x))\n');
cell('(compfile-c "/tmp/source.l" "/tmp/generated")');
assert.match(runtime.FS.readFile('/tmp/generated.c', { encoding: 'utf8' }), /square_cf/);
assert.match(runtime.FS.readFile('/tmp/generated.h', { encoding: 'utf8' }), /init_code_generated/);
