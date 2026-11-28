const { chromium } = require(process.env.PWCORE);
const URL = 'http://localhost:4211/';
async function check(browser, width, height) {
  const page = await browser.newPage({viewport:{width,height}});
  await page.goto(URL); await page.waitForSelector('.app-root-controls',{state:'attached'}); await page.press('body','F2'); await page.waitForSelector('.app-root-controls',{state:'visible'});
  // STAB020_REVERT_FIX=1 re-applies the pre-fix CSS on the same build, to prove this test fails without the fix.
  if (process.env.STAB020_REVERT_FIX === '1') await page.addStyleTag({content:'app-popup > app-window{overflow:visible !important}'});
  const menu='//app-window[contains(@class,"app-root-menu")]/button';
  await page.locator(`(${menu})[1]`).click(); await page.waitForSelector('//app-connect');
  await page.locator('//app-connect/div[1]/input[1]').fill('test'); await page.locator('//app-connect/div[1]/input[2]').fill('test');
  await page.locator('//app-connect/div[1]/app-action-buttons[1]/button[1]').click();
  await page.waitForFunction(()=>/Disconnect/.test(document.querySelector('.app-root-menu button')?.textContent||''));
  await page.locator(`(${menu})[2]`).click(); await page.locator('//app-player-manager/div[1]/button[2]').click();
  const button=page.locator('//app-party-menu/div[1]/button[1]'); await button.waitFor({state:'visible'});
  const label=(await button.textContent()).trim(); if(!/Launch party/i.test(label)) throw Error(`Expected Launch party, got "${label}" at ${width}x${height}`);
  await button.click({trial:true,timeout:3000}); await page.close();
}
(async()=>{const browser=await chromium.launch({executablePath:process.env.CHROME_EXE});try{for(const [w,h] of [[800,450],[640,480]])await check(browser,w,h);}finally{await browser.close();}})().catch(e=>{console.error(e);process.exitCode=1;});