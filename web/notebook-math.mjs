import katex from './vendor/katex/katex.mjs';
import { tex } from './vendor/mdit-tex.mjs';

export default function notebookMath(markdown) {
  markdown.use(tex, {
    delimiters: 'all',
    allowInlineWithSpace: true,
    render: (source, displayMode) => katex.renderToString(source.trim(), {
      displayMode,
      throwOnError: false,
      trust: false,
      maxSize: 20,
    }),
  });
}
