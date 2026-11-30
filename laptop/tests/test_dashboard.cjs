const fs=require('fs'),vm=require('vm'),assert=require('assert');
const html=fs.readFileSync(require('path').join(__dirname,'../bms_monitor/dashboard.html'),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements=new Map();
function el(id){if(!elements.has(id))elements.set(id,{textContent:'',style:{},classes:new Set(),classList:{toggle(c,on){on?el(id).classes.add(c):el(id).classes.delete(c)},remove(c){el(id).classes.delete(c)}},insertAdjacentHTML(){}});return elements.get(id)}
const context={document:{getElementById:el},setTimeout(){},fetch:()=>new Promise(()=>{}),console};
vm.createContext(context);vm.runInContext(script,context);
function state(values){return {mode:'serial',connection:'connected',message:'test',data_stale:false,report_status:'valid report',raw_data_fresh:true,last_valid_age_seconds:0,settings:{moving_average_window:5},latest:{smoothed_v:[3.7,3.7,3.7,3.7,3.7,3.7],deviations_v:[0,0,0,0,0,0],median_v:3.7,minimum_v:3.7,maximum_v:3.7,spread_v:0,sample_number:1},raw_live_v:values,under_voltage:values.map(v=>v!==null&&v<3.9),diagnostics:[],history:[],log_directory:'test'}}
context.render(state([3.899,3.9,3.901,0,-.01,null]));
for(const i of [1,4,5])assert(el('cell-'+i).classes.has('low-voltage'));
for(const i of [2,3,6])assert(!el('cell-'+i).classes.has('low-voltage'));
assert.equal(el('voltage-1').textContent,'3.899 V');
assert.equal(el('alert-6').textContent,'UNAVAILABLE');
context.render(state([3.9,3.9,3.9,3.9,3.9,3.9]));
for(let i=1;i<=6;i++)assert(!el('cell-'+i).classes.has('low-voltage'));
const stale=state([2.9,2.9,2.9,2.9,2.9,2.9]);stale.raw_data_fresh=false;stale.under_voltage.fill(false);context.render(stale);
assert.equal(el('voltage-1').textContent,'—');
assert(/@keyframes low-voltage-flash/.test(html));
assert(/prefers-reduced-motion/.test(html));
console.log('PASS dashboard raw voltage, threshold, recovery, stale display, flash CSS');
