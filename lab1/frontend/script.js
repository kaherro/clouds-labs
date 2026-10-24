const API = '/api/items';

const form = document.getElementById('item-form');
const itemsEl = document.getElementById('items');
const totalEl = document.getElementById('total');
const emptyEl = document.getElementById('empty');
const errorEl = document.getElementById('error');

// Загрузка и отрисовка списка.
async function loadItems() {
  try {
    const res = await fetch(API);
    if (!res.ok) throw new Error('Не удалось загрузить список');
    render(await res.json());
  } catch (err) {
    showError(err.message);
  }
}

function formatPrice(value) {
  return Number(value).toFixed(2) + ' ₽';
}

function render(items) {
  itemsEl.innerHTML = '';
  let total = 0;

  for (const item of items) {
    const li = document.createElement('li');
    li.className = 'item';

    const info = document.createElement('div');
    info.className = 'item-info';

    // Заголовок: ссылкой, если задан url.
    const title = document.createElement('span');
    title.className = 'item-title';
    if (item.url) {
      const link = document.createElement('a');
      link.href = item.url;
      link.target = '_blank';
      link.rel = 'noopener noreferrer';
      link.textContent = item.title;
      title.appendChild(link);
    } else {
      title.textContent = item.title;
    }
    info.appendChild(title);

    if (item.note) {
      const note = document.createElement('p');
      note.className = 'item-note';
      note.textContent = item.note;
      info.appendChild(note);
    }

    if (item.price !== null && item.price !== undefined) {
      total += Number(item.price);
      const price = document.createElement('span');
      price.className = 'item-price';
      price.textContent = formatPrice(item.price);
      info.appendChild(price);
    }

    const del = document.createElement('button');
    del.type = 'button';
    del.className = 'delete';
    del.textContent = 'Удалить';
    del.addEventListener('click', () => removeItem(item.id));

    li.appendChild(info);
    li.appendChild(del);
    itemsEl.appendChild(li);
  }

  totalEl.textContent = formatPrice(total);
  emptyEl.hidden = items.length > 0;
}

// Добавление записи.
form.addEventListener('submit', async (event) => {
  event.preventDefault();
  hideError();

  const payload = { title: document.getElementById('title').value.trim() };
  const url = document.getElementById('url').value.trim();
  const priceRaw = document.getElementById('price').value;
  const note = document.getElementById('note').value.trim();

  if (url) payload.url = url;
  if (priceRaw !== '') payload.price = Number(priceRaw);
  if (note) payload.note = note;

  try {
    const res = await fetch(API, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload),
    });
    if (!res.ok) {
      const data = await res.json().catch(() => ({}));
      throw new Error(data.error || 'Не удалось добавить запись');
    }
    form.reset();
    await loadItems();
  } catch (err) {
    showError(err.message);
  }
});

// Удаление записи.
async function removeItem(id) {
  try {
    const res = await fetch(`${API}/${id}`, { method: 'DELETE' });
    if (!res.ok) throw new Error('Не удалось удалить запись');
    await loadItems();
  } catch (err) {
    showError(err.message);
  }
}

function showError(message) {
  errorEl.textContent = message;
  errorEl.hidden = false;
}

function hideError() {
  errorEl.hidden = true;
}

// Подгружаем данные при открытии страницы (данные не теряются после перезагрузки).
loadItems();
