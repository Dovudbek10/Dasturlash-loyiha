const $ = s => document.querySelectorAll(s);
if (!document.querySelector('[name=tab]:checked')) t1.checked = true;
if (out.textContent.startsWith('{{')) out.textContent = '';

let timer;
function type(text) {
  clearInterval(timer);
  let i = 0;
  term.textContent = '> ';
  timer = setInterval(() => {
    term.textContent += text[i++] || '';
    if (i >= text.length) clearInterval(timer);
  }, 30);
}
const hints = { t1: 'Shaxsingizni tasdiqlang...', t2: 'Yangi foydalanuvchi yaratilmoqda...', t3: 'Parolni tiklash protokoli...' };
type(hints[document.querySelector('[name=tab]:checked').id]);
$('[name=tab]').forEach(r => r.onchange = () => {
  out.textContent = '';
  out.className = '';
  type(hints[r.id]);
});

$('.meter').forEach(input => input.oninput = () => {
  const v = input.value;
  let score = [v.length >= 8, /[a-z]/.test(v) && /[A-Z]/.test(v), /\d/.test(v), /[^A-Za-z0-9]/.test(v)].filter(Boolean).length;
  if (v.length < 4) score = 0;
  const bar = input.nextElementSibling.firstElementChild;
  bar.style.width = (v ? 15 + score * 21 : 0) + '%';
  bar.style.background = ['#ff4d6d', '#ff4d6d', '#ffb020', '#22d3ee', '#3ddc97'][score];
  input.nextElementSibling.nextElementSibling.firstElementChild.textContent =
    !v ? 'kiritilmagan' : ['juda zaif', 'zaif', 'o‘rtacha', 'yaxshi', 'kuchli'][score];
});

let shown = false;
eye.onclick = () => {
  shown = !shown;
  $('[name=password]').forEach(p => p.type = shown ? 'text' : 'password');
  eye.textContent = shown ? 'Parolni yashirish' : 'Parolni ko‘rsatish';
};

document.addEventListener('keyup', e => {
  if (e.getModifierState) caps.hidden = !e.getModifierState('CapsLock');
});

const users = new Map();
$('form').forEach(f => f.onsubmit = e => {
  e.preventDefault();

  // C++ server orqali ochilgan bo'lsa, ma'lumot C++ ga ketadi
  if (location.port === '8080') { f.submit(); return; }

  // Live Server yoki faylning o'zi ochilgan bo'lsa
  const { login, password, secret } = Object.fromEntries(new FormData(f));
  const user = users.get(login);
  let text, ok = false;

  if (f.id === 'f1') {
    ok = !!user && user.password === password;
    text = ok ? `LOGIN SUCCESSFUL. Hello, ${login}!`
              : 'Error: LOGIN ERROR - please check your username and password';
  } else if (f.id === 'f2') {
    if (user) text = 'Error: This username already exists!';
    else if (password.length < 4) text = 'Error: Password is too short!';
    else {
      users.set(login, { password, secret });
      ok = true;
      text = 'REGISTRATION IS SUCCESSFUL. Now you can login.';
    }
  } else {
    if (!user) text = 'Error: User not found!';
    else if (user.secret !== secret) text = 'Error: Secret word is incorrect!';
    else if (password.length < 4) text = 'Error: Password is too short!';
    else {
      user.password = password;
      ok = true;
      text = 'PASSWORD CHANGED SUCCESSFULLY.';
    }
  }

  out.textContent = text;
  out.className = 'msg ' + (ok ? 'ok' : 'err');
});

const ctx = rain.getContext('2d');
let drops = [];
function resize() {
  rain.width = innerWidth;
  rain.height = innerHeight;
  drops = Array.from({ length: Math.ceil(innerWidth / 16) }, () => Math.random() * -50);
}
resize();
addEventListener('resize', resize);
if (!matchMedia('(prefers-reduced-motion: reduce)').matches) setInterval(() => {
  ctx.fillStyle = 'rgba(7,12,28,0.15)';
  ctx.fillRect(0, 0, rain.width, rain.height);
  ctx.fillStyle = '#1b8fa8';
  ctx.font = '14px monospace';
  drops.forEach((y, i) => {
    ctx.fillText(Math.random() > 0.5 ? '1' : '0', i * 16, y * 16);
    drops[i] = y * 16 > rain.height && Math.random() > 0.97 ? 0 : y + 1;
  });
}, 60);