'use strict';

const chooser = document.querySelector('#chooser');
const stage = document.querySelector('#stage');
const canvas = document.querySelector('canvas');
const cover = document.querySelector('#cover');
const back = document.querySelector('#back');
let playing;

chooser.addEventListener('submit', event => {
  event.preventDefault();
  if (playing) return;
  const button = event.submitter || document.querySelector('#lilies');
  chooser.hidden = true;
  stage.hidden = false;
  stage.focus();
  playing = start(button);
});

function selectAgain() {
  const previous = playing;
  if (!previous) return;
  playing = null;
  previous.stop();
  stage.hidden = true;
  chooser.hidden = false;
  previous.button.focus({ preventScroll: true });
}

stage.addEventListener('click', event => {
  if (back.contains(event.target)) selectAgain();
  else playing?.replay();
});
window.addEventListener('keydown', event => {
  if (!playing) return;
  if (event.key === 'Escape') selectAgain();
  else if (event.code === 'Space' && event.target !== back) {
    event.preventDefault();
    if (!event.repeat) playing.replay();
  }
});

function start(button) {
  const roses = button.id === 'roses';
  const fallbackURL = roses ? './rosas.webp' : './animacao.webp';
  let worker, startup, frame;
  let busy = true;
  let clock = 0, next = 0, previous = null;
  const resume = () => { previous = null; };
  document.addEventListener('visibilitychange', resume);

  function stopWorker() {
    clearTimeout(startup);
    cancelAnimationFrame(frame);
    if (worker) {
      worker.onmessage = worker.onerror = null;
      worker.terminate();
      worker = null;
    }
  }

  function stop() {
    stopWorker();
    document.removeEventListener('visibilitychange', resume);
    cover.src = './inicio.webp';
    cover.hidden = false;
    canvas.hidden = true;
  }

  function replay() {
    if (!worker) {
      // WebKit does not restart an animated image with an unchanged URL.
      cover.src = fallbackURL + '#' + performance.now();
      return;
    }
    clock = next = 0;
    previous = null;
  }

  function fallback() {
    stopWorker();
    canvas.hidden = true;
    cover.hidden = false;
    cover.src = fallbackURL;
  }

  // Only one outstanding frame, including when the tab is backgrounded.
  function tick(now) {
    frame = requestAnimationFrame(tick);
    if (document.hidden || busy || now < next - 1) return;
    if (previous !== null) clock += Math.min(now - previous, 100);
    previous = now;
    next = Math.max(next + 1000 / 30, now + 1000 / 60);
    busy = true;
    worker.postMessage(clock / 1000);
  }

  try {
    const context = canvas.getContext('2d', { alpha: false });
    if (!context || !window.WebAssembly || !window.OffscreenCanvas) {
      fallback();
    } else {
      worker = new Worker('./worker.js');
      worker.onerror = fallback;
      worker.onmessage = ({ data }) => {
        if (data === 'error') return fallback();
        try {
          context.drawImage(data, 0, 0);
          data.close();
        } catch {
          return fallback();
        }
        busy = false;
        if (!cover.hidden) {
          clearTimeout(startup);
          canvas.hidden = false;
          frame = requestAnimationFrame(() => {
            cover.hidden = true;
            frame = requestAnimationFrame(tick);
          });
        }
      };
      startup = setTimeout(fallback, 12000);
      worker.postMessage([canvas.width, canvas.height, roses]);
    }
  } catch {
    fallback();
  }
  return { stop, replay, button };
}
