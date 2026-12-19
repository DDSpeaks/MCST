// Actual offline preview JavaScript with a minimal DOM substitute; not a pixel test.
const fs=require('fs'),path=require('path'),vm=require('vm');
const html=fs.readFileSync(path.join(__dirname,'../Preview/MCST_Watchdog_1.22.41_Preview.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1],saved=new Map();
function context(){
 class Element{
  constructor(id=''){this.id=id;this.value='';this.checked=false;this.textContent='';this.hidden=false;this.dataset={};this.handlers={};this.classList={toggle(){}};this.style={};}
  set innerHTML(v){this.content=v;if(this.id==='series'){this.options=[...v.matchAll(/<option value="([^"]*)">([^<]*)<\/option>/g)].map(m=>({value:m[1],text:m[2]}));this.value=this.options[0]?.value||'';}if(this.id==='chart')this.bars=[...v.matchAll(/data-month="([^"]*)"/g)].map(m=>{const e=new Element();e.dataset.month=m[1];return e;});}
  get innerHTML(){return this.content||'';}
  addEventListener(n,h){this.handlers[n]=h;}querySelectorAll(){return this.bars||[];}querySelector(s){return this.bars?.find(e=>s.includes(e.dataset.month));}append(){}focus(){}click(){}
 }
 const elements=new Map(),get=id=>{if(!elements.has(id))elements.set(id,new Element(id));return elements.get(id);};
 get('from').value='2026-01-01';get('to').value='2026-12-31';
 const tabs=['activity','email','trading','open'].map(tab=>{const e=new Element();e.dataset.tab=tab;return e;});
 const headers=['stamp','symbol','side','cents'].map(col=>{const e=new Element();e.dataset.col=col;return e;});
 const runtime=vm.createContext({console,Blob,URL,setTimeout(){},localStorage:{getItem:k=>saved.get(k)||null,setItem:(k,v)=>saved.set(k,v)},document:{getElementById:get,createElement:()=>new Element(),querySelectorAll:s=>s==='[data-tab]'?tabs:headers}});
 vm.runInContext(script,runtime);return{get,tabs,run:c=>vm.runInContext(c,runtime)};
}
const check=(ok,message)=>{if(!ok)throw Error(message);};let app=context();
app.run("selectMonth('2026-11')");check(app.get('eventCount').textContent===4,'Unrelated November rows');check(app.get('total').textContent==='+770.00 USD','Wrong November sum');check(app.get('rows').innerHTML.includes('<td>Long</td>')&&app.get('rows').innerHTML.includes('<td>Short</td>'),'Resolved Side is missing from the month table');check(app.get('rows').innerHTML.includes('<td>-50</td>'),'Short signed quantity lost');check(app.get('rows').innerHTML.includes('2,500.00 USD')&&app.get('rows').innerHTML.includes('4,805.00 USD'),'Entry values missing or rounded before multiplication');check(app.get('chart').innerHTML.includes('class="year">2026'),'Year caption missing');
app.run("selectMonth('2026-06')");check(app.get('eventCount').textContent===0&&app.get('total').textContent==='0.00 USD','Zero-result display incorrect');
app.run("selectMonth('2026-09')");check(!app.get('rows').innerHTML.includes('UNPARSED')&&!app.get('rows').innerHTML.includes('OTHER FX'),'Non-contributors shown');check(app.get('detailsNote').textContent.includes('Partial result'),'Partial result hidden');
app.get('from').value='2025-01-01';app.get('from').onchange();check(app.get('note').textContent.includes('Filters changed'),'Dirty filters unmarked');app.get('refresh').onclick();app.get('previous').onclick();app.run("selectMonth('2025-02')");check(app.get('total').textContent==='Unavailable','Missing inferred as zero');
app.get('profile').value='Saxo';app.get('refresh').onclick();check(app.get('series').innerHTML.includes('EUR'),'Broker currency lost');app=context();check(app.get('profile').value==='Saxo'&&app.get('from').value==='2025-01-01','Reload lost filters');check(app.run('series[selectedSeries].currency')==='EUR','Reload changed series');
app.tabs[0].onclick();check(app.get('trading').hidden,'Activity did not hide report');app.tabs[2].onclick();check(!app.get('trading').hidden,'Trading did not restore report');app.get('full').onclick();check(!app.get('report').hidden&&app.get('detailTable').hidden,'Full report toggle failed');app.get('full').onclick();check(app.get('report').hidden&&!app.get('detailTable').hidden,'Table toggle failed');
console.log('Offline preview JavaScript passed: bar details, totals, zero/missing/partial months, stale filters, year paging, broker/currency, reload persistence and tabs (DOM substituted; no pixel test).');

app=context();app.get('showAllRows').checked=true;app.get('showAllRows').onchange();
check(app.get('tableWrap').style.maxHeight==='none','All-row checkbox did not expand the table');
app=context();check(app.get('showAllRows').checked===true&&app.get('tableWrap').style.maxHeight==='none','Restart lost expansion choice');
app.get('profile').value='TradeStation';app.get('refresh').onclick();app.run("year=2026;selectMonth('2026-01')");
check(app.get('eventCount').textContent===20&&app.get('tableWrap').style.maxHeight==='none','Long example table is not expanded');
app.get('full').onclick();check(app.get('showAllLabel').hidden,'Full report did not hide row option');
app.get('full').onclick();check(!app.get('showAllLabel').hidden&&app.get('showAllRows').checked,'Full report lost row option');
app.get('showAllRows').checked=false;app.get('showAllRows').onchange();
check(app.get('tableWrap').style.maxHeight==='225px','Compact mode was not restored');
app=context();check(app.get('showAllRows').checked===false,'Unchecked expansion state was not remembered');
console.log('Show-all-rows checkbox, long-table expansion, report toggle and restart persistence passed (DOM substituted).');

app=context();app.get('profile').value='TradeStation';app.get('refresh').onclick();app.run("year=2026;selectMonth('2026-11')");
const monthBefore=app.run('month'),tableBefore=app.get('rows').innerHTML,totalBefore=app.get('total').textContent;
app.get('full').onclick();
check(app.get('full').textContent==='Return to trade table'&&!app.get('returnTrades').hidden&&!app.get('report').hidden,'Diagnostic return action missing');
app.get('returnTrades').onclick();
check(app.get('report').hidden&&!app.get('detailTable').hidden&&app.get('returnTrades').hidden,'Explicit return left report visible');
check(app.run('month')===monthBefore&&app.get('rows').innerHTML===tableBefore&&app.get('total').textContent===totalBefore,'Return changed selected trades or result');
check(app.get('full').textContent==='Show diagnostic report','Diagnostic button label was not restored');
console.log('Explicit diagnostic-report return preserves the selected month, rows and total (DOM substituted).');

app=context();app.get('profile').value='TradeStation';app.get('refresh').onclick();app.run("year=2026;selectMonth('2026-11')");
const paintedChart=app.get('chart').innerHTML;
check(/class="bar-value" style="fill:#247544"[^>]*>\+770\.00<\/text>/.test(paintedChart),'Positive chart value is not green');
check(/class="bar-value" style="fill:#b03b35"[^>]*>-430\.00<\/text>/.test(paintedChart),'Negative chart value is not red');
check(/class="bar-value" style="fill:#1f2d41"[^>]*>0\.00<\/text>/.test(paintedChart),'Zero chart value is not neutral');
check(html.includes('class="tab-divider"')&&html.includes('margin-top:16px')&&html.includes('.tab-divider{height:8px;margin:0 28px'),'Attached groove or whitespace above tabs missing');
console.log('Tab groove/spacing and signed colored chart labels passed (DOM substituted).');

app=context();app.tabs[3].onclick();
check(!app.get('open').hidden&&app.get('trading').hidden,'Open Positions did not switch inside the same window');
check(app.get('openNow').textContent==='+4,250.00 USD'&&app.get('openCombined').textContent==='+6,650.00 USD','Open or combined sample total wrong');
app.get('openMissing').checked=true;app.get('openMissing').onchange();
check(app.get('openCoverage').textContent.includes('PARTIAL')&&app.get('openRows').innerHTML.includes('Unavailable'),'Missing stop was concealed');
check(app.get('openNow').textContent==='+4,250.00 USD','Missing stop changed current P/L');
app=context();check(app.get('openMissing').checked===true,'Open sample setting not persisted');
app.tabs[2].onclick();check(app.get('open').hidden&&!app.get('trading').hidden,'Closed Trades failed to restore');
console.log('Open/Closed preview navigation, current/stop/combined totals and partial-protection simulation passed (DOM substituted).');

app=context();app.get('openMissing').checked=true;app.get('openLogFallback').checked=true;app.get('openLogFallback').onchange();
check(app.get('openCoverage').textContent.includes('LOG ESTIMATE')&&app.get('openRows').innerHTML.includes('not broker-confirmed'),'Preview log fallback has no provenance');
check(app.get('note').textContent.includes('Current cards:')&&app.get('note').textContent.includes('chart/table:'),'Different period scopes are not visible');
console.log('Period-scope labels and explicitly marked sample log fallback passed.');
