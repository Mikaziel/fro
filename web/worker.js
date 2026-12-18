'use strict';

importScripts('./engine.js');

self.onmessage = async ({ data: canvas }) => {
  try {
    const context = canvas.getContext('2d', { alpha: false });
    if (!context) throw new Error('Canvas 2D indisponível');
    const engine = await createFrozinha({ context });
    engine._frame(0);
    self.onmessage = ({ data: seconds }) => {
      engine._frame(seconds);
      self.postMessage('painted');
    };
    self.postMessage('ready');
  } catch {
    self.postMessage('error');
  }
};
