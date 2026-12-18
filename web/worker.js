'use strict';

importScripts('./engine.js');

self.onmessage = async ({ data: [width, height, roses] }) => {
  try {
    const surface = new OffscreenCanvas(width, height);
    const context = surface.getContext('2d', { alpha: false });
    if (!context) throw new Error('Canvas 2D indisponível');
    const engine = await createFrozinha({ context });
    const paint = seconds => {
      engine._frame(seconds, roses ? 1 : 0);
      const bitmap = surface.transferToImageBitmap();
      self.postMessage(bitmap, [bitmap]);
    };
    self.onmessage = ({ data }) => paint(data);
    paint(0);
  } catch {
    self.postMessage('error');
  }
};
