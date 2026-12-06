'use strict';
// Renderer-only browser smoke. All IPC responses are EXPLICIT SYNTHETIC TEST FIXTURES.
// This is not Electron, a live server list, or Windows/game acceptance.
const path=require('node:path'),fs=require('node:fs/promises'),assert=require('node:assert/strict');
const {chromium:playwright}=require(path.resolve('.cache/ui-tools/node_modules/playwright-core'));
const chromiumModule=import(require('node:url').pathToFileURL(path.resolve('.cache/ui-tools/node_modules/@sparticuz/chromium/build/index.js')).href);
let browser;
(async()=>{
 const {default:chromium,inflate}=await chromiumModule;
 await inflate(path.resolve('.cache/ui-tools/node_modules/@sparticuz/chromium/bin/al2023.tar.br'));
 process.env.LD_LIBRARY_PATH=path.join(require('node:os').tmpdir(),'al2023','lib')+(process.env.LD_LIBRARY_PATH?':'+process.env.LD_LIBRARY_PATH:'');
 browser=await playwright.launch({executablePath:await chromium.executablePath(),args:chromium.args.filter(a=>!['--disable-web-security','--allow-running-insecure-content','--disable-site-isolation-trials'].includes(a)),headless:true});
 const page=await browser.newPage({viewport:{width:1360,height:900},deviceScaleFactor:1});
 const errors=[];page.on('pageerror',e=>{errors.push(e.message);console.error('PAGE ERROR:',e.message);});page.on('console',m=>{if(m.type()==='error')console.error('BROWSER:',m.text());});
 await page.addInitScript(()=>{
   let listener;let s={version:'2.1.0-beta.1',settings:{language:'fa',theme:'dark',accent:'gold',profile:'balanced',animations:true,effects:true,blur:false,shadows:true,reducedMotion:false,imageQuality:'balanced',background:false,cacheMB:128,hardwareAcceleration:true,channel:'beta'},favorites:[],history:[],client:{phase:'Idle',active:false},update:{phase:'idle'},notices:[]};
   const profiles={lite:{animations:false,effects:false,blur:false,shadows:false,reducedMotion:true,imageQuality:'low',cacheMB:64,background:false},premium:{animations:true,effects:true,blur:true,shadows:true,reducedMotion:false,imageQuality:'high',cacheMB:256,background:true}};
   const methods=['state','connect','quickLaunch','favorite','settings','servers','cancelServers','chooseGta','validate','repair','diagnostics','exportDiagnostics','metrics','updates','download','licenses'];
   window.__calls=[];
   window.xmp=Object.fromEntries(methods.map(method=>[method,async value=>{window.__calls.push({method,value});let data=null;
    if(method==='settings'){if(value.profile)Object.assign(s.settings,profiles[value.profile]);Object.assign(s.settings,value);data=structuredClone(s);}
    if(method==='favorite'){s.favorites=s.favorites.includes(value)?s.favorites.filter(a=>a!==value):[...s.favorites,value];data=s.favorites;}
    if(method==='servers')data={rows:[{address:'fixture.invalid:22003',name:'<img src=x onerror=alert(1)> SYNTHETIC FIXTURE',players:12,capacity:64,compatibility:'Unknown'}],receivedAt:1,error:null};
    if(method==='state')data=structuredClone(s);
    if(method==='metrics')data={processes:[]};
    if(listener&&['settings','favorite'].includes(method))listener(structuredClone(s));
    return {ok:true,data};}]));
   window.xmp.subscribe=callback=>{listener=callback;return()=>{listener=null;};};
   window.__emitTestState=phase=>{s.client={phase,active:phase==='Connected'};listener(structuredClone(s));};
 });
 await page.goto('file://'+path.resolve('launcher/ui/index.html'));await page.waitForFunction(()=>document.querySelector('#version').textContent.includes('2.1.0'),null,{timeout:10000});
 assert.equal(await page.locator('html').getAttribute('dir'),'rtl');
 await page.screenshot({path:'docs/beta/evidence/ui-fa.png',fullPage:true});
 await page.click('#language');await page.waitForFunction(()=>document.documentElement.lang==='en');assert.equal(await page.locator('html').getAttribute('dir'),'ltr');
 await page.screenshot({path:'docs/beta/evidence/ui-en.png',fullPage:true});
 for(const route of ['servers','game','performance','updates','diagnostics','settings','dashboard']){await page.click(`[data-route="${route}"]`);assert.equal(await page.locator(`[data-page="${route}"]`).isVisible(),true);}
 await page.click('[data-route="servers"]');await page.click('#refresh');assert.equal(await page.locator('.server-row').count(),1);assert.equal(await page.locator('.server-name img').count(),0);
 await page.click('.server-row .star');assert.equal(await page.locator('#favorite-count').textContent(),'1');
 await page.click('.row-actions .quiet');assert.equal(await page.locator('#details').isVisible(),true);await page.click('#close-details');
 await page.fill('#search','no-match');assert.equal(await page.locator('.server-row').count(),0);await page.fill('#search','');
 await page.click('[data-route="performance"]');await page.click('[data-profile="lite"]');assert.equal(await page.locator('html').getAttribute('data-animations'),'false');assert.equal(await page.locator('#scene').getAttribute('src'),null);
 await page.click('[data-profile="premium"]');assert.equal(await page.locator('html').getAttribute('data-blur'),'true');assert.match(await page.locator('#scene').getAttribute('src'),/high/);
 await page.click('[data-route="settings"]');await page.selectOption('#theme','light');assert.equal(await page.locator('html').getAttribute('data-theme'),'light');
 await page.evaluate(()=>window.__emitTestState('Connected'));assert.equal(await page.locator('#launch').isDisabled(),true);assert.equal(await page.locator('#phase').textContent(),'In game');
 await page.setViewportSize({width:800,height:650});assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true);
 const cdp=await page.context().newCDPSession(page);await cdp.send('Performance.enable');const metrics=await cdp.send('Performance.getMetrics');
 const report={status:errors.length?'FAIL':'PASS',scope:'Chromium renderer with synthetic IPC fixtures; NOT Electron or game validation',checks:['Persian RTL','English LTR','7 navigation pages','untrusted metadata uses textContent','favorites','server details','search','Lite removes artwork and animations','Premium restores artwork/blur','theme','push lifecycle state','800px layout'],pageErrors:errors,rendererMetrics:metrics.metrics.filter(m=>['JSHeapUsedSize','Nodes','Documents','TaskDuration'].includes(m.name))};
 await fs.writeFile('docs/beta/evidence/ui-smoke.json',JSON.stringify(report,null,2)+'\n');await browser.close();assert.deepEqual(errors,[]);console.log(JSON.stringify(report,null,2));
})().catch(async e=>{console.error(e);await browser?.close();process.exitCode=1;});
