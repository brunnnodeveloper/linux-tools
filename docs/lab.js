const byId = id => document.getElementById(id);
const tabs = [...byId('tabs').children];
const groups = ['system','network','inspection'];
let index = 1;
function show(i) {
  index = (i + samples.length) % samples.length;
  const sample = samples[index];
  tabs.forEach((tab,k) => tab.setAttribute('aria-pressed', String(k === Math.floor(index/3))));
  byId('cmd').textContent = sample.cmd;
  byId('result').textContent = sample.lines.join('\n');
  byId('note').textContent = sample.caption;
  byId('number').textContent = '0' + (index + 1) + ' / 09';
  byId('copy').textContent = 'Copy command';
}
function deepLink(){
  const k = groups.indexOf(location.hash.slice(1));
  if(k>=0){show(k*3); document.querySelector('.console').scrollIntoView({block:'nearest'});}
}
tabs.forEach((btn,k)=>btn.onclick=()=>{show(k*3);history.replaceState(null,'','#'+groups[k])});
byId('prev').onclick=()=>show(index-1);
byId('next').onclick=()=>show(index+1);
byId('copy').onclick=async()=>{
  try{await navigator.clipboard.writeText(samples[index].cmd);byId('copy').textContent='Copied'}
  catch{window.getSelection().selectAllChildren(byId('cmd'));byId('copy').textContent='Use Ctrl+C'}
};
show(1);
window.addEventListener('hashchange',deepLink);
deepLink();
const slider=byId('window');
slider.oninput=()=>{
  const seconds=slider.value/1000;
  byId('time').textContent=slider.value+' ms';
  byId('rate').textContent=Number((256/seconds).toFixed(2))+' KiB/s';
  byId('bar').style.width=10/seconds+'%';
  byId('math').textContent='256 KiB / '+seconds.toFixed(1)+' s';
};
slider.oninput();
const movie=document.querySelector('video');
[...byId('chapters').children].forEach((btn,k)=>btn.onclick=()=>{
  movie.play().then(()=>{movie.currentTime=k*9}).catch(()=>movie.focus());
});
