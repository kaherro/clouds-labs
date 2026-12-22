const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const test = require('node:test');

function element() {
  return { appendChild() {}, addEventListener() {} };
}

test('Wishlist total and empty list', async () => {
  const elements = {};
  const page = {
    document: {
      getElementById: id => elements[id] ??= element(),
      createElement: element,
    },
    fetch: async url => {
      assert.equal(url, '/api/items');
      return { ok: true, json: async () => [
        { title: 'Книга', price: 500 },
        { title: 'Чехол', price: 99.5 },
        { title: 'Кружка', price: null },
      ] };
    },
  };
  await vm.runInNewContext(fs.readFileSync('lab2/frontend/script.js', 'utf8'), page);
  assert.equal(elements.total.textContent, '599.51 ₽');
  assert.equal(elements.empty.hidden, true);
  page.render([]);
  assert.equal(elements.total.textContent, '0.00 ₽');
  assert.equal(elements.empty.hidden, false);
});
