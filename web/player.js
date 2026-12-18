'use strict';

const canvas = document.querySelector('canvas');
const cover = document.querySelector('#cover');
let worker;
let busy = true;
let clock = 0;
let previous = null;
let next = 0;
let startup;

function replay() {
  if (!worker) {
    // Setting src again restarts an animated image from its first frame.
    cover.src = './animacao.webp';
    return;
  }
  clock = next = 0;
  previous = null;
}

document.body.addEventListener('click', replay);
window.addEventListener('keydown', event => {
  if (event.code === 'Space') {
    event.preventDefault();
    if (!event.repeat) replay();
  }
});
document.addEventListener('visibilitychange', () => { previous = null; });

function fallback() {
  clearTimeout(startup);
  worker?.terminate();
  worker = null;
  canvas.hidden = true;
  cover.hidden = false;
  cover.src = './animacao.webp';
}

// Queue a single frame at a time. A busy phone must never build up a backlog.
function tick(now) {
  if (!worker) return;
  requestAnimationFrame(tick);
  if (document.hidden || busy || now < next - 1) return;
  if (previous !== null) clock += Math.min(now - previous, 100);
  previous = now;
  next = Math.max(next + 1000 / 30, now + 1000 / 60);
  busy = true;
  worker.postMessage(clock / 1000);
}

try {
  if (!window.WebAssembly || !window.OffscreenCanvas) {
    fallback();
  } else {
    const context = canvas.getContext('2d', { alpha: false });
    if (!context) throw new Error('Canvas indisponível');
    worker = new Worker('./worker.js');
    worker.onerror = fallback;
    worker.onmessage = ({ data }) => {
      if (data === 'error') return fallback();
      // Keep the opening still in place until a real frame has reached
      // the visible canvas, including on browsers with a delayed compositor.
      try {
        context.drawImage(data, 0, 0);
        data.close();
      } catch {
        return fallback();
      }
      busy = false;
      if (!cover.hidden) {
        clearTimeout(startup);
        requestAnimationFrame(() => {
          cover.hidden = true;
          requestAnimationFrame(tick);
        });
      }
    };
    startup = setTimeout(fallback, 12000);
    worker.postMessage([canvas.width, canvas.height]);
  }
} catch {
  fallback();
}
