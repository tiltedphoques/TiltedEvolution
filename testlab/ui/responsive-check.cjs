// Usage (dev server must be running: npx ng serve --configuration=browser --port 4211 in Code/skyrim_ui):
//   CHROME_EXE=<chromium exe> PWCORE=<path to playwright-core> node responsive-check.cjs
// reverted=true re-applies the pre-fix CSS on the same build, so before/after is measured on one build.
// Measures whether the "Launch party" button is reachable at small viewports, with and without the fix.
const { chromium } = require(process.env.PWCORE);

const URL = 'http://localhost:4211/';
const sizes = [[1920, 1080], [1280, 720], [854, 480], [800, 450], [640, 480]];
const REVERT = `app-popup > app-window{overflow:visible !important} :root{font-size:16px !important}`;

async function run(browser, [w, h], reverted) {
  const page = await browser.newPage({ viewport: { width: w, height: h } });
  await page.goto(URL);
  await page.waitForSelector('.app-root-controls', { state: 'attached' });
  await page.press('body', 'F2');
  await page.waitForSelector('.app-root-controls', { state: 'visible' });
  if (reverted) await page.addStyleTag({ content: REVERT });
  const menu = '//app-window[contains(@class,"app-root-menu")]/button';
  await page.click(`(${menu})[1]`);
  await page.waitForSelector('//app-connect');
  await page.locator('//app-connect/div[1]/input[1]').fill('test');
  await page.locator('//app-connect/div[1]/input[2]').fill('test');
  await page.click('//app-connect/div[1]/app-action-buttons[1]/button[1]');
  await page.waitForFunction(() => /Disconnect/.test(document.querySelector('.app-root-menu button')?.textContent || ''));
  await page.click(`(${menu})[2]`);
  await page.click('//app-player-manager/div[1]/button[2]');
  const btn = page.locator('//app-party-menu/div[1]/button[1]');
  await btn.waitFor({ state: 'attached' });
  const rect = await btn.evaluate((el) => { const r = el.getBoundingClientRect(); return { top: Math.round(r.top), bottom: Math.round(r.bottom), vh: innerHeight, rootFont: getComputedStyle(document.documentElement).fontSize }; });
  let clickable = true, err = '';
  try { await btn.click({ timeout: 3000, trial: true }); } catch (e) { clickable = false; err = String(e.message).split('\n')[0]; }
  const text = (await btn.textContent()).trim();
  await page.close();
  return { size: `${w}x${h}`, reverted, text, ...rect, clickable, err };
}

(async () => {
  const browser = await chromium.launch({ executablePath: process.env.CHROME_EXE });
  const out = [];
  for (const s of sizes) for (const rev of [true, false]) {
    try { out.push(await run(browser, s, rev)); } catch (e) { out.push({ size: s.join('x'), reverted: rev, error: String(e.message).split('\n')[0] }); }
  }
  await browser.close();
  console.log(JSON.stringify(out, null, 1));
})();

