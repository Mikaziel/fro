const assert = require('node:assert/strict');
const { mkdirSync } = require('node:fs');
const { chromium, webkit } = require('playwright');
const { PNG } = require('pngjs');

const url = process.argv[2] || 'http://127.0.0.1:8042/';
mkdirSync('build/screens', { recursive: true });

async function inspect(page, label) {
  const image = PNG.sync.read(await page.screenshot({ path: 'build/screens/' + label + '.png' }));
  let pink = 0, blue = 0, red = 0;
  for (let i = 0; i < image.data.length; i += 4) {
    const r = image.data[i], g = image.data[i+1], b = image.data[i+2];
    if (r > 58 && r > g * 1.16 && r > b * 0.86) pink++;
    if (r > 95 && g < 48 && b < 79) red++;
    if (b > 85 && b > r * 1.45 && b > g * 1.04) blue++;
  }
  console.log(label, { pink, blue, red });
  return { pink, blue, red };
}

async function check(type, label, width, height, fallback = false) {
  const browser = await type.launch();
  try {
    const page = await browser.newPage({ viewport: { width, height }, isMobile: true, hasTouch: true });
    const errors = [];
    page.on('pageerror', err => errors.push(String(err)));
    page.on('console', msg => { if (msg.type() === 'error') console.error(msg.text()); });
    if (fallback) await page.addInitScript(() => {
      Object.defineProperty(window, 'OffscreenCanvas', { value: undefined });
    });
    await page.goto(url);
    const lilies = page.locator('#lilies');
    const roses = page.locator('#roses');
    assert(await lilies.isVisible() && await lilies.isEnabled());
    assert(await roses.isVisible() && await roses.isEnabled());
    assert(await page.locator('#stage').isHidden());
    await inspect(page, label + '-chooser');
    for (const choice of [lilies, roses]) {
      const name = label + (choice === roses ? '-roses' : '-lilies');
      if (fallback) {
        await choice.focus();
        await page.keyboard.press('Space');
      } else {
        await choice.tap();
      }
      assert(await page.locator('#chooser').isHidden());
      assert(await page.locator('#stage').isVisible());
      await page.waitForFunction(() => {
        const cover = document.querySelector('#cover');
        return cover.hidden || (/\/(animacao|rosas)\.webp$/.test(cover.src) && cover.complete);
      }, null, { timeout: 16000 });
      assert.equal(await page.locator('canvas').isHidden(), fallback, 'Unexpected rendering mode');
      await page.waitForTimeout(300);
      const start = await inspect(page, name + '-start');
      assert(start.blue > 30 && start.pink < width * height * .025, 'Missing butterfly');
      // The butterfly and bouquet should play after a single selection.
      await page.waitForTimeout(5400);
      const full = await inspect(page, name + '-full');
      assert(full.pink > width * height * .035, 'Animation did not start');
      assert.equal(full.red > width * height * .012, choice === roses, 'Incorrect bouquet');
      await page.touchscreen.tap(width / 2, height / 2);
      await page.waitForTimeout(450);
      const reset = await inspect(page, name + '-reset');
      assert(reset.blue > 30 && reset.pink < full.pink / 5, 'Tap did not restart');
      if (!fallback) {
        await page.setViewportSize({ width: height, height: width });
        await page.waitForTimeout(3100);
        const rotated = await inspect(page, name + '-landscape');
        assert(rotated.pink > 1000, 'Missing landscape rendering');
        await page.keyboard.press('Space');
        await page.waitForTimeout(400);
        const space = await inspect(page, name + '-space');
        assert(space.blue > 30 && space.pink < rotated.pink / 4, 'Space did not restart');
      }
      await page.locator('#back').tap();
      assert(await page.locator('#stage').isHidden());
      assert(await choice.isVisible());
      await page.setViewportSize({ width, height });
    }
    assert.deepEqual(errors, []);
  } finally {
    await browser.close();
  }
}

(async () => {
  await check(webkit, 'phone', 390, 844);
  await check(chromium, 'tablet', 820, 1180);
  await check(webkit, 'fallback', 390, 844, true);
})().catch(error => { console.error(error); process.exitCode = 1; });
