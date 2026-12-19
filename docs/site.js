const root = document.documentElement;
const theme = document.querySelector('#theme');
const language = document.querySelector('[hreflang].language');
const preview = document.querySelector('#preview');
const steps = [...document.querySelectorAll('details')];

function showExample(step) {
  const night = root.classList.contains('night');
  const file = night ? step.dataset.night : step.dataset.day;
  preview.href = file;
  preview.querySelector('img').src = file;
  preview.querySelector('img').alt = step.dataset.alt;
}

function setNight(night) {
  root.classList.toggle('night', night);
  theme.setAttribute('aria-pressed', String(night));
  showExample(steps.find(step => step.open) || steps[0]);
}

try { setNight(localStorage.getItem('dreamlight-night') === 'yes'); } catch {}
theme.hidden = false;
theme.addEventListener('click', () => {
  setNight(!root.classList.contains('night'));
  try { localStorage.setItem('dreamlight-night', root.classList.contains('night') ? 'yes' : 'no'); } catch {}
});
for (const step of steps) {
  step.addEventListener('toggle', () => {
    if (!step.open) return;
    for (const other of steps) if (other !== step) other.open = false;
    showExample(step);
  });
}
language.addEventListener('click', () => { language.hash = location.hash; });
